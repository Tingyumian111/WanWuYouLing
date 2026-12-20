extends SceneTree
## Independent trajectory per seed. Launch in headless mode; no user saves touched.
const Experiments=preload("res://sim/experiments.gd")
const S=preload("res://sim/spec.gd")
const World=preload("res://sim/world.gd")
func _initialize():
	var args=OS.get_cmdline_user_args()
	var mode=args[0] if args else "full"
	var days=int(args[1]) if args.size()>1 else 100
	var runs=int(args[2]) if args.size()>2 else 6
	var seed0=int(args[3]) if args.size()>3 else S.DEFAULT.seed
	var folder=args[4] if args.size()>4 else "res://.lab/"
	if not Experiments.NAMES.has(mode) or days<1 or runs<1:
		push_error("Unknown group or invalid duration")
		quit(2)
		return
	if not folder.ends_with("/"):folder+="/"
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(folder))
	var out=FileAccess.open(folder+mode+".csv",FileAccess.WRITE)
	if not out:quit(2);return
	out.store_csv_line(["mode","seed","target_days","ticks","days","start","alive","trees","fruits","born","dead","injury","hunger","old_age","peak_gen","eat","without_bite_gene","mating","teach","used_bite_lesson","germination","peak_count","proof","legacy","distinct_lineages","time_s"])
	for i in runs:
		var w=World.new()
		var option=Experiments.settings(mode,seed0+i)
		var stock=Experiments.make_stock(option.source,option.part)
		if option.source and not stock:
			push_error("Missing stock")
			quit(1)
			return
		w.start(option.cfg,stock)
		var t0=Time.get_ticks_msec()
		var s=w.s
		var peak=s.live.size()
		while s.tick<days*S.DAY and s.live and not s.frozen:
			w.step()
			peak=maxi(peak,s.live.size())
			if s.tick%(25*S.DAY)==0:
				print(mode,'  ',w.summary(),'  s=',(Time.get_ticks_msec()-t0)*.001)
			if s.tick%S.DAY==0 and s.count.dead+s.live.size()!=s.cfg.rabbits+s.count.born:
				push_error("count integrity failure")
				quit(1)
				return
		var lineages={}
		for r in s.live.values():
			var id=r.id
			while s.family[id].mom:id=s.family[id].mom
			lineages[id]=true
		var n=s.count
		var row=[mode,s.cfg.seed,days,s.tick,"%.4f"%(s.tick/float(S.DAY)),s.cfg.rabbits,s.live.size(),s.woods,s.food.size(),n.born,n.dead,n.hurt,n.hunger,n.age,s.max_gen,n.eaten,n.explore_eat,n.mates,n.taught,n.applied,n.sprout,peak,int(s.milestones.has("proof")),int(s.milestones.has("legacy")),lineages.size(),"%.2f"%((Time.get_ticks_msec()-t0)*.001)]
		out.store_csv_line(PackedStringArray(row.map(func(n0):return str(n0))))
		out.flush()
		print("FINISHED ",row)
	out.close()
	quit()
