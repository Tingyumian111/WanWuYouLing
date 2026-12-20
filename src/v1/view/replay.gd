extends "res://view/dialogs.gd"
## Checkpoints captured by tools/story.gd from the regular simulation.
## Opening the exhibit does not consume the original world's time or RNG.
const CUTS=[83,128,149,194,273,323]
const LENGTHS=[7.5,5.6,6.4,7.5,8.3,6.0]
const TITLES=["初生","尝试","再进食","孕育","传承","第一口"]
const HEADLINES=["初生的三条本能","一次偶然的尝试","从经验到习惯","留下两个孩子","出生时就有的本能","女儿的第一口"]
const STORY=[
	"第 2 代灵兔 #0202 出生了。它的三条先天规则里，一条与灵果有关的都没有。",
	"它在探索中咬了一颗大果，恢复了 51 点精神力，记下了第 1478 号规则。",
	"第二次吃到灵果，#0202 又恢复了 39 点精神力，也长成了成年兔。它更愿意再试一次了。",
	"#0202 与 #0038 配对。母兔投入 50 点、父兔投入 30 点精神力，开始孕育双仔。",
	"女儿 #0260 出生就会咬果子。自己还没吃上一口，它先给母亲和同胞各传了 8 点精神力。",
	"它用第 1478 号规则咬下大果，恢复了 69 点精神力。它还自己学会了「灵果 → 走近」。"]
var chapter=-1
var before_story={}
var playtime=0.0
var clip_finished=false
var movie=false

func story_layout():
	area=Rect2(0,TOP,left,H-TOP-162)
func story_open():
	if chapter>=0 or is_player():return
	before_story={"w":w,"center":center,"unit":unit,"who":who,"page":page,"scroll":scroll,
		"sight":sight,"soil":show_soil,"follow":follow,"paused":paused,"blend":blend,"time":time}
	sight=false
	show_soil=false
	zen=false
	follow=false
	picked=0
	msg=""
	story_jump(0)

func story_jump(i:int):
	var snapshot=World.new()
	var result=snapshot.restore("res://examples/trace_%d.wwyl"%CUTS[i])
	if result!=OK:
		note("无法读取实录 · "+error_string(result))
		story_exit()
		return
	var refresh_bg=w.s.cfg.seed!=snapshot.s.cfg.seed
	w=snapshot
	if refresh_bg:prepare_field()
	who=202 if i<4 else 260
	paused=false
	chapter=i
	playtime=0
	clip_finished=false
	story_layout()
	unit=27.5
	center=w.s.live[who].p
	blend=1
	follow_view(0)
	queue_redraw()
func story_exit():
	if before_story.is_empty():return
	var active=before_story
	var refresh_bg=w.s.cfg.seed!=active.w.s.cfg.seed
	w=active.w
	who=active.who
	center=active.center
	time=active.time
	blend=active.blend
	unit=active.unit
	page=active.page
	scroll=active.scroll
	follow=active.follow
	paused=active.paused
	sight=active.sight
	show_soil=active.soil
	chapter=-1
	before_story={}
	if refresh_bg:prepare_field()
	layout()
	follow_view(0.0)
	queue_redraw()

func story_frame(delta:float):
	if not paused:
		time+=delta
		playtime+=delta
		if playtime>=LENGTHS[chapter]:
			if chapter==5:
				paused=true
				clip_finished=true
			else:
				var over=playtime-LENGTHS[chapter]
				var old_center=center
				var old_unit=unit
				story_jump(chapter+1)
				center=old_center
				unit=old_unit
				playtime=over
		if chapter==5 and playtime>=3.0:
			var final_time=CUTS[5]+clampf((playtime-3.0)*5,0,15)
			while w.s.tick<ceili(final_time):w.step()
			blend=1.0 if final_time==floorf(final_time) else fmod(final_time,1.0)
		if chapter>=0 and chapter<5:
			var t=clampf((playtime-.55)/(LENGTHS[chapter]-.70),0,1)
			var u=lerpf(CUTS[chapter],CUTS[chapter+1]-1,t)
			while w.s.tick<ceili(u):w.step()
			blend=1.0 if u==floorf(u) else fmod(u,1.0)
	if chapter>=0:
		var zoom_target=[29.5,31.5,28.5,25.0,31.5,34.0][chapter]
		unit=lerpf(unit,zoom_target,1-exp(-delta*1.75))
		var target=spot(w.s.live[who])
		center=center.lerp(target,1-exp(-delta*4))
		follow_view(0)
	queue_redraw()
func story_action(k:String):
	match k:
		"end":story_exit()
		"toggle":
			if clip_finished:story_jump(0)
			else:paused=not paused
		"prev":story_jump(maxi(0,chapter-1))
		"next":story_jump(mini(5,chapter+1))
		_:
			if k.begins_with("scene"):story_jump(int(k.substr(5)))
