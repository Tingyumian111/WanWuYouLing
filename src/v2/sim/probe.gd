extends RefCounted
## A paired test in a separate world. The only difference between the two
## conditions is the sign of the bearing seen during passive observation.
const World=preload("res://sim/world.gd")
const Grove=preload("res://sim/grove.gd")
const B=preload("res://sim/brain.gd")

static func run(mode:String,trial:int,side:int,gap:int)->Dictionary:
	var w=World.new()
	w.start({"seed":927101+trial,"rabbits":1,"trees":0,"fruit":0,"rocks":0,
		"trained":mode!="initial","ordinary":mode=="ordinary","memory":mode!="reset","delay":mode=="delay"})
	var r=w.s.live[1]
	r.p=Vector2(150,150)
	r.face=Vector2.RIGHT
	r.mp=32
	r.sex=trial%2
	var pos=r.p+Vector2.RIGHT.rotated(side*(.6+.008*trial))*11.0
	Grove.drop(w,pos,false,0)
	var view=w.field.sense(w.s,r)
	if view.slots[0]==null:return {}
	w.policy.forward(B.features(r,view,0),r.mem)
	Grove.remove(w,w.s.food.values()[0])
	Grove.plant(w,r.p+Vector2(3,0),true)
	for tick in gap-1:
		w.policy.forward(B.features(r,w.field.sense(w.s,r),0),r.mem)
	w.policy.decide(w,r,w.field.sense(w.s,r))
	return r.decision
