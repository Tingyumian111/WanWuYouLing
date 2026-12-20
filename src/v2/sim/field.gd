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


# Vision reports egocentric observations. Only the motor can dereference an ID.
# X/Y silhouettes + a limited vertical band. A low rock can hide a ground fruit.
const FAN=[-1.9,-1.25,-.72,-.34,0.0,.34,.72,1.25,1.9]
const EMPTY_SOUND=Vector2(-99,-99)
static func line_of_sight(v:Vector2,from:Vector2,eye:float,top:float,obstacles:Array,ignore:int)->bool:
	var length2=v.length_squared()
	if length2<.00001:return true
	for wall in obstacles:
		if wall.id==ignore:continue
		var rel:Vector2=wall.p-from
		var u=rel.dot(v)/length2
		if u<=0 or u>=1:continue
		var side=rel.length_squared()-u*u*length2
		if side>=wall.rad*wall.rad:continue
		var h=sqrt(maxf(0.0,(wall.rad*wall.rad-side)/length2))
		var hit=clampf(u+(h if top<eye else -h),0,1)
		if wall.high>=lerpf(eye,top,hit):return false
	return true

static func terrain(p:Vector2,face:Vector2,cap:float,obstacles:Array)->PackedFloat32Array:
	var out=PackedFloat32Array()
	for a in FAN:
		var ray=face.rotated(a)
		var d=9.0
		var high=0.0
		var border=Vector2(S.SIDE if ray.x>0 else 0.0,S.SIDE if ray.y>0 else 0.0)
		if absf(ray.x)>.001:d=minf(d,(border.x-p.x)/ray.x)
		if absf(ray.y)>.001:d=minf(d,(border.y-p.y)/ray.y)
		if d<9.0:high=1.0
		for ob in obstacles:
			var rel:Vector2=ob.p-p
			var t=rel.dot(ray)
			if t<=0 or t-ob.rad>=d:continue
			var rr=ob.rad*ob.rad-rel.length_squared()+t*t
			if rr<0:continue
			var hit=maxf(0.0,t-sqrt(rr))
			if hit<d:
				d=hit
				high=minf(ob.high/cap,1.0)
		out.append(1.0-d/9.0)
		out.append(high)
	return out

func sense(s,r:Dictionary)->Dictionary:
	var p:Vector2=r.p
	var face:Vector2=r.face
	var radius:float=r.g.eye
	var eye:float=r.z+.6*r.size
	var cap:float=r.z+1.1
	var slots=[null,null,null,null,null,null,null,null]
	var walls=[]
	var near=[]
	var seen=[]
	var invite=null
	for o in nearby(solid,p):
		var dd:float=p.distance_squared_to(o.p)
		if dd<=(radius+o.rad)*(radius+o.rad):walls.append(o)
		if dd<=(9+o.rad)*(9+o.rad):near.append(o)
	for group in [walls,nearby(fruits,p),nearby(living,p)]:
		for o in group:
			if o.id==r.id:continue
			var v:Vector2=o.p-p
			var d=v.length()
			if d>radius or (face.dot(v)<-.55*d and d>1.6):continue
			var kind:int=(S.SAME if r.sex==o.sex else S.OTHER) if o.id>0 else o.kind
			var body:bool=o.id>0
			var rad:float=o.get("rad",.34)
			var top:float=(o.size+o.z if body else (o.high if kind!=S.FRUIT else (.42 if o.big else .28)))
			if body and o.z>cap:continue
			if not line_of_sight(v,p,eye,minf(cap,top),walls,o.id):continue
			seen.append(o.id)
			var i:int=[-1,0,5,6,4,2][kind]
			var q={"id":o.id,"k":kind,"p":o.p,"d":d,"close":d<=S.reach(r)+rad,
				"scale":(o.size if body else (float(o.big) if kind==S.FRUIT else rad/2.65)),
				"h":minf(1,top/cap),"red":body and o.red,"old":body and o.old}
			if o.id==r.request and r.until>=s.tick and d<=6:invite=q
			if slots[i]==null or slots[i].d>d:
				if i==0 or i==2:slots[i+1]=slots[i]
				slots[i]=q
			elif (i==0 or i==2) and (slots[i+1]==null or slots[i+1].d>d):
				slots[i+1]=q
	var closest=INF
	for e in nearby(sounds,p):
		if e.id==r.id:continue
		var dd=p.distance_squared_to(e.p)
		if dd<closest and dd<minf(e.radius,r.g.ear)**2:
			var approx:Vector2=(e.p-p).snapped(Vector2(2,2))
			slots[7]={"id":0,"k":S.SOUND,"p":p+approx,"d":approx.length(),"close":false,
				"scale":0.0,"h":0.0,"red":false,"old":false}
			closest=dd
	r.seen=seen
	r.heard=slots[7].p if slots[7]!=null else EMPTY_SOUND
	return {"slots":slots,"rays":terrain(p,face,cap,near),"invite":invite}
