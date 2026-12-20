extends "res://view/replay.gd"
const Song=preload("res://view/song.gd")
var storage="user://"
var tune=Song.new()
var act_queue=[]
var accumulator=0.0
var clock_window=0.0
var counted=0
var click_origin=Vector2.ZERO
var moved=false
var dragging=""
var mouse_down=false
var cursor_type=-1
var zoom_cache=14.5
var test_hold=false
var original_size=Vector2.ZERO
var held={}
var pending_load=""
var rate_limit=0
var test_mode=false

func _ready():
	Engine.max_fps=60
	get_window().min_size=Vector2i(950,610)
	set_fonts()
	layout()
	setup_field()
	tune.setup(self)
	begin(S.DEFAULT)
	get_viewport().size_changed.connect(resized)
	get_tree().auto_accept_quit=false
	if DisplayServer.get_name()!="headless":DisplayServer.set_icon(art.crest.get_image())
	if "--verify-game" in OS.get_cmdline_user_args():
		test_hold=true
		call_deferred("verify_build")
	elif "--story" in OS.get_cmdline_user_args():story_open()

func begin(config:Dictionary,stock:Dictionary={}):
	w=World.new()
	w.start(config,stock)
	who=choose_focus()
	enter()
	paused=false

func enter():
	sight=false
	zen=false
	follow=true
	manual_n=0
	unit=14.5
	prep()
	if w.s.live.has(who):center=w.s.live[who].p
	else:center=Vector2(150,150)
	prepare_field()
	follow_view(1.0)
	queue_redraw()
func prep():
	modal=""
	hotspots.clear()
	scroll=0
	accumulator=0
	blend=1
	speed_index=0
	page=0
	dragging=""
	act_queue.clear()
	held.clear()
	actual=0
	clock_window=0
	counted=0
	layout()
func resized():
	layout()
	if chapter>=0:story_layout()
	follow_view(1.0)
	queue_redraw()
func _notification(what):
	if what==NOTIFICATION_WM_CLOSE_REQUEST and is_inside_tree():
		if not test_hold and not w.s.is_empty():
			if chapter>=0:story_exit()
			write_slot(5,true)
		get_tree().quit()
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT:
		held.clear()
		act_queue.clear()
		dragging=""
		mouse_down=false
func manual_command()->Dictionary:
	var p:Vector2=realpos(scene_mouse)
	var move=Vector2(int(held.get(KEY_D,false))-int(held.get(KEY_A,false)),int(held.get(KEY_S,false))-int(held.get(KEY_W,false)))
	var act:int=act_queue.pop_front() if act_queue else S.REST
	if mouse_down and not act:act=S.BITE
	var id=w.s.control
	var r=w.s.live[id]
	var look=p-r.p
	if act==S.REST and r.pending==S.BITE:act=S.BITE
	if act==S.BITE:move=Vector2.ZERO
	return {"move":move,"look":look,"act":act,"run":held.get(KEY_SHIFT,false)}
func evolve():
	var old=w.s.control
	var live=w.s.live.get(who,{})
	var babies=w.s.count.born
	w.step(manual_command() if old else {})
	if w.s.control:
		w.field.sense(w.s,w.s.live[w.s.control])
	if old and not w.s.control:
		paused=true
		note("接管的灵兔已死亡，世界暂停。可从「接管前」读档。")
	if live and audio_on and speed_index<=1:
		if live.last_food==w.s.tick:tune.play("eat")
		if live.air==5:tune.play("jump",-26)
		if w.s.count.born>babies and live.p.distance_to(center)<27:tune.play("hatch",-23)
	if w.s.has("trial_limit") and w.s.tick>=w.s.trial_limit:
		w.s.erase("trial_limit")
		paused=true
		note("已到对照日期 · G 查看统计，按空格继续")
	if w.s.live.is_empty() or w.s.frozen:paused=true

