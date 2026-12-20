extends SceneTree
func _initialize():
	call_deferred("check")
func check():
	var game=load("res://main.tscn").instantiate()
	root.add_child(game)
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	print("PREVIEW ",game.who," @ ",game.center)
	root.get_texture().get_image().save_png("res://.lab/visual.png")
	quit()
