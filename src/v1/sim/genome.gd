extends RefCounted
## Genes carry a stable locus for lineage tracing. r.genes never changes during a life.
## r.rules is its working copy plus experience; a useful lesson can crystallise at conception.
const S=preload("res://sim/spec.gd")

static func random_stats(rng)->Dictionary:
	var d={}
	for k in S.LIMITS:
		var limits=S.LIMITS[k]
		d[k]=rng.randf_range(limits[0],limits[1])
	return d

static func random_condition(rng,k:int)->int:
	if rng.randf()<0.54: return S.ANY
	var options=[S.NEAR,S.FAR,S.LOW,S.HURT,S.FULL,S.BLOCKED]
	if k==S.FRUIT or k==S.STONE: options.append(S.HEAVY)
	if k==S.SAME or k==S.OTHER: options.append_array([S.HEAVY,S.RED,S.OLD,S.NEWBORN])
	return options[rng.randi()%options.size()]

static func action_pool(k:int)->Array:
	match k:
		S.EMPTY:return [S.REST,S.LEFT,S.RIGHT,S.JUMP,S.GO,S.DASH]
		S.INVITE:return [S.YES,S.NO]
		S.SOUND:return [S.GO,S.DASH,S.AWAY,S.LEFT,S.RIGHT,S.REST]
		S.OTHER:return [S.GO,S.DASH,S.AWAY,S.LEFT,S.RIGHT,S.REST,S.BITE,S.JUMP,S.ASK,S.GIFT]
		S.SAME:return [S.GO,S.DASH,S.AWAY,S.LEFT,S.RIGHT,S.REST,S.BITE,S.JUMP,S.GIFT]
	return [S.GO,S.DASH,S.AWAY,S.LEFT,S.RIGHT,S.REST,S.BITE,S.JUMP]

static func fresh(w,k:int,c:int,a:int,weight:float,src:int,origin:int)->Dictionary:
	w.s.locus+=1
	return {"k":k,"c":c,"a":a,"w":weight,"src":src,"origin":origin,
		"locus":w.s.locus,"parent_locus":0,"since":w.s.tick,"used":0,"wins":0,"last":w.s.tick}
static func random_genes(w,id:int)->Array:
	var genes=[]
	var rng=w.rng
	for i in rng.randi_range(3,6):
		var k=rng.randi_range(0,S.OTHER)
		var pool=action_pool(k)
		genes.append(fresh(w,k,random_condition(rng,k),pool[rng.randi()%pool.size()],rng.randf_range(.12,1.10),0,id))
	return genes

static func cross_stats(w,m:Dictionary,f:Dictionary)->Dictionary:
	var d={}
	for k in S.LIMITS:
		var limits=S.LIMITS[k]
		var v:float=m.g[k] if w.rng.randf()<.5 else f.g[k]
		if w.s.cfg.mutation and w.rng.randf()<.18:
			v+=w.rng.randfn(0,0.11)*(limits[1]-limits[0])
		d[k]=clampf(v,limits[0],limits[1])
	return d

static func inherited(h:Dictionary,source:int,t:int)->Dictionary:
	var g=h.duplicate()
	g.used=0
	g.wins=0
	g.src=source
	g.last=t
	return g
static func best_lesson(r:Dictionary)->Dictionary:
	var best={}
	var value=0.0
	for h in r.rules:
		if h.src==4 and h.wins>=2 and h.w>0.35:
			var q=h.w*minf(6,h.wins)
			if q>value:
				best=h
				value=q
	return best

static func child(w,m:Dictionary,f:Dictionary,id:int)->Dictionary:
	var cfg=w.s.cfg
	var rng=w.rng
	var t=w.s.tick
	var genes=[]
	if not cfg.generations:
		return {"g":random_stats(rng),"genes":random_genes(w,id)}
	# Select complete rules, merging shared ancestral loci.
	var available={}
	for parent in ([m] if m.id==f.id else [m,f]):
		for h in parent.genes:
			available[h.locus]=inherited(h,1 if parent.sex else 2,t)
	var keys=available.keys()
	var n=clampi(roundi((m.genes.size()+f.genes.size())*.5)+ (rng.randi_range(-1,1) if cfg.mutation else 0),3,S.SLOTS)
	while genes.size()<n and not keys.is_empty():
		var index=rng.randi()%keys.size()
		genes.append(available[keys[index]])
		keys.remove_at(index)
	if cfg.mutation:
		for i in genes.size():
			if rng.randf()>.09:continue
			var h=genes[i]
			var k=h.k
			if rng.randf()<.25:k=rng.randi_range(0,S.OTHER)
			var pool=action_pool(k)
			var a=h.a if pool.has(h.a) and rng.randf()<.55 else pool[rng.randi()%pool.size()]
			var c=h.c if h.k==k and rng.randf()<.55 else random_condition(rng,k)
			var new_gene=fresh(w,k,c,a,clampf(h.w+rng.randfn(0,.25),.05,1.65),3,id)
			new_gene.parent_locus=h.locus
			genes[i]=new_gene
		if genes.size()<S.SLOTS and rng.randf()<.12:
			var k=rng.randi_range(0,S.OTHER)
			var pool=action_pool(k)
			genes.append(fresh(w,k,random_condition(rng,k),pool[rng.randi()%pool.size()],rng.randf_range(.18,1.1),3,id))
	# Transmission is optional, bounded, and paid only on the first experience -> gene transition.
	if cfg.imprint:
		var parents=[m] if m.id==f.id else ([m,f] if rng.randf()<.5 else [f,m])
		for parent in parents:
			if parent.mp<=6 or rng.randf()>parent.g.save:continue
			var h=best_lesson(parent)
			if h.is_empty():continue
			var gene=inherited(h,5,t)
			gene.w=clampf(h.w*.64,.1,1.42)
			if genes.size()>=S.SLOTS: genes.remove_at(rng.randi()%genes.size())
			genes.append(gene)
			parent.mp-=2.0
			break
	return {"genes":genes,"g":cross_stats(w,m,f)}
