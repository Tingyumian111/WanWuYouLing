extends SceneTree
const World=preload("res://sim/world.gd")
const S=preload("res://sim/spec.gd")
func _initialize():
	var w=World.new()
	w.start()
	var s=w.s
	for i in 4*S.DAY:
		w.step()
		if s.tick in [83,128,149,194,273,323]:
			var target=260 if s.tick>=273 else 202
			var r=s.live[target]
			print("frame ",s.tick,"  ",target," ",r.p," active ",r.active,"  ",r.growth,"  ", r.mp,"  ",r.reason,"  ", r.genes.size()," sex ",r.sex)
			var err=w.save("res://examples/trace_%d.wwyl"%s.tick)
			if err!=OK:quit(err);return
		if s.milestones.has("proof"):break
	if not s.milestones.has("proof"):
		push_error("No proof found!")
		quit(1)
		return
	print(s.milestones.proof)
	var proof=s.milestones.proof
	for id in [proof.extra.origin,proof.id]:
		var r=w.find(id)
		print("id ",id,"  born ",r.born," mom ",r.mom," dad ",r.dad," first ",r.first_meal, " food gene ",r.has_food_logic," applied ",r.applied)
		print("Birth ",r.genes.map(func(h):return S.caption(h)))
		print("History ",r.journal)
		print("Learned ",r.rules.filter(func(h):return h.locus==proof.extra.locus))
		print("pos",r.p)
		print("relevant ", r.rules.filter(func(h):return h.k==S.FRUIT))
	var f=s.family[proof.extra.origin]
	print(f)
	quit()
