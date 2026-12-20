extends SceneTree
## Local trainer worker. Uses the same senses, physics and action sampling as the viewer.
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
const Body=preload("res://sim/body.gd")
const B=preload("res://sim/brain.gd")
const Grove=preload("res://sim/grove.gd")
const N=64
const T=32
const STRIDE=B.I+B.A+6

var roam=false
var open_plain=false
func collect(weights:PackedFloat32Array,seed0:int)->PackedFloat32Array:
	var rows=PackedFloat32Array()
	rows.resize((T+1)*N*STRIDE)
	var w=World.new()
	w.training=true
	w.policy.weights=weights
	w.policy.recording=true
	w.start({"seed":seed0,"rabbits":N,"fruit":[200,320,470,580][seed0%4],"rocks":110})
	if open_plain:
		# One sparser training valley, with longer stretches of empty terrain.
		w.start({"seed":seed0,"rabbits":N,"fruit":12,"trees":0,"rocks":3})
	var founders=w.s.live.values()
	var food=w.s.food.values()
	var rng=w.rng
	# Vary age, fullness and density to sample encounters, never demonstrate actions.
	for i in N:
		var r=founders[i]
		if i%6==0 or rng.randf()<.13:
			r.growth=rng.randf_range(.6,.99)
			Body.refresh(r,0,true)
		elif rng.randf()<.12:r.cool=72
		r.mp=r.max_mp*rng.randf_range(.24,.99)
		if open_plain:
			r.p=Grove.around(w,Vector2(22+36*(i%8),22+36*(i/8)),1,4)
		elif i%4==1 and seed0%3!=0:
			r.p=Grove.around(w,founders[i-1].p,1.25,6.5)
		elif i%4==2:r.p=Grove.around(w,food[rng.randi()%food.size()].p,1.2,8.0)
		r.prev=r.p
		r.last_gain=0.0
		r.prev_hp=r.hp
		r.prev_growth=r.growth
		r.prev_breed=r.last_breed
		r.prev_food=0
		r.prev_mp=r.mp
		r.origin=r.p
		r.extent=0.0
	for step in T+1:
		for tick in S.STEP:
			w.step()
			for i in range(posmod(-w.s.tick-1,S.STEP),N,S.STEP):
				var r=founders[i]
				var idx=(step*N+i)*STRIDE
				if r.dead and r.dead<w.s.tick:continue
				var d=r.decision
				if d.is_empty():continue
				var x:PackedFloat32Array=d.x
				var offset:PackedFloat32Array=d.offset
				for j in B.I:rows[idx+j]=x[j]
				idx+=B.I
				for j in B.A:rows[idx+j]=offset[j]
				idx+=B.A
				rows[idx]=d.choice
				rows[idx+1]=d.value
				rows[idx+2]=d.logp
				rows[idx+3]=1.0
		# Body costs and events since last decision. Same pairing payoff for either litter.
		for i in N:
			var r=founders[i]
			var idx=(step*N+i+1)*STRIDE
			if not rows[idx-3]:continue
			var gain:float=r.gained-r.last_gain
			var breed:bool=r.last_breed!=r.prev_breed
			var expense=maxf(0,r.prev_mp+gain-r.mp-((30.0 if r.sex else 50.0) if breed else 0.0))
			var meal:float=minf(1.3,gain/36.0)+.90*(r.growth-r.prev_growth)
			var feedback=meal+(.95 if breed else 0.0)-.045*expense
			if r.eaten>r.prev_food:feedback-=.07
			if r.hp<r.prev_hp:feedback-=.12
			if r.blocked and r.gait:feedback-=.022
			if roam:
				# Small training-only reward for extending the explored radius.
				# Repeated laps do not produce additional reward. No goal coordinates.
				var distance:float=r.p.distance_to(r.origin)
				feedback+=(.065 if open_plain else .012)*maxf(0,distance-r.extent)
				r.extent=maxf(distance,r.extent)
			if r.dead:feedback-=1.5
			rows[idx-2]=feedback
			rows[idx-1]=float(breed)
			r.last_gain=r.gained
			r.prev_mp=r.mp
			r.prev_growth=r.growth
			r.prev_hp=r.hp
			r.prev_breed=r.last_breed
			r.prev_food=r.eaten
	return rows

func _initialize():
	var a=OS.get_cmdline_user_args()
	var dir:String=a[0]
	var worker=int(a[1])
	var round_id=int(a[3])
	roam=a.size()>5 and a[5]=="roam"
	open_plain=worker==2 and a.size()>6 and a[6]=="plains"
	var deadline=Time.get_ticks_msec()+90000
	while Time.get_ticks_msec()<deadline:
		if FileAccess.file_exists(dir+"/stop"):quit();return
		var input=dir+"/w%d"%round_id
		if not FileAccess.file_exists(input):
			OS.delay_msec(5)
			continue
		# Windows can briefly deny shared reads just after the atomic rename.
		var job=FileAccess.open(input,FileAccess.READ)
		if not job or job.get_length()!=B.COUNT*4:
			OS.delay_msec(5)
			continue
		var params=job.get_buffer(B.COUNT*4).to_float32_array()
		job.close()
		if params.size()!=B.COUNT:continue
		var seed0=int(a[2])+round_id*997+worker*37
		var rows=collect(params,seed0)
		if worker==0 and a.size()>4 and a[4]=="delay":
			rows.append_array(preload("res://tools/delay.gd").collect(params,seed0,roam))
		var output=dir+"/s%d_%d"%[round_id,worker]
		var f=FileAccess.open(output+".part",FileAccess.WRITE)
		f.store_buffer(rows.to_byte_array())
		f.close()
		if DirAccess.rename_absolute(output+".part",output)!=OK:quit(3);return
		deadline=Time.get_ticks_msec()+90000
		round_id+=1
		if round_id%30==0:quit();return
	quit(4)
