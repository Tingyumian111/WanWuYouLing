extends RefCounted
const S=preload("res://sim/spec.gd")
## Spatial buckets hold no persistent state. Rebuilt after loading. IDs are
## negative for immobile objects, positive for rabbits. All positions in metres.
var solid:Dictionary={}
var living:Dictionary={}
var fruits:Dictionary={}
var sounds:Dictionary={}

func reset(s):
	solid.clear()
	living.clear()
	fruits.clear()
	sounds.clear()
	for q in s.fixed.values():add(solid,q)
	for q in s.food.values():add(fruits,q)
	for q in s.live.values():add(living,q)
	for q in s.noises:add(sounds,q)

func add(grid:Dictionary,q):
	var key=S.key(q.p)
	if not grid.has(key):grid[key]=[]
	grid[key].append(q)

func rebuild_animals(s):
	for arr in living.values():arr.clear()
	for r in s.live.values():add(living,r)

func nearby(grid:Dictionary,p:Vector2)->Array:
	var k=S.key(p)
	var found=[]
	for off in S.OFFSETS:
		var arr=grid.get(k+off)
		if arr!=null:found.append_array(arr)
	return found

func emit(s,p:Vector2,id:int,kind:String,radius:float):
	var e={"p":p,"id":id,"kind":kind,"t":s.tick,"radius":radius}
	s.noises.append(e)
	add(sounds,e)

func clear_old(s):
	while not s.noises.is_empty() and s.tick-s.noises[0].t>6:
		var e=s.noises.pop_front()
		sounds[S.key(e.p)].erase(e)

func vacant(p:Vector2,buffer:float)->bool:
	var k=S.key(p)
	for off in S.OFFSETS:
		if not solid.has(k+off):continue
		for o in solid[k+off]:
			if p.distance_squared_to(o.p)<(o.rad+buffer)*(o.rad+buffer):return false
	return true

func slide(r,delta:Vector2)->Vector2:
	var p:Vector2=S.safe(r.p+delta,r.rad)
	var k=S.key(p)
	for off in S.OFFSETS:
		var items=solid.get(k+off)
		if items==null:continue
		for o in items:
			var min_dist:float=r.rad+o.rad
			if p.distance_squared_to(o.p)>=min_dist*min_dist:continue
			if r.z>o.high:continue
			var dir:Vector2=p-o.p
			if dir.length_squared()<.00001:dir=-r.face
			p=o.p+dir.normalized()*min_dist
	# Slight separation. It is deliberately soft so a group can't lock a passage.
	var arr=living.get(k)
	if arr!=null:
		for other in arr:
			if r.id==other.id:continue
			var space:float=r.rad+other.rad
			if p.distance_squared_to(other.p)>=space*space:continue
			var push:Vector2=other.p.direction_to(p)
			if push==Vector2.ZERO:push=-r.face
			p+=push*(space-p.distance_to(other.p))*.38
	return S.safe(p,r.rad)

static func visible(ray:Vector2,from:Vector2,blockers:Array,idd:int=0)->bool:
	var d2=ray.length_squared()
	if d2<.0001:return true
	for wall in blockers:
		if wall.id==idd:continue
		var rel:Vector2=wall.p-from
		var along=rel.dot(ray)
		if along<=0 or along>=d2:continue
		if rel.length_squared()-along*along/d2 < wall.rad*wall.rad:return false
	return true

func clear_line(p:Vector2,q:Vector2,idd:int=0)->bool:
	return visible(q-p,p,nearby(solid,p),idd)

static func slot(k:int,id:int,p:Vector2,dist:float,reach:bool,large=false,red=false,old=false,young=false)->Dictionary:
	return {"k":k,"id":id,"p":p,"d":dist,"close":reach,"large":large,"red":red,"old":old,"young":young}

func sense(s,r:Dictionary)->Array:
	var p:Vector2=r.p
	var face:Vector2=r.face
	var key=S.key(p)
	var dist:float=r.g.eye
	var d2=dist*dist
	var reach:float=S.reach(r)
	var out=[slot(0,0,p+face*4,4.0,false),null,null,null,null,null,null,null]
	var blockers=[]
	var seen=[]
	for off in S.OFFSETS:
		var bunch=solid.get(key+off)
		if bunch!=null:
			for ob in bunch:
				if p.distance_squared_to(ob.p)<(dist+3)*(dist+3) and ob.high>r.z+.60*r.size:
					blockers.append(ob)
	for off in S.OFFSETS:
		var bunch=solid.get(key+off)
		if bunch==null:continue
		for ob in bunch:
			var delta:Vector2=ob.p-p
			var dd=delta.length_squared()
			if dd>d2:continue
			var d=sqrt(dd)
			if d>2 and face.dot(delta)<-.55*d:continue
			if not visible(delta,p,blockers,ob.id):continue
			var k:int=ob.kind
			seen.append(ob.id)
			if out[k]==null or out[k].d>d:
				out[k]=slot(k,ob.id,ob.p,d,d<=reach+ob.rad,ob.high>1.1)
	for off in S.OFFSETS:
		var bunch=fruits.get(key+off)
		if bunch!=null:
			for obj in bunch:
				var delta:Vector2=obj.p-p
				var dd=delta.length_squared()
				if dd>d2:continue
				var d=sqrt(dd)
				if d>1.6 and face.dot(delta)<-.55*d:continue
				if not visible(delta,p,blockers):continue
				seen.append(obj.id)
				if out[S.FRUIT]==null or out[S.FRUIT].d>d:
					out[S.FRUIT]=slot(S.FRUIT,obj.id,obj.p,d,d<=reach+.34,obj.big)
		bunch=living.get(key+off)
		if bunch==null:continue
		for other in bunch:
			if other.id==r.id:continue
			var delta:Vector2=other.p-p
			var dd=delta.length_squared()
			if dd>d2:continue
			var d=sqrt(dd)
			if d>2 and face.dot(delta)<-.55*d:continue
			if not visible(delta,p,blockers):continue
			seen.append(other.id)
			var k=S.SAME if other.sex==r.sex else S.OTHER
			if out[k]==null or out[k].d>d:
				out[k]=slot(k,other.id,other.p,d,d<=reach+other.rad,other.size>.95,other.red,other.old,other.growth<1)
	var near=INF
	for off in S.OFFSETS:
		var bunch=sounds.get(key+off)
		if bunch==null:continue
		for e in bunch:
			if e.id==r.id:continue
			var dd=p.distance_squared_to(e.p)
			if dd<near and dd<e.radius*e.radius and dd<r.g.ear*r.g.ear:
				var approx:Vector2=e.p.snapped(Vector2(2.0,2.0))
				out[S.SOUND]=slot(S.SOUND,-2000000000-e.t,approx,sqrt(dd),false)
				near=dd
	if r.request!=0 and r.until>=s.tick and s.live.has(r.request):
		var mate=s.live[r.request]
		var d=p.distance_to(mate.p)
		if d<6 and visible(mate.p-p,p,blockers):
			out[S.INVITE]=slot(S.INVITE,mate.id,mate.p,d,true)
			if not seen.has(mate.id):seen.append(mate.id)
	r.seen=seen
	r.heard=out[S.SOUND].p if out[S.SOUND]!=null else Vector2(-99,-99)
	return out