func story_paint():
	var r=w.s.live[who]
	kin_overlays(r)
	var sub=S.stamp(w.s.tick)
	rect(0,0,W,TOP,NIGHT)
	pic(art.crest,Vector2(39,37),Vector2(48,48))
	txt("万物有灵",73,37,26,Color("fff8df"),serif)
	line(205,22,205,54,Color("39605a"))
	txt("传承实录",231,37,20,MINT,bold)
	txt("一条规则的两代旅程",345,37,19,PAPER)
	txt("种子 73129    ·    "+sub,W-225,37,16,PALE,font,2)
	if not movie:btn(W-182,17,158,41,"end","返回原世界","back",3,"Esc")
	else:txt("灵兔生态实验",W-28,37,16,MINT,bold,2)
	rect(left,TOP,right,H-TOP,PAPER)
	var x=left+24
	var y=TOP+31.0
	var bw=right-48
	tag("自然演化",x,y)
	txt("无人工接管",W-25,y,14,MUTED,font,2)
	var spot2=Vector2(left+right*.5,y+93)
	draw_circle(spot2,67,Color("dee9d3"),true,-1,true)
	shadowed(spot2+Vector2(0,45),84,17)
	illustration(spot2+Vector2(0,46),1.05,Vector2(.2,.9),0,0,0,0,0,time*2)
	pic(art.flowers[10],spot2+Vector2(-39,35),Vector2.ONE*32)
	pic(art.flowers[3],spot2+Vector2(38,39),Vector2.ONE*40)
	txt("灵兔 "+S.num(who),spot2.x,y+191,24,INK,bold,1)
	txt("第 %d 代   /   %s   /   %s"%[r.gen,S.SEX[r.sex],S.stage(r)],spot2.x,y+227,15,MUTED,font,1)
	y+=255
	meter("精神力","leaf",r.mp,r.max_mp,x,y,bw,Color("389784"))
	y+=67
	txt("先天规则",x,y+6,15,MUTED,bold)
	txt("%d 条"%r.genes.size(),x+bw,y+6,16,TEAL,bold,2)
	y+=31
	for i in 4:
		if i>=r.genes.size():break
		var rule=r.genes[i]
		var chosen=rule.locus==1478
		rect(x,y+i*40,bw,34,Color("c6eac7") if chosen else GHOST,7)
		txt(S.SOURCE[rule.src],x+11,y+i*40+17,13,TEAL if chosen else MUTED)
		txt(S.caption(rule),x+63,y+i*40+17,15,INK,bold)
	y+=173
	var row=r.rules.filter(func(h):return h.locus==1478)
	rect(x,y,bw,128,Color("1d4942"),12)
	txt("规则 1478",x+16,y+27,15,MINT,bold)
	txt("灵果 → 撕咬" if row else "尚未形成",x+16,y+61,22,PAPER,bold)
	if not row:txt("当前还没有灵果经验",x+16,y+100,15,PALE)
	else:
		txt("源自 #0202   /   本兔正反馈 %d 次"%row[0].wins,x+16,y+99,14,Color("ffdea1"))
	y+=153
	txt("当前决策",x,y,14,MUTED)
	txt(r.reason,x+bw,y,14,TEAL,bold,2,bw-81)
	y+=35
	txt("进食次数",x,y,14,MUTED)
	txt(r.eaten,x+bw,y,15,INK,bold,2)
	y+=35
	if chapter==5:
		rect(x,y-15,bw,31,Color("fae5b4"),7)
		txt("自学",x+11,y,14,INK,bold)
		txt("灵果 → 走近",x+bw-12,y,15,INK,bold,2)
	else:
		txt("血缘关系",x,y,14,MUTED)
		txt("母亲  "+S.num(r.mom)+"   父亲  "+S.num(r.dad),x+bw,y,15,INK,bold,2)
	y=H-162
	rect(0,y,left,162,NIGHT)
	var sw=(left-58)/6
	for i in 6:
		var bx=29+i*sw
		var u=1.0 if i<chapter else (clampf(playtime/LENGTHS[chapter],0,1) if i==chapter else 0.0)
		rect(bx,y+15,sw-7,4,Color("41625b"),2)
		rect(bx,y+15,(sw-7)*u,4,MINT,2)
		txt("%02d    %s"%[i+1,TITLES[i]],bx,y+39,14,SUN if i==chapter else PALE,bold)
		if not movie:hot(Rect2(bx,y,sw,55),"scene%d"%i,"跳到这一段")
	txt(HEADLINES[chapter],28,y+82,28,PAPER,bold)
	txt(STORY[chapter],28,y+125,20,Color("d2e8d8"),font,0,left-48)
	if not movie:
		btn(left-174,y+62,40,36,"prev","","back",1,"上段    ←")
		btn(left-124,y+62,40,36,"toggle","","switch" if clip_finished else ("play" if paused else "pause"),3,"暂停 / 继续    空格")
		btn(left-74,y+62,40,36,"next","","next",1,"下段    →")

func kin_overlays(protagonist):
	var rels={}
	match chapter:
		3:rels={38:"父亲"}
		4:rels={202:"母亲",261:"同胞"}
		_:return
	var p=screen(spot(protagonist))
	var reserved=[Rect2(p-Vector2(52,std_offset(protagonist)+49),Vector2(104,std_offset(protagonist)+56))]
	for id in rels:
		var r=w.s.live.get(id,{})
		if r.is_empty():continue
		var q=screen(spot(r))
		if not area.grow(-35).has_point(q):continue
		var aim=q+Vector2(0,19+r.size*unit*.32)
		var box=Rect2(aim-Vector2(48,13),Vector2(96,26))
		if area.encloses(box) and not reserved.any(func(a):return a.intersects(box)):
			reserved.append(box)
			rect(box.position.x,box.position.y,box.size.x,box.size.y,Color("153d37de"),7)
			txt(rels[id]+" "+S.num(id),aim.x,aim.y,14,PAPER,bold,1)
		if chapter==4:
			var when=279 if id==202 else 292
			var u=(w.s.tick-when+blend-1)/6.0
			if u<0 or u>1:continue
			var offset=Vector2(0,unit*1.25)
			var src=p-offset
			var dst=q-offset
			for i in 4:
				var v=clampf(u-i*.047,0,1)
				var a=src.lerp(dst,v)-Vector2(0,sin(v*PI)*46.0)
				pic(art.light,a,Vector2.ONE*(39-i*5),Color("f8ffa6"))
				draw_circle(a,5.2-i,Color("fffbc0"),true,-1,true)