func _process(dt):
	if test_hold:return
	elapsed+=dt
	if chapter>=0:
		story_frame(dt)
		return
	if not paused and not modal:
		time+=dt
		tune.tick(elapsed)
		accumulator=minf(.85,accumulator+minf(dt,.15)*RATES[speed_index])
		var before=Time.get_ticks_usec()
		while accumulator>=S.DT and not paused:
			evolve()
			accumulator-=S.DT
			counted+=1
			if Time.get_ticks_usec()-before>24500:break
		blend=clampf(accumulator*S.HZ,0.0,1.0) if speed_index==0 else 1.0
		clock_window+=dt
		if clock_window>=.9:
			actual=counted*S.DT/clock_window
			counted=0
			clock_window=0
	elif paused:blend=1.0
	if not modal:follow_view(dt)
	picked=entry(scene_mouse,1.8) if not modal and not is_player() and area.has_point(scene_mouse) and not dragging else 0
	queue_redraw()
func _draw():
	if w.s.is_empty():return
	hotspots.clear()
	hover_item=""
	tooltip=""
	pointer_blocked=modal!=""
	paint_land()
	if chapter>=0:
		markers()
		story_paint()
		hud_overlay()
		var hand=Input.CURSOR_POINTING_HAND if hover_item else Input.CURSOR_ARROW
		if cursor_type!=hand:
			Input.set_default_cursor_shape(hand)
			cursor_type=hand
		return
	if not zen:
		markers()
		atlas()
		dock()
		inspector()
		toolbar()
		if not modal and not dragging:nature_hint()
		if is_player():pilot_hints()
		if not w.s.live or w.s.frozen:
			var p=area.get_center()
			rect(p.x-201,p.y-76,402,152,NIGHT,16)
			txt("这个世界的灵兔已灭绝" if not w.s.live else w.s.frozen,p.x,p.y-42,21,PAPER,bold,1)
			txt("最高第 %d 代  ·  累计诞生 %d 只"%[w.s.max_gen,w.s.count.born],p.x,p.y-5,15,PALE,font,1)
			btn(p.x-149,p.y+19,140,39,"stats","查看统计","chart",1)
			btn(p.x+9,p.y+19,140,39,"new","新世界","new",3)
	if modal:overlay()
	hud_overlay()
	var style=Input.CURSOR_POINTING_HAND if hover_item or (picked and not zen) else Input.CURSOR_ARROW
	if dragging and moved:style=Input.CURSOR_DRAG
	if cursor_type!=style:
		Input.set_default_cursor_shape(style)
		cursor_type=style

func select_rabbit(id:int):
	if not w.s.family.has(id):
		note("尚未查到该个体")
		return
	if is_player() and id!=w.s.control:
		note("按 T 交回控制后可以切换观察对象")
		return
	who=id
	scroll=0
	var r=w.find(id)
	if r:
		center=r.p
		follow=not bool(r.dead)
		if unit<5:unit=14.5
		constrain()
	if r.is_empty():page=3
	modal=""
func neighbour(d:int):
	if not w.s.live:return
	var ids=w.s.live.keys()
	var at=ids.find(who)
	select_rabbit(ids[posmod(at+d,ids.size()) if at!=-1 else 0])
func flip_pause():
	if not w.s.live or w.s.frozen:return
	paused=not paused
	accumulator=0
	blend=1.0
	counted=0
	clock_window=0
func show_modal(k:String):
	modal=k
	dragging=""
	mouse_down=false
	modal_scroll=0
	file_ask=""
	seed_focus=false
	held.clear()
	act_queue.clear()
	hotspots.clear()
	if k=="trials" and not results:results=Experiments.data()
	if k=="census":
		census=Census.gather(w)
		census_page=0
	if k=="new":
		stop_days=0
		founder_mode=0
		founder_part=0
		draft=w.s.cfg.duplicate()
		seed_text=str(draft.seed)
	if k=="files":update_slots()
	if k=="find":find_input=""
	queue_redraw()
func save_path(i:int)->String:
	return storage+"world_%d.wwyl"%i
func update_slots():
	slots=[]
	for i in SLOT_NAMES.size():
		var cfg=ConfigFile.new()
		var p=save_path(i)
		var m={}
		if FileAccess.file_exists(p):
			if cfg.load(p+".cfg")==OK:
				m={"summary":cfg.get_value("file","summary","存档"),"at":cfg.get_value("file","at","")}
			else:m={"summary":"未命名存档","at":""}
		slots.append(m)
