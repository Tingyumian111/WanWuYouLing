extends SceneTree
const Film=preload("res://tools/film_view.gd")
const FPS=30
const OPEN=4.2
const STORY=41.3
const END=6.5
const OUT="res://.lab/film/"
func _initialize():
	call_deferred("shoot")
func shoot():
	var test="preview" in OS.get_cmdline_user_args()
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(OUT))
	var g=Film.new()
	root.add_child(g)
	g.test_hold=true
	Engine.max_fps=0
	g.movie=true
	g.scene_mouse=Vector2(-1000,-1000)
	g.fill_numbers()
	g.zen=true
	g.resized()
	g.follow=false
	g.unit=20.5
	g.stage=1
	var dt=1.0/FPS
	var fps0=Time.get_ticks_msec()
	var n=roundi((OPEN+STORY+END)*FPS)
	var resume=0
	for i in n:
		var sec=float(i)/FPS
		if sec>=OPEN and g.stage==1:
			g.zen=false
			g.resized()
			g.stage=0
			g.story_open()
		if sec>=OPEN+STORY and g.stage==0:
			g.story_exit()
			g.stage=2
			g.zen=true
			g.resized()
			resume=i
		if g.stage:
			g.section=(i-resume)*dt
			g.time=sec
			if i%5==0:g.evolve()
			g.blend=(i%5)/5.0
			g.unit=20.5+g.section*.55 if g.stage==1 else 20.5-g.section*.62
			g.follow_view(0)
		else:g.story_frame(dt)
		if not test or i in [60,160,365,407,552,723,979,1179,1222,1354,1491]:
			g.queue_redraw()
			await RenderingServer.frame_post_draw
			var photo=root.get_texture().get_image()
			var err=photo.save_jpg(OUT+"f_%05d.jpg"%i,.962)
			if err!=OK:quit(1);return
			if test:print("preview at ",sec," stage ",g.stage," chapter ",g.chapter," tick ",g.w.s.tick," size ",photo.get_size())
		if i%300==0:print(i," / ",n,"  time ",(Time.get_ticks_msec()-fps0)/1000.0)
	print("Complete ",g.display_counts,"  frames ",n)
	quit()
