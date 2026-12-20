extends RefCounted
## This is the shared motor / physiology layer, used by the controller and by
## human input alike. It has no policy for what counts as a good decision.
const S=preload("res://sim/spec.gd")
const G=preload("res://sim/genome.gd")
const Grove=preload("res://sim/grove.gd")
const Brain=preload("res://sim/brain.gd")

static func command(w,r,cmd:Dictionary):
	w.field.sense(w.s,r)
	var move:Vector2=cmd.get("move",Vector2.ZERO)
	var look:Vector2=cmd.get("look",move)
	if move.length_squared()>.01:r.aim=move.normalized()
	elif look.length_squared()>.01:r.aim=look.normalized()
	r.gait=(2 if cmd.get("run",false) else 1) if move.length_squared()>.01 else 0
	if r.gait==2 and r.preg:r.gait=1
	r.pending=cmd.get("act",0)
	r.target=cmd.get("target",0)
	r.act=r.pending if r.pending else ([S.REST,S.GO,S.DASH][r.gait])
	r.active=0
	r.cue=0
	r.thought=w.s.tick
	r.reason="人工操作 · "+S.ACTIONS[r.act]
	r.human=true
	r.goal=r.p+r.aim*4
	if r.pending==S.ASK and r.request and r.until>=w.s.tick:r.pending=S.YES
	if r.pending==S.ASK and not w.s.cfg.sexual:r.target=r.id
	if r.pending in [S.ASK,S.GIFT] and not r.target:
		var best=INF
		for id in r.seen:
			if not w.s.live.has(id):continue
			var other=w.s.live[id]
			if other.sex==r.sex and r.pending==S.ASK:continue
			var d=r.p.distance_squared_to(other.p)
			if d<best:
				best=d
				r.target=id

static func refresh(r:Dictionary,t:int,aging:bool):
	var ratio:float=S.age(r,t)/r.g.life if aging else 0
	r.old=ratio>=.70
	r.max_mp=r.g.spirit*r.growth*clampf((1.0-ratio)/.30,0,1)
	r.max_hp=r.g.vital*r.growth
	r.mp=minf(r.max_mp,r.mp)
	r.hp=minf(r.max_hp,r.hp)
	r.red=r.hp<=r.max_hp*.30
	r.size=r.g.bulk*r.growth
	r.rad=.57*r.size
	r.speed=r.g.speed*r.growth
	r.power=r.g.power*r.growth

static func advance(w,r:Dictionary):
	var t:int=w.s.tick
	var h=S.DT
	if (t+r.id)%S.HZ==0:refresh(r,t,w.s.cfg.aging)
	r.mp-=r.cost*h
	if r.mp<=0:return
	if r.request!=0 and r.until<t:r.request=0
	if not r.preg.is_empty() and r.due<=t:deliver(w,r)
	var turn=clampf(r.face.angle_to(r.aim),-6.9*h,6.9*h)
	r.face=r.face.rotated(turn).normalized()
	var aligned=r.face.dot(r.aim)>.53
	var act:int=r.pending
	if act==S.JUMP:
		if r.air==0 and t-r.landed>=2 and r.mp>S.jump_cost(r):
			r.air=6
			r.jump_h=S.jump_cap(r)
			r.mp-=S.jump_cost(r)
			w.s.count.jump+=1
			w.field.emit(w.s,r.p,r.id,"腾跃",11)
		r.pending=S.REST
	if r.air:
		var u=(7.0-r.air)/6.0
		r.z=4.0*u*(1.0-u)*r.jump_h
		r.air-=1
		if r.air==0:
			r.z=0.0
			r.landed=t
	if aligned and r.air==0:
		match act:
			S.BITE:
				if t-r.jaw>=6:bite(w,r)
			S.ASK:
				invite(w,r)
			S.YES:
				accept(w,r)
			S.NO:
				if r.request:
					w.s.count.rejects+=1
					w.log_r(r,"拒绝 "+S.num(r.request)+" 的邀约")
				r.request=0
			S.GIFT:
				gift(w,r)
		r.pending=S.REST
	var pace:float=0
	if r.gait>0 and aligned:
		pace=r.speed
		if r.gait==2:
			pace*=1.5
			r.mp-=.20*h
			if (t+r.id)%5==0:w.field.emit(w.s,r.p,r.id,"奔跑",14)
	if r.air>0:pace=maxf(pace,r.speed)
	r.prev=r.p
	if pace>0 or t==r.landed:
		var p=w.field.slide(r,r.face*pace*h)
		var distance=r.p.distance_to(p)
		r.blocked=pace>0 and distance<pace*h*.36
		if r.blocked:
			r.fail+=1
			if r.fail==1:w.log_r(r,"前方受阻")
			Brain.feedback(w,r,-.065,r.target)
		elif pace>0:r.fail=0
		r.p=p
		r.pace=distance*S.HZ
		r.step+=distance*1.8
	else:r.pace=0