func write_slot(i:int,quiet=false)->bool:
	var path=save_path(i)
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(storage))
	w.s["camera"]={"who":who,"center":center,"unit":unit,"page":page,"follow":follow}
	var err=w.save(path)
	if err!=OK:
		note("存档失败  "+error_string(err))
		return false
	var cfg=ConfigFile.new()
	cfg.set_value("file","summary","种子 %d    ·    %s    ·    %d 只    ·    第 %d 代"%[w.s.cfg.seed,S.date(w.s.tick),w.s.live.size(),w.s.max_gen])
	cfg.set_value("file","at",Time.get_datetime_string_from_system(false,true)+("  已干预" if w.s.assisted else "  自然演化"))
	cfg.save(path+".cfg")
	if not quiet:note("保存成功   ·   "+SLOT_NAMES[i])
	file_ask=""
	update_slots()
	return true
func load_world(path:String)->bool:
	var from=World.new()
	var err=from.restore(path)
	if err!=OK:
		note("读取失败，文件损坏或版本不匹配")
		return false
	w=from
	var cam=w.s.get("camera",{})
	who=cam.get("who",0)
	if not who:who=choose_focus()
	if w.s.control:who=w.s.control
	enter()
	center=cam.get("center",center)
	unit=cam.get("unit",unit)
	page=cam.get("page",0)
	follow=cam.get("follow",true)
	paused=true
	follow_view(0)
	note("世界已恢复，按空格或 P 继续")
	return true
func export_log():
	var folder=ProjectSettings.globalize_path(storage+"trends")
	DirAccess.make_dir_recursive_absolute(folder)
	var path=folder+"/谷地_%d_%d_%s.csv"%[w.s.cfg.seed,w.s.tick,Time.get_datetime_string_from_system(false,false).replace(":","")]
	var f=FileAccess.open(path,FileAccess.WRITE)
	if not f:
		note("导出失败")
		return
	f.store_string(String.chr(65279))
	f.store_csv_line(["种子","干预","模拟秒"]+DATASETS)
	for row in w.s.samples:
		var arr=PackedStringArray([str(w.s.cfg.seed),str(int(w.s.assisted)),str(row[0]/6.0)])
		for j in range(1,row.size()):arr.append(str(row[j]))
		f.store_csv_line(arr)
	f.close()
	note("已导出至存档目录下的 trends 文件夹")
func toggle_take():
	if is_player():
		var r=w.s.live[w.s.control]
		w.s.control=0
		r.trace.clear()
		r.pending=0
		r.gait=0
		r.reason="归还控制"
		mouse_down=false
		act_queue.clear()
		held.clear()
		w.log_r(r,"交还大脑",2)
		note("已交回大脑 · 此世界保留干预标记")
	elif w.s.live.has(who):
		if not write_slot(3,true):return
		var r=w.s.live[who]
		w.s.assisted=true
		w.s.control=who
		r.pending=0
		w.field.sense(w.s,r)
		r.trace.clear()
		w.log_r(r,"人工接管",2)
		w.announce("人工接管 "+S.num(who),who,2)
		speed_index=0
		page=0
		follow=true
		unit=maxf(14,unit)
		center=r.p
		paused=false
		accumulator=0
		blend=1
		note("WASD 移动   ·   Shift 跑   ·   空格跳   ·   左键咬   ·   E 求偶")

func apply_rate(i):
	if is_player() and i!=0:note("接管时使用正常速度")
	elif not w.s.frozen and w.s.live:
		speed_index=i
		paused=false
		clock_window=0
		counted=0
		actual=0
func flip_flag():
	if w.s.marked.has(who):
		w.s.marked.erase(who)
		note("已取消关注")
	elif w.s.marked.size()<90:
		w.s.marked.append(who)
		note("已关注 "+S.num(who)+"    ·    按 B 查看关注")
	else:note("最多关注 90 只灵兔")
