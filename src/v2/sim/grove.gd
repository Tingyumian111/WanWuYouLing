extends RefCounted
## Fertility and fruiting live on the same clock as the animals. No respawn
## timer for harvested objects. Saplings require a viable fruit AND space.
const S=preload("res://sim/spec.gd")
const N=12
const PITCH=S.SIDE/N
static func cell(p:Vector2)->int:
	return clampi(int(p.y/PITCH),0,N-1)*N+clampi(int(p.x/PITCH),0,N-1)
static func layout(w):
	var s=w.s
	var rng=w.rng
	var hot=[]
	for i in 8:hot.append(S.pos(rng,26))
	for i in N*N:
		var p=Vector2((i%N+.5)*PITCH,(floori(float(i)/N)+.5)*PITCH)
		var rate=0.38+rng.randf_range(0,.23)
		for c in hot:rate+=.8*exp(-p.distance_squared_to(c)/2900.0)
		rate=clampf(rate,.35,1.9)
		s.soil.append({"level":110.0*rate,"rate":rate})
	for i in s.cfg.rocks:
		var p=S.pos(rng,6)
		var rad=rng.randf_range(.94,2.65)
		for j in 50:
			if w.field.vacant(p,rad+2):break
			p=S.pos(rng,6)
		s.oid-=1
		var ob={"id":s.oid,"kind":S.STONE,"p":p,"rad":rad,"high":float(rng.randf_range(.45,1.88))}
		s.fixed[ob.id]=ob
		w.field.add(w.field.solid,ob)
	for i in s.cfg.trees:
		var p=S.pos(rng,6)
		for j in 120:
			if w.field.vacant(p,11) and rng.randf()<s.soil[cell(p)].rate:break
			p=S.pos(rng,6)
		if w.field.vacant(p,3):plant(w,p,true)
	var anchors=s.fixed.values().filter(func(o):return o.kind==S.TRUNK)
	for i in s.cfg.fruit:
		var p=S.pos(rng)
		if i%4!=0 and not anchors.is_empty():
			var anchor=anchors[i%anchors.size()]
			p=around(w,anchor.p,5,14)
		elif not w.field.vacant(p,1):
			p=around(w,p,3,10)
		drop(w,p,rng.randf()<.36,rng.randi_range(-S.DAY*4,0))

static func around(w,center:Vector2,min_r:float,max_r:float)->Vector2:
	var q=center
	for i in 12:
		q=S.safe(center+Vector2.RIGHT.rotated(w.rng.randf()*TAU)*w.rng.randf_range(min_r,max_r),1.5)
		if w.field.vacant(q,.65):break
	return q
static func plant(w,p:Vector2,adult:bool):
	var s=w.s
	s.oid-=1
	var tree={"id":s.oid,"kind":S.TRUNK,"p":p,"rad":1.05 if adult else .48,"high":3.5,
		"born":s.tick-(w.rng.randi_range(6,59)*S.DAY if adult else 0),"sap":w.rng.randf_range(14,90) if adult else 4.0,
		"big":w.rng.randf()<.42,"life":w.rng.randi_range(88,148)*S.DAY}
	s.fixed[tree.id]=tree
	w.field.add(w.field.solid,tree)
	s.woods+=1
	if not adult:s.count.sprout+=1
static func drop(w,p:Vector2,big:bool,t:int):
	var s=w.s
	if not w.field.vacant(p,.48):return
	s.oid-=1
	var f={"id":s.oid,"p":p,"big":big,"born":t,"root":t+w.rng.randi_range(6,10)*S.DAY,"kind":S.FRUIT}
	s.food[f.id]=f
	w.field.add(w.field.fruits,f)
static func remove(w,f):
	w.s.food.erase(f.id)
	w.field.fruits[S.key(f.p)].erase(f)
static func step(w):
	var s=w.s
	var t=s.tick
	for land in s.soil:
		land.level=minf(225,land.level+land.rate*s.cfg.rain*1.72)
	# A dropped pit can also germinate after its fruit was eaten. Resolve only
	# after a delay, when the rabbit will usually have moved away.
	while not s.seeds.is_empty() and s.seeds[0].t<=t:
		var seed=s.seeds.pop_front()
		var ground=s.soil[cell(seed.p)]
		if ground.level>=25 and w.field.vacant(seed.p,12.0):
			plant(w,seed.p,false)
		else:
			ground.level+=2.0
	for tree in s.fixed.values():
		if tree.kind==S.STONE:continue
		if s.cfg.aging and t-tree.born>tree.life:
			w.field.solid[S.key(tree.p)].erase(tree)
			s.fixed.erase(tree.id)
			s.woods-=1
			s.soil[cell(tree.p)].level+=tree.sap*.6
			continue
		var land=s.soil[cell(tree.p)]
		var available=minf(land.level,2.35*sqrt(land.rate))
		land.level-=available
		tree.sap=maxf(0,tree.sap+available-.035)
		var mature=t-tree.born>S.DAY*3
		tree.rad=1.05 if mature else .48
		if tree.sap>=100 and mature:
			for i in (1 if tree.big else 2):
				drop(w,around(w,tree.p,2.6,21.0 if w.rng.randf()<.33 else 8.0),tree.big,t)
			tree.sap-=100
			tree.big=w.rng.randf()<(.72 if land.level<55 else .34)
	for f in s.food.values():
		if t<f.root:continue
		var land=s.soil[cell(f.p)]
		remove(w,f)
		if land.level>28 and w.field.vacant(f.p,9.4) and w.rng.randf() < (.8 if f.big else .49):
			plant(w,f.p,false)
		else:
			land.level+=14 if f.big else 7
