extends SceneTree
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
const B=preload("res://sim/body.gd")
const Brain=preload("res://sim/brain.gd")
const G=preload("res://sim/genome.gd")
const Field=preload("res://sim/field.gd")
var errors=0
var count=0
func confirm(ok,text):
	count+=1
	if not ok:
		errors+=1
		print("FAIL ",text)

func couple(n=2):
	var w=World.new()
	w.start({"seed":532,"rabbits":n,"trees":0,"rocks":0,"fruit":0})
	for r in w.s.live.values():
		r.p=Vector2(40.0+r.id*2.0,40)
		r.face=Vector2.RIGHT if r.sex==0 else Vector2.LEFT
		r.aim=r.face
		r.prev=r.p
		r.mp=96.0
		r.g.spirit=100.0
		r.max_mp=100.0
	w.field.reset(w.s)
	return w

func biology():
	var w=couple()
	var mom=w.s.live[1]
	var dad=w.s.live[2]
	w.s.tick=9
	mom.hp=mom.max_hp*.2
	B.refresh(mom,9,true)
	confirm(mom.red and not S.ready(mom,9),"injury blocks fertility")
	mom.hp=mom.max_hp
	B.refresh(mom,9,true)
	mom.target=2
	B.invite(w,mom)
	confirm(dad.request==1 and mom.preg.is_empty(),"no automatic mating")
	dad.pending=S.NO
	B.advance(w,dad)
	confirm(dad.request==0 and w.s.count.rejects==1 and not mom.preg,"decline")
	w.s.tick=16
	B.invite(w,mom)
	var before=mom.mp+dad.mp
	B.accept(w,dad)
	confirm(w.s.count.mates==1 and not mom.preg.is_empty(),"fertility")
	var sum=0.0
	for b in mom.preg:sum+=b.charge
	confirm(is_equal_approx(sum,60.0) and is_equal_approx(before-mom.mp-dad.mp,80.0),"birth energy")
	B.deliver(w,mom)
	var r=w.s.live[3]
	confirm(r.growth==.60 and is_equal_approx(r.max_hp,r.g.vital*.6) and not S.ready(r,16),"juvenile")
	confirm(w.s.family[3].mom==1 and w.s.family[1].kids[0]==3 and w.s.family[2].kids[0]==3,"pedigree")
	var grown=r.born+int(r.g.life*S.DAY*.81)
	B.refresh(r,grown,true)
	confirm(r.old and r.max_mp<r.g.spirit*.5,"coat and age")
	B.refresh(r,r.born+int(r.g.life*S.DAY)+1,true)
	confirm(r.max_mp==0 and r.mp==0,"end of life")
	var s=couple()
	var a=s.s.live[1]
	a.g.save=1.0
	s.s.live[2].g.save=0
	var lesson=G.fresh(s,S.FRUIT,S.ANY,S.BITE,1.0,4,a.id)
	lesson.wins=3
	a.rules.append(lesson)
	var kid=G.child(s,a,s.s.live[2],3)
	var h=kid.genes[-1]
	confirm(h.locus==lesson.locus and h.src==5 and a.mp==94.0,"lesson written at cost 2")
	var k=s.spawn(3,kid.g,kid.genes,Vector2(30,30),0,1,2,2,80.0)
	k.g.save=1.0
	var balance=k.mp
	s.s.cfg.mutation=false
	var g2=G.child(s,k,k,4)
	confirm(g2.genes.any(func(rule):return rule.locus==h.locus and rule.src==2) and k.mp==balance,"no repeated cost")
func physical():
	var w=couple()
	var r=w.s.live[1]
	w.s.tick=10
	var rock={"id":-20,"p":Vector2(43,40),"rad":.6,"kind":S.STONE,"high":1.5}
	w.s.fixed[-20]=rock
	w.field.reset(w.s)
	var q=w.field.sense(w.s,r)
	confirm(q[S.OTHER]==null and q[S.STONE]!=null,"occlusion")
	w.field.emit(w.s,Vector2(44,40),2,"奔跑",15)
	q=w.field.sense(w.s,r)
	confirm(q[S.OTHER]==null and q[S.SOUND]!=null,"hearing independent")
	w.s.fixed.clear()
	w.field.reset(w.s)
	var start=r.mp
	r.gait=1
	B.advance(w,r)
	confirm(absf(start-r.mp-r.cost*S.DT)<.001,"walking has no surcharge")
	start=r.mp
	r.gait=2
	B.advance(w,r)
	confirm(absf(start-r.mp-(r.cost+.2)*S.DT)<.001,"sprint")
	var a=couple(1)
	var animal=a.s.live[1]
	animal.p=Vector2(10,10)
	animal.g.speed=5
	animal.power=40.0
	animal.g.power=40.0
	animal.g.bulk=.9
	animal.gait=1
	animal.pending=S.JUMP
	rock.high=.48
	rock.p=Vector2(12.3,10)
	a.s.fixed[-20]=rock
	a.field.reset(a.s)
	for t in 7:
		a.s.tick=t+5
		B.advance(a,animal)
	confirm(animal.p.x>13.1 and animal.z==0 and animal.mp<95,"clear low obstacle")
	var b=couple(1)
	var animal2=b.s.live[1]
	animal2.p=Vector2(10,10)
	animal2.gait=1
	b.s.fixed[-20]=rock
	b.field.reset(b.s)
	for t in 7:
		b.s.tick=t+5
		B.advance(b,animal2)
	confirm(animal2.p.x<rock.p.x,"no automatic jump")
func reproducible():
	var base={"seed":11258,"rabbits":50,"trees":35,"fruit":150}
	var a=World.new()
	var b=World.new()
	a.start(base)
	b.start(base)
	for i in 180:
		a.step()
		b.step()
	confirm(hash(a.s)==hash(b.s) and a.rng.state==b.rng.state,"deterministic start")
	var n="user://_wwyl_selftest_"+str(OS.get_process_id())
	var err=a.save(n)
	confirm(err==OK,"write snapshot")
	confirm(a.save(n)==OK,"replace snapshot")
	var c=World.new()
	confirm(c.restore(n)==OK,"read snapshot")
	print("Before resume: ",hash(a.s)," / ",hash(c.s))
	confirm(hash(a.s)==hash(c.s) and a.rng.state==c.rng.state,"snapshot matched")
	for i in 500:
		a.step()
		c.step()
		if i%50==0:
			if hash(a.s)!=hash(c.s):
				for k in a.s:
					if hash(a.s[k])!=hash(c.s[k]):print("difference at ",i," field ",k)
				break
	print("After resume: ",hash(a.s)," / ",hash(c.s))
	confirm(hash(a.s)==hash(c.s) and a.rng.state==c.rng.state,"resume reproduces future")
	DirAccess.remove_absolute(ProjectSettings.globalize_path(n))
	var d=World.new()
	d.start({"rabbits":34,"learning":false,"sexual":false,"aging":false,"trees":10,"fruit":60})
	for i in 90:d.step()
	confirm(d.s.count.mates>0 and d.s.count.born>0,"clonal mode")
	confirm(d.s.count.learn==0 and d.s.count.taught==0,"disable learning")
	print(d.summary())

func _initialize():
	biology()
	physical()
	reproducible()
	print("TOTAL ",count," assertions  FAIL ",errors)
	quit(1 if errors else 0)
