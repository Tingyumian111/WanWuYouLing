extends SceneTree
var g
var failed=0
var checks=0
func _initialize():
	call_deferred("check")
func assert_ui(ok,expr):
	checks+=1
	if not ok:
		failed+=1
		print("FAIL ",expr)
func key(k,press=true):
	var ev=InputEventKey.new()
	ev.keycode=k
	ev.pressed=press
	g._input(ev)
func click(point):
	for pressed in [true,false]:
		var ev=InputEventMouseButton.new()
		ev.position=point
		ev.button_index=MOUSE_BUTTON_LEFT
		ev.pressed=pressed
		g._input(ev)
func tap(tag):
	for h in g.hotspots:
		if h[1]==tag:
			click(h[0].get_center())
			return
	assert_ui(false,"No hit box for "+tag)
func shot(label=""):
	g.scene_mouse=Vector2(-10,-10)
	g.msg=""
	g.follow_view(1)
	g.queue_redraw()
	await process_frame
	await RenderingServer.frame_post_draw
	if label:
		var img=root.get_texture().get_image()
		img.save_png("res://.lab/"+label+".png")
		if label in ["new","help","stats","genes","files"]:img.get_region(Rect2i(300,100,840,690)).save_png("res://.lab/check_"+label+".png")
		elif label in ["brain","tab2","tab3","tab0"]:img.get_region(Rect2i(1087,76,353,824)).save_png("res://.lab/check_"+label+".png")
func check():
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://.lab"))
	g=load("res://main.tscn").instantiate()
	root.add_child(g)
	g.test_hold=true
	g.storage="user://_tests/"
	await shot("start")
	tap("pause")
	assert_ui(g.paused,"pause")
	key(KEY_PERIOD)
	assert_ui(g.w.s.tick==1,"step")
	key(KEY_SPACE)
	assert_ui(not g.paused,"space")
	var index=g.who
	for t in 11:g.evolve()
	g.blend=1
	g.follow_view(1)
	await shot("running")
	tap("tab1")
	key(KEY_SPACE)
	await shot("brain")
	key(KEY_SPACE)
	assert_ui(g.page==1,"brain page")
	var before=hash(g.w.s)
	var state=g.w.rng.state
	tap("lab")
	await shot("comparison")
	assert_ui(g.modal=="lab" and hash(g.w.s)==before and state==g.w.rng.state,"counterfactual is read only")
	tap("cancel")
	await shot()
	tap("probe")
	await shot("probe")
	assert_ui(g.modal=="probe" and g.contrasts[0].x==g.contrasts[1].x,"isolated probe")
	tap("delay_3")
	await shot()
	tap("cue_right")
	await shot()
	tap("net_1")
	await shot()
	assert_ui(g.contrasts[0].p==g.contrasts[1].p,"memory ablation")
	assert_ui(hash(g.w.s)==before and state==g.w.rng.state,"probe isolation")
	tap("cancel")
	await shot()
	for i in [2,3,0]:
		tap("tab%d"%i)
		await shot("tab%d"%i)
	tap("genes")
	await shot("genes")
	tap("cancel")
	await shot()
	key(KEY_T)
	assert_ui(g.is_player(),"take")
	key(KEY_W)
	for t in 9:g.evolve()
	key(KEY_W,false)
	key(KEY_T)
	assert_ui(not g.is_player(),"give back")
	for t in 5:g.evolve()
	for panel in ["stats","files","help","new"]:
		g.show_modal(panel)
		await shot(panel)
		assert_ui(g.modal==panel,panel)
	tap("model1")
	await shot()
	tap("create")
	await shot()
	assert_ui(not g.w.s.cfg.memory and g.w.s.cfg.trained,"clear memory mode")
	for t in 10:g.evolve()
	assert_ui(g.write_slot(0,true),"write snapshot")
	var saved=g.w.rng.state
	g.evolve()
	assert_ui(g.load_world(g.save_path(0)) and saved==g.w.rng.state,"load snapshot")
	print("VIEWER ",checks," checks, ",failed," failures")
	quit(1 if failed else 0)