static func in_reach(w,r:Dictionary,p:Vector2,radius:float,id:int)->bool:
	var v:Vector2=p-r.p
	if v.length()>S.reach(r)+radius:return false
	if v.length()>.48 and r.face.dot(v.normalized())<.44:return false
	return w.field.clear_line(r.p,p,id)

static func bite(w,r:Dictionary):
	var s=w.s
	var t:int=s.tick
	r.jaw=t
	r.mp-=.20
	s.count.bite+=1
	w.field.emit(s,r.p,r.id,"撕咬",7.0)
	var obj={}
	var best=INF
	for group in [w.field.fruits,w.field.living,w.field.solid]:
		for item in w.field.nearby(group,r.p):
			if item.id==r.id:continue
			var rad:float=item.get("rad",.34)
			var d:float=item.p.distance_to(r.p)
			if d>rad+S.reach(r):continue
			if item.id==r.target:d-=8.0
			if d>=best:continue
			if not in_reach(w,r,item.p,rad,item.id):continue
			if item.id>0 and (not S.alive_body(item) or item.z>1.0):continue
			best=d
			obj=item
	if obj.is_empty():
		Brain.feedback(w,r,-.12,r.target)
		r.fail+=1
		return
	if obj.id>0:
		var dmg=maxi(1, roundi(r.power*.155))
		obj.hp-=dmg
		obj.red=obj.hp<obj.max_hp*.30
		obj.last_hit=t
		w.log_r(obj,"被 "+S.num(r.id)+" 咬伤  −%d 血"%dmg,3)
		w.log_r(r,"咬中 "+S.num(obj.id),3)
		Brain.feedback(w,obj,-.64,r.id,true)
		Brain.feedback(w,r,-.29,obj.id)
		w.field.emit(s,r.p,r.id,"受击",18.0)
		r.fail+=1
		return
	if obj.kind!=S.FRUIT:
		r.fail+=1
		Brain.feedback(w,r,-.24,obj.id)
		if r.fail==1:w.log_r(r,"咬到"+S.CUES[obj.kind]+" · 没有补充")
		return
	Grove.remove(w,obj)
	if w.rng.randf() < (.20 if obj.big else .095):
		s.seeds.append({"p":obj.p,"t":t+S.DAY*2})
	var serving:float=90 if obj.big else 45
	var received:float=minf(r.max_mp-r.mp,serving)
	var grown:bool=r.growth<1.0
	if grown:
		r.growth=minf(1.0,r.growth+minf(serving,60.0)/218.0)
		refresh(r,t,s.cfg.aging)
		if r.growth>=1:w.log_r(r,"成长为成年灵兔",2)
	# Growth increases capacity only. A fruit charge can refill it once.
	r.mp+=maxf(0,received)
	r.hp=minf(r.max_hp,r.hp+serving*.32)
	r.red=r.hp<r.max_hp*.30
	r.last_food=t
	r.flash=t
	r.fx="+%d"%roundi(received)
	r.eaten+=1
	r.fail=0
	s.count.eaten+=1
	if not r.has_eat:s.count.explore_eat+=1
	w.log_r(r,("吃下大果" if obj.big else "吃下小果")+"  +%d 精神"%roundi(received),1)
	Brain.feedback(w,r,minf(1.0,received/26.0)+(.25 if grown else 0.0),obj.id,true)
	if r.eaten==1:
		r.first_meal=t
		s.family[r.id].first_meal=t
		w.mark("eat","首次尝到灵果",r,1)
		if not r.has_eat:w.mark("new","首次无先天咬果规则仍进食",r,1)
		if s.count.eaten<6:w.announce(S.num(r.id)+"  初次进食 · +%d 精神"%roundi(received),r.id,1)

	# Evidence of a transmitted rule being executed. Record only when the
	# selected rule, perceived object and consumed fruit agree, with a net gain.
	if received>.3 and r.active>0 and r.target==obj.id and s.control!=r.id:
		for gene in r.genes:
			if gene.locus!=r.active or gene.k!=S.FRUIT or gene.a!=S.BITE:continue
			var source=s.family.get(gene.origin,{})
			if gene.src==5:
				r.applied+=1
				s.count.applied+=1
				if r.applied==1:w.log_r(r,"使用传承规则  "+str(gene.locus)+"  进食",2)
				if source and not source.food_logic and source.first_meal>=0:
					w.mark("proof","子代用亲代新学规则进食",r,2,gene.duplicate())
			elif gene.src in [1,2] and gene.origin not in [r.mom,r.dad,r.id] and source and not source.food_logic:
				w.mark("legacy","跨代保留的觅食规则生效",r,2,gene.duplicate())

