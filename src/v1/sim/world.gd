extends RefCounted
const S=preload("res://sim/spec.gd")
const Field=preload("res://sim/field.gd")
const Brain=preload("res://sim/brain.gd")
const Body=preload("res://sim/body.gd")
const G=preload("res://sim/genome.gd")
const Grove=preload("res://sim/grove.gd")
const VERSION=5
const MAX_ARCHIVE=2400
var s:Dictionary
var rng=RandomNumberGenerator.new()
var field=Field.new()

func start(opts:Dictionary={}, stock:Dictionary={}):
	var cfg=S.clamp_config(opts)
	rng=RandomNumberGenerator.new()
	rng.seed=cfg.seed
	field=Field.new()
	s={"version":VERSION,"cfg":cfg,"tick":0,"uid":0,"oid":0,"locus":0,"control":0,"assisted":false,
		"live":{},"dead":{},"family":{},"fixed":{},"food":{},"seeds":[],"noises":[],"soil":[],"woods":0,
		"events":[],"milestones":{},"samples":[],"marked":[],"roll":{},"max_gen":1,"frozen":"",
		"count":{"born":0,"eaten":0,"learn":0,"dead":0,"age":0,"hunger":0,"hurt":0,
		"mates":0,"offers":0,"rejects":0,"taught":0,"sprout":0,"bite":0,"gifts":0,
		"applied":0,"explore_eat":0,"litters":0,"jump":0}}
	Grove.layout(self)
	# The landscape, spawn points and initial charge fractions use identical
	# random draws for wild and transplanted founders. Only DNA is replaced.
	var donors=[]
	var picker=RandomNumberGenerator.new()
	picker.seed=cfg.seed^908963
	if stock.get("members",[]).size()>0:
		s.stock=stock.duplicate(true)
		s.assisted=stock.get("assisted",false)
	for i in cfg.rabbits:
		s.uid+=1
		var p=S.pos(rng)
		for j in 120:
			if field.vacant(p,1.5):break
			p=S.pos(rng)
		var g=G.random_stats(rng)
		var genes=G.random_genes(self,s.uid)
		var from_id=0
		if s.has("stock"):
			if donors.is_empty():donors=s.stock.members.duplicate()
			var donor=donors.pop_at(picker.randi()%donors.size())
			from_id=donor.id
			if s.stock.get("part","both")!="rules":
				g=donor.g.duplicate()
			if s.stock.get("part","both")!="traits":
				genes=[]
				for h in donor.genes:
					genes.append(G.fresh(self,h.k,h.c,h.a,h.w,0,s.uid))
		var r=spawn(s.uid,g,genes,p,i%2,0,0,1,g.spirit*rng.randf_range(.53,.83))
		if from_id:
			r.donor=from_id
			var part_name={"both":"本能与特征","rules":"行为规则","traits":"数值特征"}[s.stock.get("part","both")]
			log_r(r,part_name+"来自原谷 "+S.num(from_id),2)
		r.born=-rng.randi_range(0,5*S.DAY)
		s.family[r.id].born=r.born
	announce("溪谷初生 · %d 只灵兔"%s.live.size(),0,0)
	if s.has("stock"):
		announce("从种子 %d 第 %d 日迁入种群特征"%[s.stock.seed,s.stock.day],0,2)
	sample()

static func example_stock(after:int)->Dictionary:
	var f=FileAccess.open_compressed("res://examples/stock_%d.wwyl"%after,FileAccess.READ,FileAccess.COMPRESSION_ZSTD)
	if not f:return {}
	var read=f.get_var(false)
	return read if read is Dictionary else {}

func gene_pool()->Dictionary:
	if not s.live:return {}
	var members=[]
	for r in s.live.values():
		var original=[]
		for g in r.genes:
			original.append({"a":g.a,"k":g.k,"c":g.c,"w":g.w})
		members.append({"id":r.id,"genes":original,"g":r.g.duplicate()})
	return {"members":members,"seed":s.cfg.seed,"day":1+s.tick/S.DAY,"assisted":s.assisted,"generation":s.max_gen}

