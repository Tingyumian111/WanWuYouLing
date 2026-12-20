extends RefCounted
## A census is read-only. Rebuilding founders uses its own RNG and never touches
## the live world, even after the oldest detailed archives have been retired.
const S=preload("res://sim/spec.gd")
const World=preload("res://sim/world.gd")

static func carriers(animals:Dictionary,mode:int)->Dictionary:
	var grouped={}
	for r in animals.values():
		var seen={}
		for h in (r.genes if mode==0 else r.rules):
			if mode==1 and (h.src!=4 or h.wins==0):continue
			var key=h.k*10000+h.a*100+h.c
			if seen.has(key):continue
			seen[key]=true
			if not grouped.has(key):
				grouped[key]={"caption":S.caption(h),"num":0,"id":r.id,"key":key}
			grouped[key].num+=1
	return grouped

static func rank_groups(data:Dictionary)->Array:
	var result=data.values()
	result.sort_custom(func(a,b):return (a.num>b.num if a.num!=b.num else a.key<b.key))
	return result

static func gather(w)->Dictionary:
	var s=w.s
	var original=World.new()
	original.start(s.cfg,s.get("stock",{}))
	var baseline=carriers(original.s.live,0)
	var working=carriers(s.live,0)
	for k in baseline:
		if not working.has(k):working[k]={"caption":baseline[k].caption,"num":0,"key":k,"id":0}
	for k in working:
		working[k].before=baseline[k].num if baseline.has(k) else 0
	var learning=carriers(s.live,1)
	var lines={}
	var origins={}
	var sum_life=0.0
	var complete=0
	# family is inserted in birth order, so a parent's root is always known.
	for member in s.family.values():
		var root=origins.get(member.mom,member.id)
		origins[member.id]=root
		if member.dead:
			if member.mom!=0:
				sum_life+=(member.dead-member.born)/float(S.DAY)
				complete+=1
			continue
		if not lines.has(root):
			lines[root]={"caption":S.num(root),"key":root,"id":member.id,"num":0,"gen":0,"young":0,"adult":0}
		var d=lines[root]
		var r=s.live[member.id]
		d.num+=1
		if r.growth<1:d.young+=1
		else:d.adult+=1
		if member.gen>d.gen:
			d.gen=member.gen
			d.id=member.id
	return {"genes":rank_groups(working),"lessons":rank_groups(learning),"lines":rank_groups(lines),
		"lived":sum_life/maxi(1,complete),"complete":complete}
