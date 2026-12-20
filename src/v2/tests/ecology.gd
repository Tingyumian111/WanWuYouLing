extends SceneTree
const S=preload("res://sim/spec.gd")
const World=preload("res://sim/world.gd")

func _initialize():
	var args=OS.get_cmdline_user_args()
	var mode=args[0] if args.size()>0 else "valley"
	var days=int(args[1]) if args.size()>1 else 5
	var seeds=args[2].split(",") if args.size()>2 else ["73129"]
	var f=FileAccess.open("res://.lab/"+mode+"_"+str(days)+"_days.csv",FileAccess.WRITE)
	f.store_csv_line(["mode","seed","days","tick","alive","fruits","births","deaths","pairs","food","first_200_ate","age","hunger","jump","max_gen","offspring_ate","trees","avg_mp","decisions","elapsed_s"])
	for code in seeds:
		var w=World.new()
		var start=Time.get_ticks_msec()
		w.start({"seed":int(code),"memory":mode!="reset","trained":mode!="initial","ordinary":mode=="ordinary","delay":mode=="delay"})
		var s=w.s
		for d in days:
			for tick in S.DAY:
				w.step()
				if not s.live or s.frozen:break
			var ate=0
			var cubs=0
			for r in s.family.values():
				if r.first_meal>=0:
					if r.id<=200:ate+=1
					else:cubs+=1
			var row=[mode,code,d+1,s.tick,s.live.size(),s.food.size(),s.count.born,s.count.dead,s.count.mates,s.count.eaten,ate,s.count.age,s.count.hunger,s.count.jump,s.max_gen,cubs,s.woods,snappedf(s.roll.mp,.01),s.count.decisions,(Time.get_ticks_msec()-start)/1000.0]
			f.store_csv_line(PackedStringArray(row.map(func(v):return str(v))))
			f.flush()
			if d==0 or (d+1)%5==0 or d==days-1 or s.frozen or not s.live:print(row)
			if s.frozen or not s.live:break
	f.close()
	quit()
