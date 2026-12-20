extends RefCounted
## The controller sees only the sensor slots and its own state. No target's inner
## state, world coordinates of unseen food, path finder or privileged actions.
const S=preload("res://sim/spec.gd")
const G=preload("res://sim/genome.gd")

static func matches(r:Dictionary,q:Dictionary,c:int)->bool:
	match c:
		S.ANY:return true
		S.NEAR:return q.d<4
		S.FAR:return q.d>=4
		S.LOW:return r.mp<r.max_mp*.48
		S.FULL:return r.mp>r.max_mp*.76
		S.HURT:return r.red
		S.HEAVY:return q.large
		S.RED:return q.red
		S.OLD:return q.old
		S.BLOCKED:return r.blocked
		S.NEWBORN:return q.young
	return false

static func valid(a:int,q:Dictionary,can_pair:bool,r:Dictionary)->bool:
	match a:
		S.BITE:return q.close and q.k!=S.SOUND
		S.ASK:return can_pair and q.k==S.OTHER and q.d<5.0
		S.YES,S.NO:return q.k==S.INVITE
		S.GIFT:return (q.k==S.OTHER or q.k==S.SAME) and q.d<2.8 and r.mp>10
		S.GO,S.DASH:return not q.close
		S.JUMP:return r.z==0 and r.mp>S.jump_cost(r)
	return true

static func trial(r:Dictionary,q:Dictionary,can_pair:bool,rng)->int:
	# Reach, impact, voice and locomotion are reusable motor affordances.
	# Reachable stones, trees, other animals and fruit all support the SAME bite.
	if q.k==S.INVITE:
		return S.YES if rng.randf()<r.g.court else S.NO
	if can_pair and q.k==S.OTHER and q.d<5.0 and rng.randf()<r.g.court:
		return S.ASK
	if q.close and q.k!=S.SOUND:
		if (q.k==S.SAME or q.k==S.OTHER) and rng.randf()<.13 and r.mp>10:
			return S.GIFT
		if rng.randf()<.60:return S.BITE
	if (q.close or r.blocked) and rng.randf()<.14:return S.JUMP
	var t=rng.randf()
	if t<.42:return S.GO
	if t<.56:return S.DASH
	if t<.67:return S.AWAY
	if t<.80:return S.LEFT
	if t<.93:return S.RIGHT
	if t<.96:return S.JUMP
	return S.REST

static func decide(w,r:Dictionary,slots:Array):
	var rng=w.rng
	var tick=w.s.tick
	var can_pair=S.ready(r,tick) and (w.s.cfg.sexual or r.mp>=84)
	# Choose among physically available rules. Trying a new action is possible
	# even when this stimulus or action is absent in all inherited genes.
	var best=-1.0
	var h={}
	var q:Dictionary=slots[S.EMPTY]
	var a:int=S.REST
	var explore=rng.randf()<r.g.curious
	if not explore:
		for row in r.rules:
			var obj=slots[row.k]
			if obj==null or row.w<.04:continue
			if not matches(r,obj,row.c) or not valid(row.a,obj,can_pair,r):continue
			var gain:float=row.w+rng.randf_range(-.22,.22)
			if obj.close:gain+=.42
			if row.k==0:gain-=.10
			if row.a in [S.GO,S.DASH] and obj.d<6.0:gain+=.13
			if r.fail>2 and row.locus==r.active:gain-=.65
			if gain>best:
				best=gain
				q=obj
				h=row
				a=row.a
	# An invitation is perceptible and can be declined. No automatic mating.
	if slots[S.INVITE]!=null:
		q=slots[S.INVITE]
		if h.is_empty() or h.k!=S.INVITE:
			h={}
			a=trial(r,q,can_pair,rng)
	elif h.is_empty() or best<.11 or rng.randf()<.10 and r.fail>1:
		h={}
		var attention=-1.0
		for obj in slots:
			if obj==null:continue
			var focus:float=rng.randf()
			if obj.k==S.EMPTY:focus*=.55
			else:
				focus+=.52/(1.0+.24*obj.d)
				if obj.close:focus+=.65
				if obj.k==S.OTHER and obj.d<5.0 and can_pair:focus+=r.g.court
				if obj.id==r.target and r.fail>=3:focus-=.6
			if focus>attention:
				q=obj
				attention=focus
		a=trial(r,q,can_pair,rng)
		# Discourage repeated failed experiments. Every action is still reachable.
		for h2 in r.rules:
			if h2.k==q.k and h2.a==a and h2.w<-.04 and matches(r,q,h2.c) and rng.randf()<.87:
				a=[S.LEFT,S.RIGHT,S.AWAY,S.GO,S.REST][rng.randi()%5]
				break
	if not w.s.cfg.sexual and can_pair and r.mp>=84 and rng.randf()<.067*r.g.court:
		a=S.ASK
		h={}
		q=slots[S.EMPTY]
	var cond=0
	if not h.is_empty():
		cond=h.c
		h.used+=1
		h.last=tick
		r.active=h.locus
		r.reason=GLOSS(h)
	else:
		r.active=0
		r.reason="探索 · "+S.CUES[q.k]
		if rng.randf()<.35:
			var test=G.random_condition(rng,q.k)
			if matches(r,q,test):cond=test
	# A command is a direction, a gait and a discrete action. The motor system
	# handles turning speed, impulse, contacts, stamina, cooldown and animation.
	var face:Vector2=(q.p-r.p).normalized() if q.id!=0 else r.face
	if face.length_squared()<.1:face=r.face
	var gait=0
	match a:
		S.GO:gait=1
		S.DASH:gait=2
		S.LEFT,S.RIGHT:
			gait=1
			face=face.rotated((-1 if a==S.LEFT else 1)*1.36)
		S.AWAY:
			gait=1
			face=-face
		S.JUMP:gait=1
	if not r.preg.is_empty() and gait==2:gait=1
	if r.target!=q.id:r.fail=0
	r.aim=face
	r.act=a
	r.gait=gait
	r.pending=a
	r.target=q.id
	r.cue=q.k
	r.goal=q.p
	r.thought=tick
	if w.s.cfg.learning:
		r.trace.append({"t":tick,"k":q.k,"id":q.id,"a":a,"c":cond,"l":r.active})
		while not r.trace.is_empty() and tick-r.trace[0].t>10*S.HZ:r.trace.pop_front()

