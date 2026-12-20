extends SceneTree
## Recreate the bundled example populations using only the simulation.
const S=preload("res://sim/spec.gd")
const World=preload("res://sim/world.gd")
func _initialize():
	var w=World.new()
	w.start()
	for day in [100,365]:
		while w.s.tick<S.DAY*day and w.s.live and not w.s.frozen:w.step()
		print(w.summary())
		var data=w.gene_pool()
		if data.is_empty():
			push_error("Population lost")
			quit(1)
			return
		var f=FileAccess.open_compressed("res://examples/stock_%d.wwyl"%day,FileAccess.WRITE,FileAccess.COMPRESSION_ZSTD)
		if not f:quit(1);return
		f.store_var(data,false)
		f.close()
		var tally={}
		for r in data.members:
			var kinds=[]
			for h in r.genes:
				if S.caption(h) not in kinds:kinds.append(S.caption(h))
			for k in kinds:tally[k]=tally.get(k,0)+1
		print("heritable rules ",tally)
	quit()
