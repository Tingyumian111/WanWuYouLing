extends SceneTree
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
const Grove=preload("res://sim/grove.gd")
func restore_forest(w,i):
	var state=w.rng.state
	w.rng.seed=7312900+i
	var n=0
	for j in 600:
		var p=S.pos(w.rng,10)
		if not w.field.vacant(p,12.0):continue
		if w.s.soil[Grove.cell(p)].level<32:continue
		var free=true
		for r in w.s.live.values():
			if r.p.distance_squared_to(p)<9.0:
				free=false
				break
		if not free:continue
		Grove.plant(w,p,true)
		n+=1
		if n==8:break
	w.rng.state=state
	return n


# Run with the v2 Godot project. No window, save slot or interactive input.
# A smoke run uses the same restore and treatment functions on a short horizon.
const SNAPSHOT = "res://.lab/valley-branch.wwyl"
func _initialize():
	var smoke = "--smoke" in OS.get_cmdline_user_args()
	var w = World.new()
	w.start()
	var start_tick = 12 if smoke else 810*S.DAY
	var stop_tick = 24 if smoke else 124421
	while w.s.tick < start_tick and w.s.live and not w.s.frozen:
		w.step()
		if w.s.tick%(50*S.DAY)==0:
			print(w.summary())
	if w.s.tick != start_tick or w.save(SNAPSHOT) != OK:
		push_error("Could not save checkpoint. Ensure .lab/ exists.")
		quit(1)
		return
	if not smoke and [w.s.live.size(),w.s.woods,w.s.count.born] != [21,6,4380]:
		push_error("Baseline diverged before day 811.")
		quit(1)
		return
	run_trials(1 if smoke else 12,stop_tick,smoke)

func run_trials(reps,stop_t,smoke):
	var fname="res://.lab/branches-smoke.csv" if smoke else "res://.lab/branches.csv"
	var f=FileAccess.open(fname,FileAccess.WRITE)
	f.store_line("run,trees,zero,added,tick,n,births,matings,meals,trees_end,dead,age,starved,horizon_births,adultF,adultM")
	var stamp=Time.get_ticks_msec()
	for i in range(reps):
		for grow in 2:
			for neutral in 2:
				var w=World.new()
				if w.restore(SNAPSHOT)!=OK:
					print("LOAD FAILED")
					quit(1)
					return
				if i>0:w.rng.seed=17003000+i
				var added=restore_forest(w,i) if grow else 0
				var s=w.s
				if neutral:
					# Preserve hidden state, observations and random draws. Neutralise action biases only.
					for r in s.live.values():r.bias.fill(0.0)
				var st=s.count.duplicate()
				var late=st.born
				var handled=st.born
				while s.live and s.tick<stop_t and not s.frozen:
					w.step()
					if neutral and s.count.born>handled:
						for r in s.live.values():
							if r.born==s.tick:r.bias.fill(0.0)
						handled=s.count.born
					if s.tick==stop_t-15*S.DAY:late=s.count.born
				var af=0
				var am=0
				for r in s.live.values():
					if r.growth>=1.0:
						if r.sex:am+=1
						else:af+=1
				var c=s.count
				var v=[i,grow,neutral,added,s.tick,s.live.size(),c.born-st.born,c.mates-st.mates,c.eaten-st.eaten,s.woods,c.dead-st.dead,c.age-st.age,c.hunger-st.hunger,(c.born-late if s.tick>=stop_t-15*S.DAY else 0),af,am]
				f.store_csv_line(PackedStringArray(v.map(func(q):return str(q))))
				f.flush()
		print("trial ",i," complete ",(Time.get_ticks_msec()-stamp)/1000.0)
	f.close()
	quit()
