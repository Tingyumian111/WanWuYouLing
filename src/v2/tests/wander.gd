extends SceneTree
## Empty 300m plain, all rabbits start alone in the centre with identical
## per-seed headings and charges. Separate from the distant-patch assay.
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
func _initialize():
	var validation="--validation" in OS.get_cmdline_user_args()
	var out=FileAccess.open("res://.lab/"+("exploration_grid" if validation else "empty")+".csv",FileAccess.WRITE)
	out.store_csv_line(["mode","trials","left_20m","turn_fraction","mean_max_distance"])
	for mode in (["forest_125","range_25","range_50","range_75"] if validation else ["initial","ordinary","delay","reset","valley"]):
		var turned=0
		var departed=0
		var distance=0.0
		var w=World.new()
		if validation:
			w.training=true
			w.policy.weights=FileAccess.get_file_as_bytes("res://.lab/"+mode+".f32").to_float32_array()
		for i in 60:
			w.start({"seed":(951000 if validation else 955000)+i,"rabbits":1,"trees":0,"rocks":0,"fruit":0,"trained":mode!="initial","ordinary":mode=="ordinary","delay":mode=="delay","memory":mode!="reset"})
			var r=w.s.live[1]
			var p=Vector2(150,150)
			r.p=p
			r.prev=p
			r.mp=50
			r.sex=i%2
			var d=0.0
			for t in S.DAY:
				w.step()
				d=maxf(d,r.p.distance_to(p))
				if r.thought==t+1 and r.act in [S.LEFT,S.RIGHT]:turned+=1
			departed+=int(d>=20)
			distance+=d
		var row=[mode,60,departed,turned/2880.0,distance/60]
		print(row)
		out.store_csv_line(PackedStringArray(row.map(func(v):return str(v))))
	out.close()
	quit()
