extends SceneTree
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
func _initialize():
	var args=OS.get_cmdline_user_args()
	var opts={}
	var days=50
	var period=5
	var runs=1
	for param in args:
		var pair=param.split("=")
		if pair.size()!=2:continue
		match pair[0]:
			"days":days=int(pair[1])
			"period":period=int(pair[1])
			"runs":runs=int(pair[1])
			"rain":opts.rain=float(pair[1])
			_:
				if S.DEFAULT.has(pair[0]):
					opts[pair[0]]=bool(int(pair[1])) if typeof(S.DEFAULT[pair[0]])==TYPE_BOOL else int(pair[1])
	var start_seed=opts.get("seed",S.DEFAULT.seed)
	for repeat in runs:
		var w=World.new()
		opts.seed=start_seed+repeat
		w.start(opts)
		var ms=Time.get_ticks_msec()
		var ms0=ms
		for i in days:
			for j in S.DAY:
				w.step()
				if w.s.live.is_empty() or w.s.frozen:break
			if (period and (i+1)%period==0) or i==days-1 or w.s.live.is_empty() or w.s.frozen:
				var now=Time.get_ticks_msec()
				print(w.summary(),"  曾进食 ",w.s.roll.eaters,"  体精 %.1f"%w.s.roll.mp,"  耗时 ",now-ms,"ms  总 ",now-ms0,"ms")
				ms=now
			if w.s.live.is_empty() or w.s.frozen:break
		print(JSON.stringify(w.s.count))
		print(JSON.stringify(w.s.milestones))
	quit()
