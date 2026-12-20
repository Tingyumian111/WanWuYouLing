extends SceneTree
## Unseen seeds. A fresh solo rabbit, no guide, no rewards and no additional spawns.
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
const Grove=preload("res://sim/grove.gd")
func _initialize():
	var val="--validation" in OS.get_cmdline_user_args()
	var out=FileAccess.open("res://.lab/"+("selection" if val else "paths")+".csv",FileAccess.WRITE)
	out.store_csv_line(["mode","task","cases","ate_target","used_jump","mean_seconds_if_ate","escaped_origin_20m"])
	var modes=["initial","ordinary","delay","reset","valley"]
	if val:modes=["25","50","75","100","125","150","175","200","225","240"]
	for mode in modes:
		var w=World.new()
		if val:
			w.training=true
			w.policy.weights=FileAccess.get_file_as_bytes("res://.lab/forest_"+mode+".f32").to_float32_array()
		for task in (["tree","move"] if val else ["direct","tree","low","move"]):
			var wins=0
			var jumps=0
			var travelled=0
			var seconds=0.0
			var cases=40 if val else 80
			for i in cases:
				w.start({"seed":(825000 if val else 875500)+i,"rabbits":1,"fruit":0,"rocks":0,"trees":0,"trained":mode!="initial","ordinary":mode=="ordinary","delay":mode=="delay","memory":mode!="reset"})
				var s=w.s
				var r=s.live[1]
				var p=Vector2(150,150)
				r.p=p
				r.prev=p
				r.face=Vector2.RIGHT
				r.aim=r.face
				r.mp=35.0
				if not val:r.sex=i%2
				var dir=Vector2.RIGHT.rotated(((i/2)%2*2-1)*(.18+.75*i/cases) if not val else (i%2*2-1)*(.18+.75*i/cases))
				var p2=p+dir*12.0
				if task=="tree":
					Grove.plant(w,p+dir*5.8,true)
					s.fixed[-1].sap=0
				if task=="low":
					s.oid-=1
					s.fixed[-1]={"id":-1,"kind":S.STONE,"p":p+dir*5.8,"rad":1.1,"high":.76}
				if task=="move":
					p2=p+dir*30
					# First patch has a single fruit. The second patch is initially out of sight.
					Grove.drop(w,p+dir*1.4,false,0)
					for j in 5:Grove.drop(w,p2+Vector2.from_angle(j*TAU/5)*2,false,0)
				else:Grove.drop(w,p2,false,0)
				w.field.reset(s)
				var seen_target=false
				var first=false
				var far=0.0
				for frame in (144 if task=="move" else 72):
					w.step()
					far=maxf(far,r.p.distance_to(p))
					if r.last_food==s.tick and r.p.distance_to(p)<5:first=true
					if r.last_food==s.tick and (task!="move" or (r.p.distance_to(p)>20 and first)):
						seconds+=s.tick*S.DT
						seen_target=true
						break
				travelled+=int(far>=20)
				wins+=int(seen_target)
				jumps+=int(s.count.jump>0)
			var row=[mode,task,cases,wins,jumps,snappedf(seconds/maxi(1,wins),.001),travelled]
			print(row)
			out.store_csv_line(PackedStringArray(row.map(func(v):return str(v))))
			out.flush()
	out.close()
	quit()
