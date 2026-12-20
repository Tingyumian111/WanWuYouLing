extends SceneTree
## Two mirrored presentations. Head and body are held still for a single
## observation. The fruit is then removed silently and a screen is placed
## straight ahead. All post-cue sensor values, biases and RNG seeds match.
const Probe=preload("res://sim/probe.gd")
const B=preload("res://sim/brain.gd")
func check(ok,what):
	if not ok:
		push_error(what)
		quit(1)
		return false
	return true

func _initialize():
	var cases=100
	var out=FileAccess.open("res://.lab/memory_test.csv",FileAccess.WRITE)
	out.store_csv_line(["mode","gap","cases","toward","opposite","other","p_toward","p_opposite","mean_delta_mass"])
	for mode in ["initial","ordinary","delay","reset","valley"]:
		for gap in [1,2,3,5,8]:
			if gap>1 and mode not in ["valley","delay"]:continue
			measure(mode,gap,cases,out)
	out.close()
	quit()

func measure(mode,gap,cases,out):
	var direct=0
	var wrong=0
	var pc=0.0
	var pw=0.0
	var delta_mass=0.0
	for trial in cases:
		var ref=null
		for side in [-1,1]:
			var d=Probe.run(mode,trial,side,gap)
			if not check(not d.is_empty(),"Missing cue"):return
			var p=d.p
			if ref!=null:
				if not check(ref.x==d.x and ref.offset==d.offset,"post-cue leak"):return
				if not check(mode!="reset" or ref.p==d.p,"reset leak"):return
				for i in B.A:delta_mass+=absf(p[i]-ref.p[i])*.5
			ref=d
			var correct=[2,4] if side==-1 else [3,5]
			var reverse=[3,5] if side==-1 else [2,4]
			pc+=p[correct[0]]+p[correct[1]]
			pw+=p[reverse[0]]+p[reverse[1]]
			direct+=int(d.choice in correct)
			wrong+=int(d.choice in reverse)
	var n=cases*2
	var row=[mode,gap,n,direct,wrong,n-direct-wrong,pc/n,pw/n,delta_mass/cases]
	out.store_csv_line(PackedStringArray(row.map(func(v):return str(v))))
	print(row)
