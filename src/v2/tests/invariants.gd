extends SceneTree
const World=preload("res://sim/world.gd")
const B=preload("res://sim/brain.gd")
const S=preload("res://sim/spec.gd")
const Body=preload("res://sim/body.gd")
const Grove=preload("res://sim/grove.gd")
const Field=preload("res://sim/field.gd")
var passed=0
var results=[]
func test(ok:bool,title:String):
	if not ok:
		results.append(title)
		push_error(title)
	else:passed+=1

func empty_world(n=1):
	var w=World.new()
	w.start({"rabbits":n,"trees":0,"rocks":0,"fruit":0,"mutation":false})
	for r in w.s.live.values():
		r.p=Vector2(100+r.id*2,100)
		r.face=Vector2.RIGHT if r.id==1 else Vector2.LEFT
		r.aim=r.face
		r.mp=90
	w.field.reset(w.s)
	return w

func vector(w,r):
	var view=w.field.sense(w.s,r)
	return [B.features(r,view,w.s.tick),B.offsets(r,view,w.s.tick)]
func vision():
	var w=empty_world()
	var r=w.s.live[1]
	var a=r.p+Vector2(4,0)
	var b=r.p+Vector2(8,0)
	Grove.plant(w,a,true)
	var reference=vector(w,r)
	var ob=w.s.fixed[-1]
	ob.high=5
	test(reference==vector(w,r),"unseen tree height does not change inputs")
	Grove.drop(w,b,false,0)
	test(reference==vector(w,r),"silent fruit cannot change features or mask")
	w.field.emit(w.s,b,51,"call",12)
	var obs=w.field.sense(w.s,r)
	test(obs.slots[7]!=null and obs.slots[0]==null,"sound does not reveal source identity")
	r.p.y+=3
	test(w.field.sense(w.s,r).slots[0]!=null,"side step reveals target")
	Grove.drop(w,r.p+Vector2(4,3),false,0)
	obs=w.field.sense(w.s,r)
	test(obs.slots[0].d<obs.slots[1].d,"two visible fruits sorted by distance")
	test(obs.rays.size()==18 and B.features(r,obs,1).size()==96,"input shape")
	var e=empty_world()
	var q=e.s.live[1]
	Grove.drop(e,q.p+Vector2(21,0),true,0)
	Grove.drop(e,q.p+Vector2(-5,0),true,0)
	test(e.field.sense(e.s,q).slots[0]==null,"distance and rear blind spot")
	var visible=empty_world(2)
	var a1=visible.s.live[1]
	var a2=visible.s.live[2]
	var x=vector(visible,a1)
	a2.mp=7
	a2.hp=61
	test(x==vector(visible,a1),"other rabbit exact hp and charge hidden")
	a2.p=a1.p+Vector2(9,0)
	Grove.plant(visible,a1.p+Vector2(4,0),true)
	visible.field.rebuild_animals(visible.s)
	test(visible.field.sense(visible.s,a1).slots[2]==null,"rabbit behind tree is invisible")

func pairing():
	var w=empty_world(2)
	var m=w.s.live[1]
	var f=w.s.live[2]
	var view=w.field.sense(w.s,m)
	test(B.offsets(m,view,0)[31]>B.BANNED,"proposal allowed")
	B.execute(m,view,35,0)
	Body.invite(w,m)
	test(f.request==1 and m.preg.is_empty(),"invitation does not force pregnancy")
	var reply=w.field.sense(w.s,f)
	var mask=B.offsets(f,reply,0)
	test(mask[33]>B.BANNED and mask[34]>B.BANNED and mask[0]>B.BANNED,"reply is optional")
	B.execute(f,reply,34,0)
	Body.advance(w,f)
	test(m.preg.is_empty() and f.request==0,"decline honored")
	w.s.tick=7
	B.execute(m,w.field.sense(w.s,m),35,w.s.tick)
	Body.invite(w,m)
	B.execute(f,w.field.sense(w.s,f),33,w.s.tick)
	Body.accept(w,f)
	test(m.preg.size()==2 and is_equal_approx(m.mp,40.0),"maternal choice and cost")
	m.mem[0]=.7
	w.s.tick=m.due
	Body.deliver(w,m)
	var baby=w.s.live[3]
	test(baby.growth==.6 and baby.mp==30 and baby.mem==B.zero_memory(),"newborn starts at 60 percent with fresh memory")
	test(baby.g==m.g and baby.g==f.g,"species limits fixed")
	var inherited=true
	for i in B.A:
		if baby.bias[i]!=m.bias[i] and baby.bias[i]!=f.bias[i]:inherited=false
	test(inherited,"behavioral biases come from parents")
	test(B.offsets(baby,w.field.sense(w.s,baby),w.s.tick)[31]==B.BANNED,"infants cannot propose")
	test(S.ACTIONS.size()==11,"only non-transfer actions exist")

func determinism():
	var w=World.new()
	w.start({"rabbits":40,"fruit":140})
	for i in 65:w.step()
	var valid=true
	for r in w.s.live.values():
		if not r.decision:continue
		var d=r.decision
		var total=0.0
		for i in B.A:
			total+=d.p[i]
			if d.offset[i]==B.BANNED and d.p[i]!=0:valid=false
		if absf(total-1.0)>.0001 or d.p[d.choice]<=0:valid=false
	test(valid,"normalized distribution and physical mask")
	var state="user://_neural_test.wwyl"
	test(w.save(state)==OK,"save")
	var other=World.new()
	test(other.restore(state)==OK,"restore")
	test(other.s.live[1].mem==w.s.live[1].mem,"memory persisted")
	for i in 48:
		w.step()
		other.step()
	test(w.rng.state==other.rng.state and w.s.count==other.s.count and w.s.live.keys()==other.s.live.keys(),"identical continuation")
	var identical=true
	for id in w.s.live:
		var a=w.s.live[id]
		var b=other.s.live[id]
		if a.p!=b.p or a.mem!=b.mem or a.mp!=b.mp:identical=false
	test(identical,"identical trajectories")
	DirAccess.remove_absolute(ProjectSettings.globalize_path(state))

func _initialize():
	vision()
	pairing()
	determinism()
	print("SIMULATION ",passed," checks passed, ",results.size()," failures ",results)
	quit(0 if not results else 1)
