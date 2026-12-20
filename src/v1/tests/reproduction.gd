extends SceneTree
## Follow a preset through the same GUI controller and verify the displayed
## results. A smaller drawing frequency keeps the test unobtrusive.
func _initialize():call_deferred("test")
func test():
	var g=load("res://main.tscn").instantiate()
	root.add_child(g)
	Engine.max_fps=0
	g.test_hold=true
	g.storage="user://_tests/"
	g.scene_mouse=Vector2(-250,-250)
	g.act("trials")
	var expected=g.results.stock100[3]
	g.act("preset/stock100/81004/40")
	g.act("create")
	var valid=g.w.s.cfg.seed==81004 and g.w.s.has("stock") and g.w.s.trial_limit==5760
	g.apply_rate(4)
	for i in 5765:
		if g.paused:break
		g.evolve()
		if i%120==0:
			g.follow_view(.25)
			g.queue_redraw()
			await RenderingServer.frame_post_draw
	var s=g.w.s
	var n=s.count
	print("REPLAY ",g.w.summary()," tick=",s.tick," paused=",g.paused)
	valid=valid and s.tick==expected.ticks and g.paused and not s.assisted
	valid=valid and s.live.size()==expected.alive and s.woods==expected.trees and s.food.size()==expected.fruits
	valid=valid and n.born==expected.born and n.dead==expected.dead and n.hunger==expected.hunger and n.mates==expected.mating
	valid=valid and n.eaten==expected.eat and n.applied==expected.used_bite_lesson and n.taught==expected.teach
	g.who=g.choose_focus()
	g.center=s.live[g.who].p
	g.unit=17.5
	g.follow=true
	g.msg=""
	g.follow_view(1)
	for mode in ["","stats","census"]:
		g.show_modal(mode)
		await process_frame
		await RenderingServer.frame_post_draw
		root.get_texture().get_image().save_png("res://.lab/forty"+mode+".png")
	print("Matched live replay to all checked metrics: ",valid)
	quit(0 if valid else 1)