static func gift(w,r:Dictionary):
	if not w.s.live.has(r.target) or r.mp<10:return
	var to=w.s.live[r.target]
	if r.id==to.id or not S.alive_body(to) or r.p.distance_to(to.p)>2.9:return
	if r.face.dot(r.p.direction_to(to.p))<.2 or not w.field.clear_line(r.p,to.p):return
	var amount=minf(8.0,to.max_mp-to.mp)
	if amount<=0:return
	r.mp-=amount
	to.mp+=amount
	to.flash=w.s.tick
	to.fx="传灵"
	w.s.count.gifts+=1
	w.log_r(r,"传给 "+S.num(to.id)+"  %.0f 精神"%amount,2)
	w.log_r(to,"收到 "+S.num(r.id)+"  %.0f 精神"%amount,2)
	Brain.feedback(w,r,-amount/35.0,to.id)
	w.mark("gift","首次向同类传灵",r,2)

static func invite(w,r:Dictionary):
	var s=w.s
	if not S.ready(r,s.tick):return
	if not s.cfg.sexual:
		if r.mp>=84:conceive(w,r,r)
		return
	if not s.live.has(r.target) or s.tick-r.invite_at<5:return
	var to=s.live[r.target]
	if to.sex==r.sex or not S.alive_body(to) or r.p.distance_to(to.p)>5.4:return
	if not w.field.clear_line(r.p,to.p):return
	if to.request and to.until>=s.tick:return
	to.request=r.id
	to.until=s.tick+S.HZ*3
	r.invite_at=s.tick
	r.calling=to.id
	s.count.offers+=1
	w.field.emit(s,r.p,r.id,"求偶",13.0)
	w.log_r(r,"向 "+S.num(to.id)+" 发出邀约",2)
	w.log_r(to,"收到 "+S.num(r.id)+" 的邀约",2)

static func accept(w,r:Dictionary):
	var s=w.s
	if not r.request or r.until<s.tick or not s.live.has(r.request):return
	var partner=s.live[r.request]
	r.request=0
	if not S.ready(r,s.tick) or not S.ready(partner,s.tick):return
	if not S.alive_body(partner) or partner.sex==r.sex:return
	if r.p.distance_to(partner.p)>6.0 or not w.field.clear_line(r.p,partner.p):return
	if r.id!=partner.calling or s.tick-partner.invite_at>S.HZ*3:return
	conceive(w,partner if r.sex else r,r if r.sex else partner)

static func conceive(w,m:Dictionary,f:Dictionary):
	var s=w.s
	var t:int=s.tick
	if m.id==f.id:
		if m.mp<84:return
		m.mp-=80
	else:
		m.mp-=50
		f.mp-=30
		f.cool=t+S.DAY*2
		f.last_breed=t
		f.request=0
		f.calling=0
		w.log_r(f,"配对成功 · 消耗30点精神力",2)
		Brain.feedback(w,f,-.58,m.id,true)
	m.cool=t+S.DAY*3
	m.due=t+int(S.DAY*.55)
	m.last_breed=t
	m.request=0
	m.calling=0
	s.count.mates+=1
	var n=2 if w.rng.randf()<m.g.twins else 1
	for i in n:
		s.uid+=1
		var cub=G.child(w,m,f,s.uid)
		cub.merge({"id":s.uid,"mother":m.id,"father":f.id if f.id!=m.id else 0,
			"gen":maxi(m.gen,f.gen)+1,"sex":w.rng.randi()%2,"charge":60.0/n})
		m.preg.append(cub)
	Brain.feedback(w,m,-.85,f.id,true)
	w.log_r(m,"开始孕育 · "+("双仔" if n==2 else "独仔"),2)
	w.mark("mate","首次成功孕育",m,2)
	w.announce(S.num(m.id)+"  开始孕育"+("双仔" if n==2 else "独仔"),m.id,2)

static func deliver(w,r:Dictionary):
	var n=r.preg.size()
	for b in r.preg:
		var p=Grove.around(w,r.p,1.1,2.4)
		var born=w.spawn(b.id,b.g,b.genes,p,b.sex,b.mother,b.father,b.gen,b.charge)
		born.flash=w.s.tick
		born.fx="新生"
		w.log_r(r,"诞下 "+S.num(b.id)+" · 第%d代"%b.gen,2)
	r.preg=[]
	r.due=0
	w.s.count.litters+=1
	w.announce(S.num(r.id)+"  诞下 %d 只幼兔"%n,r.id,2)
