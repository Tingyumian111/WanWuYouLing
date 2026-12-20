extends RefCounted
## 128 brief episodes. A stationary glimpse, one decision without fruit vision,
## then ordinary vision. The only reward is a real meal before the trial ends.
const World=preload("res://sim/world.gd")
const Body=preload("res://sim/body.gd")
const Grove=preload("res://sim/grove.gd")
const B=preload("res://sim/brain.gd")
const WIDTH=B.I+B.A+6
const N=128

static func collect(weights:PackedFloat32Array,seed0:int,roam:bool=false)->PackedFloat32Array:
	var buf=PackedFloat32Array()
	buf.resize(4*N*WIDTH)
	var w=World.new()
	w.training=true
	w.policy.weights=weights
	w.policy.recording=true
	for i in N:
		w.start({"seed":seed0*129+i,"rabbits":1,"trees":0,"fruit":0,"rocks":0})
		var r=w.s.live[1]
		r.p=Vector2(150,150)
		r.prev=r.p
		r.face=Vector2.RIGHT
		r.aim=r.face
		r.mp=w.rng.randf_range(21,91)
		var angle=w.rng.randf_range(0.0 if roam else .76,1.66)*(1 if i%2==0 else -1)
		var distance=w.rng.randf_range(2.48,3.7)
		Grove.drop(w,r.p+Vector2.from_angle(angle)*distance,w.rng.randf()<.38,0)
		w.field.reset(w.s)
		var view=w.field.sense(w.s,r)
		var x=B.features(r,view,0)
		var y=w.policy.forward(x,r.mem)
		var idx=i*WIDTH
		for j in B.I:buf[idx+j]=x[j]
		# Observation-only timestep. Probability of the externally held pose = 1.
		for j in range(1,B.A):buf[idx+B.I+j]=B.BANNED
		buf[idx+WIDTH-5]=y[B.A]
		buf[idx+WIDTH-3]=1
		if w.rng.randf()<.6 and (not roam or absf(angle)>.65):
			Grove.plant(w,r.p+Vector2(w.rng.randf_range(2.65,5.5),0),true)
		for step in [1,2]:
			w.s.tick=2+(step-1)*3
			if step==1:w.field.fruits.clear()
			view=w.field.sense(w.s,r)
			w.field.reset(w.s)
			w.policy.decide(w,r,view)
			for frame in 3:
				Body.advance(w,r)
				w.s.tick+=1
			var d=r.decision
			idx=(step*N+i)*WIDTH
			var obs:PackedFloat32Array=d.x
			var mask:PackedFloat32Array=d.offset
			for j in B.I:buf[idx+j]=obs[j]
			for j in B.A:buf[idx+B.I+j]=mask[j]
			buf[idx+WIDTH-6]=d.choice
			buf[idx+WIDTH-5]=d.value
			buf[idx+WIDTH-4]=d.logp
			buf[idx+WIDTH-3]=1
			buf[idx+WIDTH-2]=float(r.eaten>0)
	return buf