func act(key:String):
	if not key:return
	if key!="sound":tune.play("press")
	if key!="seed":seed_focus=false
	match key:
		"story":
			held.clear()
			act_queue.clear()
			dragging=""
			mouse_down=false
			story_open()
		"pause":flip_pause()
		"step":
			paused=true
			evolve()
			blend=1.0
		"focus":
			if w.s.live.has(who):
				var q=w.s.live[who]
				if follow and center.distance_to(q.p)<10 and not is_player():follow=false
				else:
					follow=true
					center=q.p
					unit=maxf(unit,11)
			else:neighbour(1)
		"sight":sight=not sight
		"soil":show_soil=not show_soil
		"map":small_map=not small_map
		"all":
			if unit>min_unit()+.1:
				zoom_cache=unit
				unit=min_unit()
			else:
				unit=maxf(zoom_cache,10)
				if w.s.live.has(who):center=w.s.live[who].p
			constrain()
		"zoom+","zoom-":zoom_to(unit*(1.28 if key=="zoom+" else .78),area.get_center())
		"next_r","prev_r":neighbour(1 if key=="next_r" else -1)
		"mark":flip_flag()
		"take":toggle_take()
		"sound":
			audio_on=not audio_on
			if audio_on:tune.play("mark")
			note("已开启环境音" if audio_on else "已静音")
		"cancel":show_modal("")
		"events","milestones":
			event_page=int(key=="milestones")
			show_modal("events")
		"help","stats","trials","census","genes","files","new","find":show_modal(key)
		"export":export_log()
		"folder":OS.shell_open(ProjectSettings.globalize_path(storage))
		"findgo":select_rabbit(int(find_input))
		"seed":
			fresh_key=true
			seed_focus=true
		"part":founder_part=(founder_part+1)%3
		"nolimit":stop_days=0
		"copycfg","default":
			stop_days=0
			founder_mode=0
			founder_part=0
			draft=w.s.cfg.duplicate() if key=="copycfg" else S.DEFAULT.duplicate()
			seed_text=str(draft.seed)
		"roll":seed_text=str(10000+randi()%99989999)
		"create":
			if int(seed_text)<1:
				note("请输入大于 0 的种子")
				return
			var stock=Experiments.make_stock(founder_mode,founder_part,w)
			if founder_mode and not stock:
				note("没有可用样本，请改用随机初代")
				return
			if not write_slot(4,true):return
			draft.seed=int(seed_text)
			begin(draft,stock)
			if stop_days:w.s.trial_limit=stop_days*S.DAY
			note("世界初生    ·    种子 "+str(draft.seed))
		"up","down":
			var n=-1 if key=="up" else 1
			if modal:modal_scroll+=n*(7 if modal in ["events","census"] else 3)
			else:scroll+=n*(2 if page==3 else 1)
		"recent","firsts":
			modal_scroll=0
			event_page=int(key=="firsts")
		_:
			if key.begins_with("rate"):apply_rate(int(key.substr(4)))
			elif key.begins_with("pick"):select_rabbit(int(key.substr(4)))
			elif key.begins_with("locus"):
				info_index=int(key.substr(5))
				show_modal("details")
			elif key.begins_with("tab"):
				page=int(key.substr(3))
				scroll=0
			elif key.begins_with("source"):
				if key=="source1" and not w.s.live:note("当前没有存活的灵兔")
				else:founder_mode=int(key.substr(6))
			elif key.begins_with("series"):trial_group=int(key.substr(6))
			elif key.begins_with("measure"):trial_metric=int(key.substr(7))
			elif key.begins_with("preset/"):
				var opt=Experiments.settings(key.get_slice("/",1),int(key.get_slice("/",2)))
				show_modal("new")
				draft=opt.cfg
				seed_text=str(opt.cfg.seed)
				founder_mode=opt.source
				founder_part=opt.part
				stop_days=int(key.get_slice("/",3))
			elif key.begins_with("group"):
				census_page=int(key.substr(5))
				modal_scroll=0
			elif key.begins_with("graph"):graph_key=int(key.substr(5))
			elif key.begins_with("manual"):help_at=int(key.substr(6))
			elif key.begins_with("cfg"):
				var k=key.substr(3)
				draft[k]=not draft[k]
				if not draft.learning or not draft.generations:draft.imprint=false
				if not draft.generations:draft.mutation=false
				if k=="imprint" and not draft.imprint and (not draft.learning or not draft.generations):note("需同时启用后天学习与遗传特征")
			elif key.begins_with("rain"):draft.rain=[0.0,.45,1.0,1.75][int(key.substr(4))]
			elif key.begins_with("lower") or key.begins_with("raise"):
				var k=key.substr(5)
				var step={"rabbits":20,"trees":10,"fruit":50,"rocks":10}[k]
				draft[k]+=step*(-1 if key.begins_with("lower") else 1)
				draft=S.clamp_config(draft)
				draft.rabbits=maxi(2,draft.rabbits)
			elif key.begins_with("save") or key.begins_with("load"):
				var i=int(key.substr(4))
				if file_ask!=key and slots[i]:
					file_ask=key
				elif key.begins_with("save"):write_slot(i)
				else:load_world(save_path(i))
	queue_redraw()
