extends SceneTree
## Runs the same interactive scene as a normal launch. Wall-clock measurements
## include drawing, the observer UI and all animals. Does not access live saves.
func _initialize():call_deferred("bench")
func bench():
	var g=load("res://main.tscn").instantiate()
	root.add_child(g)
	g.storage="user://_tests/"
	for j in 45:await process_frame
	for speed in [0,2,4]:
		g.apply_rate(speed)
		var n=g.w.s.tick
		var t=Time.get_ticks_msec()
		var frames=0
		var max_time=0
		var prev=t
		while Time.get_ticks_msec()-t<6100:
			await process_frame
			frames+=1
			var now=Time.get_ticks_msec()
			max_time=maxi(max_time,now-prev)
			prev=now
		var seconds=(Time.get_ticks_msec()-t)*.001
		print("PROFILE target=",g.RATES[speed],"x actual=%.2fx fps=%.1f max_ms=%d alive=%d days=%.2f"%[(g.w.s.tick-n)/6.0/seconds,frames/seconds,max_time,g.w.s.live.size(),float(g.w.s.tick)/144.0])
	quit()
