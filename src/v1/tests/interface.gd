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
		if label in ["new","firsts","help","find","events","stats","genes","census","lessons","lines","seeded","trials","transfer","long","preset","files","details","example"]:img.get_region(Rect2i(300,100,840,690)).save_png("res://.lab/check_"+label+".png")
		elif label in ["family","life","brain","drive"]:img.get_region(Rect2i(1087,76,353,824)).save_png("res://.lab/check_"+label+".png")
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
	for t in 55:g.evolve()
	g.blend=1
	g.follow_view(1)
	await shot("running")
	tap("tab1")
	await shot("brain")
	assert_ui(g.page==1,"brain page")
	tap("locus0")
	await shot("details")
	tap("cancel")
	await shot()
	tap("tab2")
	await shot("life")
	tap("tab3")
	await shot("family")
	tap("mark")
	key(KEY_B)
	await shot("find")
	tap("cancel")
	await shot()
	tap("tab0")
	await shot()
	tap("genes")
	await shot("genes")
	key(KEY_ESCAPE)
	await shot()
	tap("stats")
	await shot("stats")
	var original_state=hash(g.w.s)
	var rng_state=g.w.rng.state
	tap("census")
	await shot("census")
	assert_ui(g.census.genes.size()>0 and g.census.lines.size()>0,"population report")
	tap("group1")
	await shot("lessons")
	tap("group2")
	await shot("lines")
	assert_ui(hash(g.w.s)==original_state and rng_state==g.w.rng.state,"report is read only")
	tap("stats")
	await shot()
	tap("milestones")
	await shot("firsts")
	assert_ui(g.event_page==1,"open firsts directly")
	tap("recent")
	await shot("events")
	tap("cancel")
	await shot()
	tap("help")
	await shot("help")
	key(KEY_ESCAPE)
	await shot()
	tap("new")
	await shot("new")
	tap("cfgsexual")
	assert_ui(not g.draft.sexual,"change settings")
	tap("cancel")
	await shot()
	tap("files")
	await shot()
	tap("save0")
	if g.file_ask=="save0":
		await shot()
		tap("save0")
	await shot("files")
	tap("cancel")
	await shot()
	var st=g.w.s.tick
	tap("take")
	assert_ui(g.w.s.control==index and g.w.s.assisted,"player control")
	var r=g.w.s.live[index]
	var pos=r.p
	key(KEY_D)
	key(KEY_SPACE)
	g.evolve()
	g.evolve()
	assert_ui(r.z>0,"jump under control")
	key(KEY_D,false)
	await shot("drive")
	tap("take")
	assert_ui(g.w.s.control==0,"back to AI")
	tap("files")
	await shot()
	tap("load3")
	await shot()
	tap("load3")
	assert_ui(g.w.s.tick==st and not g.w.s.assisted and g.paused,"saved clean branch")
	g.zen=true
	g.resized()
	await shot("zen")
	key(KEY_F2)
	key(KEY_Z)
	await shot("all")
	key(KEY_Z)
	tap("sight")
	await shot("sight")
	g.show_modal("new")
	await shot()
	tap("lowerrabbits")
	tap("create")
	assert_ui(g.w.s.live.size()==180,"create world")
	key(KEY_F8)
	await shot()
	var photos=DirAccess.get_files_at(g.storage+"photos")
	assert_ui(photos.size()>0,"screenshot control")
	g.export_log()
	var logs=DirAccess.get_files_at(g.storage+"trends")
	assert_ui(logs.size()>0,"export trend history")
	var underlying=g.w
	await shot()
	tap("story")
	await shot("story0")
	assert_ui(g.chapter==0 and g.who==202 and g.w.s.tick==83,"checkpoints open")
	key(KEY_SPACE)
	g.story_frame(.8)
	assert_ui(g.w.s.tick==83,"story pause")
	tap("toggle")
	g.story_frame(1.25)
	assert_ui(g.w.s.tick>83,"story progresses")
	tap("next")
	await shot("story1")
	key(KEY_LEFT)
	assert_ui(g.chapter==0,"previous chapter")
	tap("scene4")
	await shot("story4")
	assert_ui(g.who==260 and g.w.s.live[260].eaten==0,"daughter before first meal")
	for i in 215:g.story_frame(.05)
	await shot("story5")
	assert_ui(g.chapter==5 and g.w.s.live[260].eaten==1,"daughter first meal")
	for i in 100:g.story_frame(.05)
	assert_ui(g.clip_finished,"story end")
	tap("end")
	assert_ui(g.chapter==-1 and g.w==underlying and g.w.s.tick==0,"unchanged world")
	await shot()
	tap("new")
	await shot()
	tap("source2")
	tap("create")
	await shot("transplant")
	assert_ui(g.w.s.has("stock") and g.w.s.stock.members.size()==159,"hundred-day sample seeded")
	g.show_modal("census")
	await shot("seeded")
	assert_ui(g.census.genes[0].num==g.census.genes[0].before,"transplant census")
	if not g.Experiments.data().is_empty():
		tap("stats")
		await shot()
		tap("trials")
		await shot("trials")
		assert_ui(g.results.full.size()==6,"archive opened")
		tap("series2")
		await shot("long")
		tap("preset/full/73130/100")
		assert_ui(g.stop_days==100 and g.seed_text=="73130","cross-year row day limit")
		g.show_modal("trials")
		await shot()
		tap("series1")
		await shot("transfer")
		tap("preset/rules100/81003/40")
		await shot("preset")
		assert_ui(g.founder_part==1 and g.founder_mode==2 and g.seed_text=="81003" and g.stop_days==40,"preset selection")
		tap("part")
		assert_ui(g.founder_part==2,"switch transfer type")
		tap("create")
		assert_ui(g.w.s.trial_limit==5760 and g.w.s.stock.part=="traits","preset selection applied")
		g.w.s.trial_limit=1
		g.evolve()
		assert_ui(g.paused and not g.w.s.has("trial_limit"),"automatic comparison pause")
	var world=g.World.new()
	world.start({"seed":811,"rabbits":2,"trees":0,"rocks":0,"fruit":0})
	var animal=world.s.live[1]
	animal.p=Vector2(40,40)
	animal.prev=animal.p
	animal.face=Vector2.RIGHT
	animal.aim=animal.face
	animal.mp=32
	world.s.live[2].p=Vector2(100,100)
	world.field.reset(world.s)
	g.Grove.drop(world,Vector2(38.9,40),false,0)
	g.w=world
	g.who=1
	g.enter()
	g.toggle_take()
	g.act_queue.append(g.S.BITE)
	g.scene_mouse=g.screen(Vector2(38.9,40))
	for k in 4:g.evolve()
	assert_ui(animal.eaten==1 and animal.mp>70,"single click turns toward fruit and bites once")
	g.toggle_take()
	g.w.s.live[1].mp=.001
	g.w.s.live[2].mp=.001
	g.evolve()
	await shot("empty")
	assert_ui(not g.w.s.live and g.paused,"extinction pauses")
	print("UI_CHECKS ",checks,"  FAIL ",failed)
	quit(failed)
