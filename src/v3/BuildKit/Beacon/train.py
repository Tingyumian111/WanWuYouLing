"""CPU recurrent PPO. Relative actions. Shared reward + central value on paired maps."""
import argparse, ctypes as ct, math, time
from pathlib import Path
import torch
from torch import nn
from torch.distributions import Categorical
import numpy as np
here=Path(__file__).resolve().parent
torch.set_num_threads(1)
torch.manual_seed(43307)
N,H,A=32,32,25
direction=[0, *range(23,0,-1),24]
mirror=list(range(16))+[16,*range(23,16,-1),24,*range(31,24,-1)]
sign=torch.tensor([-1. if j in (7,9,13,15) else 1. for j in range(N)])
def pair(x):
    return torch.cat([x,x[...,mirror]*sign],-2)
def merge(s):
    a,b=s.chunk(2,dim=-2)
    return (a+b[...,direction])*.5
class Route(nn.Module):
    def __init__(self):
        super().__init__()
        self.rnn=nn.GRUCell(N,H)
        self.head=nn.Linear(H,A)
        self.value=nn.Sequential(nn.Linear(N+8,64),nn.Tanh(),nn.Linear(64,32),nn.Tanh(),nn.Linear(32,1))
        for layer in [self.head,self.value[0],self.value[2],self.value[4]]:
            nn.init.orthogonal_(layer.weight,.05 if layer is self.head else 1.)
            nn.init.zeros_(layer.bias)
    def forward(self,x,h):
        h=self.rnn(pair(x),h)
        return merge(self.head(h)),h
    def export(self,file):
        a=torch.cat([p.detach().flatten() for m in (self.rnn,self.head) for p in m.parameters()]).numpy()
        assert np.isfinite(a).all() and a.size==3*H*(N+H+2)+A*(H+1)
        file.write_text('// PPO route actor. PyTorch GRUCell r,z,n then 25 logits.\n'+'\n'.join(
            ','.join('%.9ef'%v for v in a[i:i+8])+',' for i in range(0,len(a),8))+'\n')
def ptr(x):return ct.c_void_p(x.data_ptr())
def train(args):
    lab=ct.CDLL(str(here/'arena.dll'))
    lab.step.restype=lab.reset.restype=None
    b=args.batch;t=args.t
    net=Route()
    if args.start:net.load_state_dict(torch.load(here/args.start,weights_only=True))
    opt=torch.optim.Adam(net.parameters(),lr=.003,eps=1.e-5)
    start=time.monotonic()
    X=torch.zeros(t+1,b,N);C=torch.zeros(t+1,b,8)
    R=torch.zeros(t,b);D=torch.zeros_like(R);P=torch.zeros_like(R)
    act=torch.zeros(t,b,dtype=torch.int32)
    adv=torch.zeros_like(R)
    for u in range(1,args.steps+1):
        stage=0 if u<=65 else 1 if u<=180 else 2 if u<=315 else 3
        if args.start:stage=4 if u%5!=0 else 3
        group=2 if stage>=3 and u%3==0 else 1
        end=[10,17,24,30,25][stage]
        entropy_cost=max(.005,.033-.032*u/args.steps)
        opt.param_groups[0]['lr']=args.lr*(1.-.79*u/args.steps)
        lab.reset(b,ct.c_uint32(0x9b31765*u+args.offset),stage,group,ptr(X[0]),ptr(C[0]))
        h=torch.zeros(2*b,H)
        with torch.no_grad():
            for k in range(t):
                logits,h=net(X[k],h)
                p=logits.log_softmax(-1)
                # Gumbel-max sampling without a Python loop over worlds.
                a=(p-torch.empty_like(p).exponential_().log()).argmax(-1,keepdim=True)
                act[k]=a[:,0].int()
                P[k]=p.gather(1,a)[:,0]
                lab.step(ptr(act[k]),ptr(X[k+1]),ptr(C[k+1]),ptr(R[k]),ptr(D[k]),end,stage)
                h*=(1-D[k,:,None]).repeat(2,1)
            vc=torch.cat((X,C),dim=-1)
            v=net.value(vc).squeeze(-1)
            carry=0.
            for k in reversed(range(t)):
                factor=.949*(1-D[k])
                delta=R[k]+factor*v[k+1]-v[k]
                carry=delta+.948*factor*carry
                adv[k]=carry
            returns=v[:-1]+adv
            adv.sub_(adv.mean()).div_(adv.std()+1.e-6)
        for epoch in range(3):
            for idx in torch.randperm(b).split(min(b,128)):
                seq=pair(X[:-1,idx]);hist=(1-D[:,idx,None]).repeat(1,2,1)
                h=torch.zeros(2*len(idx),H)
                outputs=[]
                for k in range(t):
                    h=net.rnn(seq[k],h)
                    outputs.append(h)
                    h=h*hist[k]
                scores=merge(net.head(torch.stack(outputs)))
                p=scores.log_softmax(-1)
                ratio=(p.gather(-1,act[:,idx,None].long()).squeeze(-1)-P[:,idx]).exp()
                w=adv[:,idx]
                policy=-torch.minimum(w*ratio,w*ratio.clamp(.8,1.2)).mean()
                ent=-(p.exp()*p).sum(-1).mean()
                loss_v=((net.value(vc[:-1,idx]).squeeze(-1)-returns[:,idx])**2).mean()
                loss=policy+loss_v*.65-entropy_cost*ent
                opt.zero_grad(set_to_none=True);loss.backward()
                torch.nn.utils.clip_grad_norm_(net.parameters(),.65)
                opt.step()
        if u==1 or u%10==0:
            print(f'{u:04} stage={stage} pack={group} decisions={u*t*b} contact={float((R>0).sum()/D.sum().clamp_min(1)):.3f} episodes={int(D.sum())//group} entropy={float(ent.detach()):.2f} t={time.monotonic()-start:.1f}s',flush=True)
        if u in [65,180,315,args.steps] or u%100==0:
            out=here/f'{args.name}{u:04}'
            torch.save(net.state_dict(),out.with_suffix('.pt'))
            net.export(out.with_suffix('.inl'))
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--name',default='paired')
    ap.add_argument('--steps',type=int,default=1050)
    ap.add_argument('--t',type=int,default=24)
    ap.add_argument('--batch',type=int,default=256)
    ap.add_argument('--offset',type=int,default=431)
    ap.add_argument('--lr',type=float,default=.0028)
    ap.add_argument('--start')
    train(ap.parse_args())