static func GLOSS(h:Dictionary)->String:
	return S.SOURCE[h.src]+" · "+S.caption(h)

static func feedback(w,r:Dictionary,value:float,target:int,major:=false):
	if not w.s.cfg.learning or w.s.control==r.id or r.trace.is_empty():return
	var tick:int=w.s.tick
	var credited={}
	for j in range(r.trace.size()-1,-1,-1):
		var e=r.trace[j]
		var age:float=(tick-e.t)*S.DT
		if age>10:break
		if j<r.trace.size()-1 and (not major or target==0 or target!=e.id):continue
		if j==r.trace.size()-1 and target!=0 and target!=e.id and not major:continue
		if target!=0 and target!=e.id:continue
		var sig=e.k*10000+e.a*100+e.c
		if credited.has(sig):continue
		credited[sig]=true
		var reward:float=value*exp(-age*.46)
		var rule={}
		for h in r.rules:
			if h.locus==e.l or (h.k==e.k and h.c==e.c and h.a==e.a):
				rule=h
				break
		if rule.is_empty() and absf(reward)>.09:
			if r.rules.size()>=r.genes.size()+S.LESSONS:
				var weak=-1
				var least=INF
				for i in range(r.genes.size(),r.rules.size()):
					var rec=r.rules[i]
					var conf:float=rec.w-(tick-rec.last)/1200.0
					if conf<least:
						least=conf
						weak=i
				if weak>=0:r.rules.remove_at(weak)
			rule=G.fresh(w,e.k,e.c,e.a,0.14,4,r.id)
			rule.used=1
			r.rules.append(rule)
			r.learned+=1
			w.s.count.learn+=1
			if reward>.12:
				w.log_r(r,"学到  "+S.caption(rule),1)
		if not rule.is_empty():
			if reward>.10:rule.wins+=1
			rule.w=clampf(rule.w+r.g.study*reward*.80,-1.3,2.25)
			rule.last=tick
			# On mixed outcomes, test a more specific variant, without naming
			# a preferred tactic. Keep the original so it can still be used.
			if value<-.1 and rule.wins>=2 and e.c==S.ANY and r.rules.size()<r.genes.size()+S.LESSONS and w.rng.randf()<.24:
				var c=G.random_condition(w.rng,e.k)
				if c!=S.ANY:
					var alt=G.fresh(w,e.k,c,e.a,.23,4,r.id)
					alt.parent_locus=rule.locus
					r.rules.append(alt)
					r.learned+=1
					w.s.count.learn+=1