func map_move(p):
	center=((p-minimap.position)/minimap.size)*S.SIDE
	follow=false
	constrain()
func _input(ev):
	if w.s.is_empty():return
	if ev is InputEventKey and ev.pressed and not ev.echo and ev.keycode==KEY_F8:
		still_photo()
		return
	if chapter>=0:
		if ev is InputEventMouse:scene_mouse=ev.position
		if ev is InputEventMouseButton and ev.button_index==MOUSE_BUTTON_LEFT and ev.pressed:
			for i in range(hotspots.size()-1,-1,-1):
				var h=hotspots[i]
				if h[0].has_point(scene_mouse):
					story_action(h[1])
					return
		if ev is InputEventKey and ev.pressed and not ev.echo:
			match ev.keycode:
				KEY_ESCAPE:story_exit()
				KEY_LEFT:story_action("prev")
				KEY_RIGHT:story_action("next")
				KEY_SPACE,KEY_P:story_action("toggle")
		return
	if ev is InputEventMouseMotion:
		scene_mouse=ev.position
		if dragging=="map":map_move(scene_mouse)
		if dragging=="pan":
			if not moved and scene_mouse.distance_to(click_origin)>4:
				moved=true
				follow=false
			if moved:
				center-=ev.relative/unit
				constrain()
	elif ev is InputEventMouseButton:
		scene_mouse=ev.position
		if not ev.pressed:
			if ev.button_index==MOUSE_BUTTON_LEFT:
				mouse_down=false
				if dragging=="pan" and not moved and not modal and not zen:
					var id=entry(scene_mouse,1.9)
					if id:
						who=id
						scroll=0
						follow=true
						tune.play("mark",-26)
			if ev.button_index in [MOUSE_BUTTON_LEFT,MOUSE_BUTTON_RIGHT,MOUSE_BUTTON_MIDDLE]:dragging=""
			return
		if ev.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
			var d=1 if ev.button_index==MOUSE_BUTTON_WHEEL_UP else -1
			if modal:modal_scroll-=d
			elif not zen and scene_mouse.x>left:scroll-=d
			elif area.has_point(scene_mouse):zoom_to(unit*pow(1.16,d),scene_mouse)
			return
		if ev.button_index==MOUSE_BUTTON_LEFT:
			for i in range(hotspots.size()-1,-1,-1):
				var hit=hotspots[i]
				if hit[0].has_point(scene_mouse):
					if hit[1]=="map_go":
						dragging="map"
						map_move(scene_mouse)
					else:act(hit[1])
					return
		if modal:
			if ev.button_index==MOUSE_BUTTON_RIGHT:show_modal("")
			return
		if not area.has_point(scene_mouse):return
		if is_player():
			if ev.button_index==MOUSE_BUTTON_LEFT:
				mouse_down=true
				if act_queue.size()<3:act_queue.append(S.BITE)
			return
		dragging="pan"
		moved=false
		click_origin=scene_mouse
	elif ev is InputEventKey:
		var k=ev.keycode
		if not ev.pressed:
			held.erase(k)
			return
		if modal:
			if k==KEY_ESCAPE:show_modal("")
			elif modal=="new" and seed_focus or modal=="find":
				var digits=seed_text if seed_focus else find_input
				if k==KEY_BACKSPACE:digits=digits.left(-1)
				elif k in [KEY_KP_ENTER,KEY_ENTER]:
					if modal=="find":act("findgo")
					else:seed_focus=false
					return
				elif ev.unicode>=48 and ev.unicode<=57:
					if seed_focus and fresh_key:digits=""
					if digits.length()<8:digits+=String.chr(ev.unicode)
				else:return
				fresh_key=false
				if seed_focus:seed_text=digits
				else:find_input=digits
			elif k==KEY_UP:modal_scroll-=1
			elif k==KEY_DOWN:modal_scroll+=1
			return
		if ev.echo:return
		held[k]=true
		if k==KEY_ESCAPE:
			if zen:zen=false;resized()
			elif is_player():toggle_take()
			elif sight or show_soil:sight=false;show_soil=false
			else:show_modal("help")
			return
		if is_player() and k in [KEY_SPACE,KEY_E,KEY_R,KEY_Q]:
			if act_queue.size()<3:act_queue.append({KEY_SPACE:S.JUMP,KEY_E:S.ASK,KEY_R:S.NO,KEY_Q:S.GIFT}[k])
			return
		if k>=KEY_1 and k<=KEY_5:
			apply_rate(k-KEY_1)
			return
		if k in [KEY_F1,KEY_H]:act("help")
		elif k==KEY_F2:
			zen=not zen
			resized()
		elif k==KEY_F5:
			update_slots()
			var free_slot=slots.slice(0,3).find({})
			if free_slot!=-1:write_slot(free_slot)
			else:show_modal("files")
		elif k==KEY_F11:
			var mode=DisplayServer.window_get_mode()
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED if mode==DisplayServer.WINDOW_MODE_FULLSCREEN else DisplayServer.WINDOW_MODE_FULLSCREEN)
		else:
			var shortcuts={KEY_SPACE:"pause",KEY_P:"pause",KEY_PERIOD:"step",KEY_TAB:"map",KEY_F:"focus",KEY_V:"sight",KEY_L:"soil",KEY_Z:"all",KEY_G:"stats",KEY_N:"new",KEY_B:"find",KEY_T:"take",KEY_LEFT:"prev_r",KEY_RIGHT:"next_r",KEY_M:"sound"}
			act(shortcuts.get(k,""))