func spawn(id:int,g:Dictionary,genes:Array,p:Vector2,sex:int,mother:int,father:int,gen:int,spirit:float)->Dictionary:
	var newborn=mother!=0
	var fraction=.60 if newborn else 1.0
	var dir=Vector2.RIGHT.rotated(rng.randf()*TAU)
	var r={"id":id,"sex":sex,"p":p,"prev":p,"face":dir,"aim":dir,
		"g":g,"genes":genes,"rules":genes.duplicate(true),"trace":[],"journal":[],"learned":0,
		"mom":mother,"dad":father,"gen":gen,"born":s.tick,"dead":0,"why":"","last_food":-200,
		"growth":fraction,"old":false,"red":false,"size":fraction*g.bulk,"rad":fraction*g.bulk*.57,
		"hp":g.vital*fraction,"max_hp":g.vital*fraction,"mp":minf(spirit,g.spirit*fraction),"max_mp":g.spirit*fraction,
		"speed":g.speed*fraction,"power":g.power*fraction,"cost":S.base_cost(g),
		"goal":p,"target":0,"active":0,"cue":0,"act":0,"thought":0,"pending":0,"reason":"感知四周",
		"fail":0,"blocked":false,"seen":[],"heard":Vector2(-99,-99),
		"step":rng.randf()*TAU,"pace":0.0,"gait":0,"z":0.0,"air":0,"jump_h":0.0,
		"jaw":-20,"landed":0,"last_hit":-200,"flash":-200,"fx":"","cool":0,
		"preg":[],"due":0,"request":0,"until":0,"calling":0,"invite_at":-200,
		"child_count":0,"eaten":0,"last_breed":-200,"taught":0,"has_eat":false,"has_food_logic":false,"first_meal":-1,"applied":0,"human":false}
	for h in genes:
		if h.k==S.FRUIT:r.has_food_logic=true
		if h.k==S.FRUIT and h.a==S.BITE:r.has_eat=true
		if h.src==5:r.taught+=1
	s.live[id]=r
	s.family[id]={"id":id,"sex":sex,"mom":mother,"dad":father,"born":s.tick,"dead":0,"gen":gen,"kids":[],"why":"","taught":r.taught,"first_meal":-1,"food_logic":r.has_food_logic}
	field.add(field.living,r)
	s.max_gen=maxi(s.max_gen,gen)
	if newborn:
		s.count.born+=1
		for pid in [mother,father]:
			if pid==0:continue
			if s.live.has(pid):s.live[pid].child_count+=1
			if s.family.has(pid):s.family[pid].kids.append(id)
		log_r(r,("出生 · 母亲 "+S.num(mother)+"  父亲 "+S.num(father)) if father else ("出生 · 单亲 "+S.num(mother)),2)
		if gen>=2:mark("birth","首只幼兔出生",r,2)
		for h in genes:
			if h.src==5:
				s.count.taught+=1
				log_r(r,"继承 "+S.num(h.origin)+" 的 "+S.caption(h),2)
				mark("imprint","首次传下后天经验",r,2,h.duplicate())
	else:
		log_r(r,"初代 · %d 条随机本能"%genes.size(),0)
	return r

func log_r(r:Dictionary,message:String,style:int=0):
	r.journal.append([s.tick,message,style])
	if r.journal.size()>36:r.journal.pop_front()

func announce(message:String,id:int,style:int=0):
	s.events.push_front([s.tick,message,id,style])
	if s.events.size()>80:s.events.pop_back()

func mark(tag:String,message:String,r:Dictionary,style:int=0,extra:Dictionary={}):
	if s.milestones.has(tag):return
	s.milestones[tag]={"id":r.id,"msg":message,"t":s.tick,"gen":r.gen,"extra":extra}
	announce(message+" · "+S.num(r.id),r.id,style)

func find(id:int)->Dictionary:
	if s.live.has(id):return s.live[id]
	return s.dead.get(id,{})

func die(r:Dictionary):
	var reason="hurt" if r.hp<=0 else ("age" if r.max_mp<=0 else "hunger")
	var name={"hurt":"受伤","age":"衰老","hunger":"饥饿"}[reason]
	var id=r.id
	r.dead=s.tick
	r.why=name
	r.hp=maxf(0,r.hp)
	r.mp=maxf(0,r.mp)
	s.family[id].dead=s.tick
	s.family[id].why=name
	s.count[reason]+=1
	s.count.dead+=1
	log_r(r,name+"死亡 · 留下 %d 个后代"%r.child_count,3)
	if s.count.dead<=4 or s.tick%9==0 or s.marked.has(id):
		announce(S.num(id)+"  因"+name+"死亡",id,3)
	s.soil[Grove.cell(r.p)].level+=r.mp*.6
	s.live.erase(id)
	if s.control==id:s.control=0
	r.seen=[]
	r.trace=[]
	r.preg=[]
	s.dead[id]=r
	if s.dead.size()>MAX_ARCHIVE:
		var protect=s.marked.duplicate()
		for v in s.milestones.values():
				protect.append(v.id)
				if v.extra.has("origin"):protect.append(v.extra.origin)
		for old_id in s.dead:
			if not protect.has(old_id):
				s.dead.erase(old_id)
				break

