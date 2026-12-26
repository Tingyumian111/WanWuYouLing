"""Recurrent PPO in the shipping logic at real 60 Hz, no renderer."""
from train import *
import sys
net=Route()
net.load_state_dict(torch.load(here/sys.argv[1],weights_only=True))
lib=ct.CDLL(str(here/'Tune.dll'))
lib.setup.restype=lib.play.restype=lib.parity.restype=None
def weights():
    return torch.cat([p.detach().flatten() for m in (net.rnn,net.head) for p in m.parameters()]).contiguous()
with torch.no_grad():
    x=torch.randn(100,N);y=torch.zeros(100,A);w=weights()
    lib.parity(ptr(w),ptr(x),ptr(y),len(x))
    h=torch.zeros(2,H);ls=[]
    for t in x:
        p,h=net(t.unsqueeze(0),h);ls.append(p)
    err=(y-torch.cat(ls)).abs().max().item()
    print('Max native/torch logit difference:',err)
    assert err<.00015
lib.setup()
opt=torch.optim.Adam([{'params':net.rnn.parameters(),'lr':.0005},
    {'params':net.head.parameters(),'lr':.00065},{'params':net.value.parameters(),'lr':.0018}],eps=1.e-5)
batch=56
steps=100
start=time.monotonic()
stats=[];total=0
for u in range(1,steps+1):
    bank=torch.zeros(2*batch,24,46)
    results=torch.zeros(batch,4)
    w=weights()
    lib.play(ptr(w),ptr(bank),batch,ct.c_uint(78493051+u*1981699),ptr(results))
    stats.append(results)
    x=bank[bank[:,0,42]>0].transpose(0,1).contiguous()
    length=int(x[:,:,42].sum(0).max())
    x=x[:length]
    valid=x[:,:,42]>0
    total+=int(valid.sum())
    with torch.no_grad():
        v=net.value(x[:,:,:40]).squeeze(-1)
        adv=torch.zeros_like(v)
        nv=carry=0.
        for k in reversed(range(length)):
            carry=(x[k,:,43]+.956*nv-v[k]+.956*.96*carry)*valid[k]
            adv[k]=carry;nv=v[k]*valid[k]
        returns=v+adv
        adv=(adv-adv[valid].mean())/(adv[valid].std()+1.e-6)
    for epoch in range(3):
        h=torch.zeros(2*x.shape[1],H);ls=[]
        for row in x:
            p,h=net(row[:,:32],h*(1.-row[:,45:46].repeat(2,1)))
            ls.append(p)
        logs=torch.stack(ls).log_softmax(-1)
        old=x[:,:,41]
        now=logs.gather(-1,x[:,:,40:41].long()).squeeze(-1)
        if not epoch:
            error=(old-now)[valid].abs().max().item()
            assert error<.0002,error
        ratio=(now-old).exp()
        pl=-torch.minimum(adv*ratio,adv*ratio.clamp(.85,1.15))[valid].mean()
        vl=((net.value(x[:,:,:40]).squeeze(-1)-returns)**2)[valid].mean()
        entropy=-(logs.exp()*logs).sum(-1)[valid].mean()
        loss=pl+.5*vl-.006*entropy
        opt.zero_grad(set_to_none=True);loss.backward()
        torch.nn.utils.clip_grad_norm_(net.parameters(),.75);opt.step()
    if u==1 or u%5==0:
        s=torch.cat(stats).sum(0).int().tolist()
        print(u,'episodes',batch*u,'routes',total,'hit/reclaim/escape/fall',s,'seconds',round(time.monotonic()-start,1),flush=True)
    if u%25==0:
        dest=here/f'valley{u:04}'
        if '--verify' in sys.argv:
            folder=here/'Verify';folder.mkdir(exist_ok=True);dest=folder/dest.name
        torch.save(net.state_dict(),dest.with_suffix('.pt'))
        net.export(dest.with_suffix('.inl'))