func still_photo():
	var directory=ProjectSettings.globalize_path(storage+"photos")
	DirAccess.make_dir_recursive_absolute(directory)
	await RenderingServer.frame_post_draw
	var stamp=Time.get_datetime_string_from_system(false,false).replace(":","")
	var file="%s/谷地_%d_%s_%03d.png"%[directory,w.s.cfg.seed,stamp,Time.get_ticks_msec()%1000]
	var err=get_viewport().get_texture().get_image().save_png(file)
	note("已保存到存档目录下的 photos 相册" if err==OK else "截图失败 · "+error_string(err))

func verify_build():
	# Launchable package check, using only the private test directory.
	storage="user://_tests/"
	var folder=ProjectSettings.globalize_path(storage)
	DirAccess.make_dir_recursive_absolute(folder)
	await RenderingServer.frame_post_draw
	if DisplayServer.get_name()!="headless":
		get_viewport().get_texture().get_image().save_png(storage+"package.png")
	var ok=w.s.live.size()==200 and hotspots.size()>=15
	var live=w
	for i in 16:w.step()
	ok=ok and World.example_stock(365).get("members",[]).size()==24
	ok=ok and Experiments.data().get("stock100",[]).size()==6
	story_open()
	ok=ok and chapter==0 and who==202
	if ok:
		for i in 5:story_jump(i+1)
		ok=(who==260 and w.s.live[who].applied==1)
		story_exit()
		ok=ok and w==live and w.s.tick==16
	ok=ok and write_slot(5,true) and load_world(save_path(5)) and w.s.tick==16
	print("WANWU_PACKAGE ", "PASS" if ok else "FAIL", "  ",w.summary(),"  ",OS.get_executable_path(),"  Engine ",Engine.get_version_info().string)
	get_tree().quit(0 if ok else 1)