func step(command:Dictionary={}):
	if s.live.is_empty() or not s.frozen.is_empty():return
	s.tick+=1
	var t:int=s.tick
	field.clear_old(s)
	if t%S.HZ==0:Grove.step(self)
	field.rebuild_animals(s)
	var cycle=s.live.values()
	# Simultaneous observations; rotate who resolves first for contested actions.
	for r in cycle:
		if r.id==s.control:
			Body.command(self,r,command)
		elif (t+r.id)%S.STEP==0:
			Brain.decide(self,r,field.sense(s,r))
	for i in cycle.size():
		var r=cycle[(i+t)%cycle.size()]
		if S.alive_body(r):Body.advance(self,r)
	for r in cycle:
		if r.hp<=0 or r.mp<=0:
			die(r)
	if s.live.is_empty():
		announce("最后一只灵兔离开了山谷",0,3)
	if s.live.size()>=S.MAX_RABBITS:
		s.frozen="已达模拟保护上限，世界暂停"
	if t%S.HZ==0 or s.live.is_empty():sample()

func sample():
	var q={"f":0,"young":0,"old":0,"red":0,"known":0,"learned":0,"mothers":0,"eaters":0,
	"speed":0.0,"hp":0.0,"energy":0.0,"power":0.0,"study":0.0,"gen":0.0,"age":0.0,"mp":0.0,"inherited":0}
	for r in s.live.values():
		if r.sex==0:q.f+=1
		if r.old:q.old+=1
		if r.growth<1:q.young+=1
		if r.red:q.red+=1
		if r.eaten:q.eaters+=1
		if r.has_eat:q.known+=1
		if r.taught:q.inherited+=1
		if not r.preg.is_empty():q.mothers+=1
		q.learned+=r.rules.size()-r.genes.size()
		q.gen+=r.gen
		q.speed+=r.g.speed
		q.power+=r.g.power
		q.study+=r.g.study
		q.energy+=r.g.spirit
		q.age+=S.age(r,s.tick)
		q.hp+=r.hp
		q.mp+=r.mp
	for k in ["gen","speed","power","study","energy","age","hp","mp"]:
		q[k]/=maxi(1,s.live.size())
	s.roll=q
	s.samples.append([s.tick,s.live.size(),s.food.size(),s.woods,s.count.born,s.count.dead,s.max_gen,q.eaters,q.mp])
	if s.samples.size()>1200:s.samples.pop_front()

func summary()->String:
	return "%d  %d日  活%d  果%d  树%d  生%d  死%d  最远%d代  觅食%d  繁殖%d  传承%d"%[s.cfg.seed,s.tick/S.DAY,s.live.size(),s.food.size(),s.woods,s.count.born,s.count.dead,s.max_gen,s.count.eaten,s.count.mates,s.count.taught]

func save(path:String)->Error:
	var f=FileAccess.open_compressed(path+".part",FileAccess.WRITE,FileAccess.COMPRESSION_ZSTD)
	if not f:return FileAccess.get_open_error()
	f.store_var([VERSION,rng.state,s],false)
	f.close()
	var abs_path=ProjectSettings.globalize_path(path)
	return DirAccess.rename_absolute(abs_path+".part",abs_path)
func restore(path:String)->Error:
	var f=FileAccess.open_compressed(path,FileAccess.READ,FileAccess.COMPRESSION_ZSTD)
	if not f:return FileAccess.get_open_error()
	var data=f.get_var(false)
	if not data is Array or data.size()!=3 or data[0]!=VERSION or not data[2] is Dictionary or not data[2].has("cfg"):return ERR_FILE_CORRUPT
	s=data[2]
	rng.seed=s.cfg.seed
	rng.state=data[1]
	field.reset(s)
	return OK
