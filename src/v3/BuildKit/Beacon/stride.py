from train import *
lib=ct.CDLL(str(here/'Stride.dll'))
lib.init.restype=lib.rollout.restype=None
lib.init()
torch.manual_seed(510461)
actor=nn.Sequential(nn.Linear(16,32),nn.Tanh(),nn.Linear(32,21))
critic=nn.Sequential(nn.Linear(16,32),nn.Tanh(),nn.Linear(32,1))
opt=torch.optim.Adam([*actor.parameters(),*critic.parameters()],lr=.006)
def weights():
    return torch.cat([p.detach().flatten() for p in actor.parameters()]).contiguous()
flip=torch.ones(16);flip[[2,4,12]]=-1
def scores(x):
    s=actor(x);s1=actor(x*flip).reshape(-1,3,7).flip(-1).reshape(-1,21)
    mask=torch.cat((torch.ones_like(x[:,:1]),x[:,5:7]),1)
    return ((s+s1)*.5).masked_fill(mask.repeat_interleave(7,1)==0,-1.e8)
batch=160;steps=320
start=time.monotonic()
success=[];decisions=0
for k in range(1,steps+1):
    data=torch.zeros(batch,18,20);stats=torch.zeros(batch);w=weights()
    lib.rollout(ptr(w),ptr(data),batch,ct.c_uint(225421811+k*9013289),ptr(stats))
    with torch.no_grad():
        m=data[:,:,18]>0
        valid=m.sum().item();decisions+=valid
        success.append(stats.mean().item())
        v=critic(data[:,:,:16]).squeeze(-1)*m
        adv=torch.zeros_like(v);nv=0;carry=0
        for t in reversed(range(18)):
            carry=(data[:,t,19]+.976*nv-v[:,t]+.95*carry)*m[:,t]
            adv[:,t]=carry;nv=v[:,t]
        adv=adv[m];target=adv+v[m]
        adv=(adv-adv.mean())/(adv.std()+1.e-6)
        d=data[m];x=d[:,:16]
    opt.param_groups[0]['lr']=.007*(1.-.84*k/steps)
    for epoch in range(4):
        p=scores(x).log_softmax(-1)
        prob=p.gather(1,d[:,16:17].long()).squeeze(-1)
        if epoch==0:assert (prob-d[:,17]).abs().max()<.00005
        ratio=(prob-d[:,17]).exp()
        loss=-torch.minimum(ratio*adv,ratio.clamp(.82,1.18)*adv).mean()
        vl=(critic(x).squeeze(-1)-target).square().mean()
        entropy=-(p.exp()*p).sum(-1).mean()
        opt.zero_grad(set_to_none=True)
        (loss+.6*vl-.008*entropy).backward()
        torch.nn.utils.clip_grad_norm_(actor.parameters(),.5);opt.step()
    if k%10==0 or k==1:
        print(k,batch*k,decisions,'10-batch contact',round(np.mean(success[-10:]),3),'seconds',round(time.monotonic()-start,1),flush=True)
    if k%80==0:
        f=here/f'stride{k:04}'
        torch.save(actor.state_dict(),f.with_suffix('.pt'))
        a=weights().numpy()
        assert np.isfinite(a).all()
        f.with_suffix('.inl').write_text('// Final stride PPO actor.\n'+'\n'.join(','.join('%.9ef'%v for v in a[j:j+8])+',' for j in range(0,len(a),8))+'\n')
