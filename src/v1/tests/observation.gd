extends SceneTree
## End-to-end witness, deliberately rerun from a plain default world. The
## authored replay may select moments, but may never change a single decision.
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
const Census=preload("res://sim/census.gd")
const Brain=preload("res://sim/brain.gd")
const Grove=preload("res://sim/grove.gd")
var checks=0
var faults=0
func verify(ok:bool,text:String):
	checks+=1
	if not ok:
		faults+=1
		print("FAIL ",text)

func verify_story():
	var a=World.new()
	a.start()
	var base=Census.gather(a)
	var bite=base.genes.filter(func(h):return h.caption=="灵果 → 撕咬")
	print("DAY ZERO  unconditional bite ",bite)
	for tick in [83,128,149,194,273,323]:
		while a.s.tick<tick:a.step()
		var b=World.new()
		verify(b.restore("res://examples/trace_%d.wwyl"%tick)==OK,"read witness "+str(tick))
		verify(hash(a.s)==hash(b.s) and a.rng.state==b.rng.state,"natural trajectory "+str(tick))
		var mother=a.s.live[202]
		var from_mother=mother.rules.filter(func(h):return h.locus==1478)
		if tick==83:verify(not mother.has_food_logic and mother.genes.size()==3,"no innate fruit cues")
		if tick==128:verify(from_mother.size()==1 and from_mother[0].src==4 and mother.eaten==1 and mother.fx=="+51","learned the rule")
		if tick==149:verify(mother.growth>=1 and from_mother[0].wins>=2 and mother.fx=="+39","retained on a second meal")
		if tick==194:verify(mother.preg.size()==2 and mother.preg[0].father==38,"twins conceived")
		if tick>=273:
			var daughter=a.s.live[260]
			var trait0=daughter.genes.filter(func(h):return h.locus==1478)
			verify(daughter.mom==202 and trait0.size()==1 and trait0[0].src==5,"inherited at birth")
			if tick==273:verify(daughter.eaten==0,"prior to first meal")
			if tick==323:
				print("Daughter history ",daughter.journal)
				verify(daughter.eaten==1 and daughter.applied==1 and daughter.active==1478 and daughter.fx=="+69","inherited rule used")
				verify(a.s.milestones.proof.id==260 and not a.s.assisted,"without control")
				verify(daughter.rules.any(func(h):return h.src==4 and h.a==S.GO and h.k==S.FRUIT and h.c==S.ANY and h.wins>0),"separate learned approach")
				verify(daughter.journal.filter(func(ev):return ev[1].begins_with("传给 ")).size()==2,"two gifts")
	for i in 16:a.step()
	print("After final meal  ",a.s.live[260].reason," ",a.s.live[260].eaten,"  ",a.s.live[260].p)

func verify_founders():
	var a=World.new()
	var b=World.new()
	var c=World.new()
	var seed0={"seed":81009}
	a.start(seed0)
	for age in [100,365]:
		var stock=World.example_stock(age)
		verify(stock.members.size()==(159 if age==100 else 24),"stock size "+str(age))
		b.start(seed0,stock)
		c.start(seed0,stock)
		verify(hash(a.s.fixed)==hash(b.s.fixed) and hash(a.s.food)==hash(b.s.food),"unchanged map")
		verify(a.rng.state==b.rng.state and b.s.live[198].p==a.s.live[198].p,"unchanged deployment")
		verify(hash(b.s)==hash(c.s),"repeatable deployment")
		var pool={}
		var unremembered=true
		for r in b.s.live.values():
			pool[r.donor]=true
			if r.genes.size()!=r.rules.size() or r.eaten>0 or r.mom or r.gen!=1:unremembered=false
			for h in r.genes:
				if h.src or h.wins or h.used or h.origin!=r.id:unremembered=false
		verify(pool.size()==stock.members.size() and unremembered,"donors copied once before reuse, no learned memory")
		if age==100:
			for i in 91:b.step()
			var path="user://_test_pool"+str(OS.get_process_id())
			verify(b.save(path)==OK and c.restore(path)==OK,"save imported world")
			DirAccess.remove_absolute(ProjectSettings.globalize_path(path))
			for i in 50:
				b.step()
				c.step()
			verify(hash(b.s)==hash(c.s),"imported world restorable")
			var state=hash(b.s)
			var rng=b.rng.state
			var report=Census.gather(b)
			verify(state==hash(b.s) and rng==b.rng.state,"read-only report")
			var living=0
			for row in report.lines:living+=row.num
			verify(living==b.s.live.size(),"no double counted family members")

func verify_cross():
	var E=preload("res://sim/experiments.gd")
	var worlds=[]
	for mode in ["wild","rules100","traits100","stock100"]:
		var opt=E.settings(mode,81001)
		var w=World.new()
		w.start(opt.cfg,E.make_stock(opt.source,opt.part))
		worlds.append(w)
	var wild=worlds[0].s
	var rules=worlds[1].s
	var traits=worlds[2].s
	var both=worlds[3].s
	var traits_equal=true
	var rules_equal=true
	var initial_equal=true
	for id in wild.live:
		var a=wild.live[id]
		var b=rules.live[id]
		var c=traits.live[id]
		var d=both.live[id]
		if hash(a.g)!=hash(b.g) or hash(c.g)!=hash(d.g):traits_equal=false
		if hash(a.genes)!=hash(c.genes) or hash(b.genes)!=hash(d.genes):rules_equal=false
		if a.p!=b.p or a.p!=c.p or a.p!=d.p or a.born!=b.born or a.born!=c.born or a.born!=d.born:initial_equal=false
	verify(traits_equal,"isolated numeric traits")
	verify(rules_equal,"isolated behavioral rules")
	verify(initial_equal,"matched maps, positions and ages")
	var data=E.data()
	if data:
		for i in 3:
			for mode in E.SERIES[i]:
				verify(data[mode].size()==E.N[i],"all trial rows "+mode)

func verify_limits():
	var a=World.new()
	a.start({"trees":0,"fruit":0,"rocks":0,"rabbits":2,"seed":3461})
	var r=a.s.live[1]
	var other=a.s.live[2]
	r.p=Vector2(140,140)
	other.p=Vector2(125,140)
	r.face=Vector2.RIGHT
	r.aim=r.face
	a.field.reset(a.s)
	Grove.drop(a,Vector2(132,140),true,0)
	var slots=a.field.sense(a.s,r)
	verify(slots[S.FRUIT]==null and slots[S.OTHER]==null,"blind sector")
	a.field.emit(a.s,other.p,other.id,"声响",21.0)
	r.g.ear=21
	slots=a.field.sense(a.s,r)
	verify(slots[S.SOUND]!=null and slots[S.FRUIT]==null,"noise is not sight")
	r.mp=.0001
	other.mp=.0001
	a.step()
	verify(a.s.live.is_empty() and a.s.count.hunger==2 and a.s.dead.size()==2,"extinction")
	a.step()
	verify(a.s.tick==1,"clock stops on extinction")
	verify(a.gene_pool().is_empty() and Census.gather(a).lines.is_empty(),"empty population inspection")

func _initialize():
	verify_story()
	verify_founders()
	verify_cross()
	verify_limits()
	print("OBSERVATIONS ",checks,"  FAIL ",faults)
	quit(1 if faults else 0)
