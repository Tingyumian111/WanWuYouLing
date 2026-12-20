extends RefCounted
## Shared recurrent actor-critic. One immutable set of weights per valley.
## Features and legal actions depend only on body and perception.
const S=preload("res://sim/spec.gd")
const I=96
const H=12
const A=38
const O=A+1
const W=(I+H+1)*H*3
const COUNT=W+(H+1)*O
const BANNED=-10000.0
const DIRECTIONS=[0.0,0.0,-.56,.56,-1.48,1.48,0.0,0.0]
const FREE=["停留","直行","向左走","向右走","大幅左转","大幅右转","向前跑","跳跃"]
const NAMES=["灵果 1","灵果 2","异性 1","异性 2","同性","灵树","岩石","声源"]
const SOCIAL=["邀约异性 1","邀约异性 2","接受邀约","拒绝邀约","邀约异性 1 · 双仔","邀约异性 2 · 双仔","接受邀约 · 双仔"]
var weights:PackedFloat32Array
var signature:String
var recording=false

func load_model(trained:bool,ordinary:bool=false,delay:bool=false):
	var path="res://models/"+("initial" if not trained else ("ordinary" if ordinary else ("delay" if delay else "valley")))+".f32"
	var raw=FileAccess.get_file_as_bytes(path)
	assert(raw.size()==4*COUNT,"Missing or invalid weights")
	weights=raw.to_float32_array()
	signature=FileAccess.get_sha256(path).left(16)

static func zero_memory()->PackedFloat32Array:
	var h=PackedFloat32Array()
	h.resize(H)
	return h

static func name_of(a:int)->String:
	if a<8:return FREE[a]
	if a>=31:return SOCIAL[a-31]
	return ["走向","跑向","咬"][(a-8)/8]+NAMES[a%8]

static func features(r:Dictionary,obs:Dictionary,t:int)->PackedFloat32Array:
	var x=PackedFloat32Array([r.hp/r.max_hp,r.mp/120.0,r.mp/maxf(.001,r.max_mp),r.growth,
		float(r.sex),float(S.ready(r,t)),float(obs.invite!=null),float(r.blocked),
		r.pace/6.45,float(r.old),float(not r.preg.is_empty()),r.z,float(t-r.jaw>=6),float(r.request!=0 and t<=r.until)])
	x.append_array(obs.rays)
	x.resize(I)
	var p:Vector2=r.p
	var f:Vector2=r.face
	for i in 8:
		var q=obs.slots[i]
		if q==null:continue
		var u:Vector2=p.direction_to(q.p)
		var j=32+i*8
		x[j]=1.0-q.d/24.0
		x[j+1]=f.dot(u)
		x[j+2]=f.cross(u)
		x[j+3]=float(q.close)
		x[j+4]=q.scale
		x[j+5]=q.h
		x[j+6]=float(q.red)
		x[j+7]=float(q.old)
	return x

static func offsets(r:Dictionary,obs:Dictionary,t:int)->PackedFloat32Array:
	var m:PackedFloat32Array=r.bias.duplicate()
	var can_run:bool=r.preg.is_empty()
	if not can_run:m[6]=BANNED
	if r.air or t-r.landed<2 or r.mp<=S.jump_cost(r):m[7]=BANNED
	for i in 8:
		var q=obs.slots[i]
		if q==null:m[8+i]=BANNED
		if q==null or not can_run:m[16+i]=BANNED
		if i<7 and (q==null or not q.close or t-r.jaw<6 or r.air):m[24+i]=BANNED
	var ready=S.ready(r,t) and not r.air
	for i in 2:
		var q=obs.slots[2+i]
		if not ready or t-r.invite_at<5 or q==null or q.d>5.4:
			m[31+i]=BANNED
			m[35+i]=BANNED
		if r.sex:m[35+i]=BANNED
	if not ready or obs.invite==null:
		m[33]=BANNED
		m[37]=BANNED
	if r.sex:m[37]=BANNED
	if obs.invite==null or r.air:m[34]=BANNED
	return m

# GRU with reset-before candidate, row-major input weights and final bias row.
func forward(x:PackedFloat32Array,h:PackedFloat32Array)->PackedFloat32Array:
	var w:PackedFloat32Array=weights
	var gates:PackedFloat32Array=w.slice(W-3*H,W)
	for i in I+H:
		var a:float=x[i] if i<I else h[i-I]
		if a==0.0:continue
		var k=i*3*H
		for j in (3*H if i<I else 2*H):
			gates[j]+=a*w[k+j]
	for j in 2*H:gates[j]=1.0/(1.0+exp(-gates[j]))
	for i in H:
		var a=h[i]*gates[H+i]
		var k=(I+i)*3*H+2*H
		for j in H:gates[2*H+j]+=a*w[k+j]
	var y:PackedFloat32Array=w.slice(COUNT-O,COUNT)
	for i in H:
		h[i]=gates[i]*h[i]+(1.0-gates[i])*tanh(gates[2*H+i])
		var k=W+i*O
		for j in O:y[j]+=w[k+j]*h[i]
	return y

static func distribution(y:PackedFloat32Array,m:PackedFloat32Array)->PackedFloat32Array:
	var p=PackedFloat32Array()
	p.resize(A)
	var top=-INF
	for i in A:
		p[i]=m[i]+y[i]
		top=maxf(top,p[i])
	var total=0.0
	for i in A:
		p[i]=exp(p[i]-top)
		total+=p[i]
	for i in A:p[i]/=total
	return p

func decide(w,r:Dictionary,obs:Dictionary):
	var t:int=w.s.tick
	var x=features(r,obs,t)
	var m=offsets(r,obs,t)
	if not w.s.cfg.memory:r.mem=zero_memory()
	var y=forward(x,r.mem)
	var p=distribution(y,m)
	var u:float=w.rng.randf()
	var a=0
	for i in A:
		if p[i]>0:a=i
		u-=p[i]
		if u<0:break
	if recording:
		r.decision={"x":x,"offset":m,"choice":a,"value":y[A],"logp":log(maxf(1e-30,p[a]))}
	else:
		r.decision={"x":x,"offset":m,"p":p,"choice":a,"value":y[A],"slots":obs.slots,"rays":obs.rays,"origin":r.p,"dir":r.face}
	r.choices+=1
	execute(r,obs,a,t)

static func execute(r:Dictionary,obs:Dictionary,a:int,t:int):
	var act:int=S.REST
	var q=null
	if a<8:
		act=[S.REST,S.GO,S.LEFT,S.RIGHT,S.LEFT,S.RIGHT,S.DASH,S.JUMP][a]
	elif a<31:
		q=obs.slots[a%8]
		act=S.GO if a<16 else (S.DASH if a<24 else S.BITE)
	elif a in [31,32,35,36]:
		q=obs.slots[2+(a-31)%4]
		act=S.ASK
	else:
		q=obs.invite
		act=S.NO if a==34 else S.YES
	if act==S.ASK or act==S.YES:r.litter_choice=2 if a>=35 else 1
	r.aim=r.face.rotated(DIRECTIONS[a]) if a<8 else r.p.direction_to(q.p)
	if r.aim.length_squared()<.001:r.aim=r.face
	r.act=act
	r.gait=2 if act==S.DASH else int(act in [S.GO,S.LEFT,S.RIGHT,S.JUMP])
	r.pending=act
	r.target=0 if q==null else q.id
	r.cue=0 if q==null else q.k
	r.goal=r.p+r.aim*4 if q==null else q.p
	r.thought=t
	r.last_act=a
	r.reason=name_of(a)
