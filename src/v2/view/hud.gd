extends "res://view/palette.gd"

func toolbar():
	rect(0,0,W,TOP,NIGHT)
	pic(art.crest,Vector2(39,37),Vector2(48,48))
	txt("万物有灵",73,37,26,Color("fff8df"),serif)
	line(204,22,204,54,Color("39605a"))
	icon("sun",235,37,22,SUN)
	txt(S.date(w.s.tick),254,37,18,PAPER,bold)
	var meter=w.s.tick%S.DAY
	var fraction=float(meter)/S.DAY
	rect(348,32,60,9,Color("335452"),4)
	rect(348,32,maxf(9,60*fraction),9,SUN,4)
	hot(Rect2(218,13,190,51),"stats","日内进度 · 1 日为 24 模拟秒")
	var x=436.0
	var cols=["hare","tree","fruit"]
	for i in 3:
		icon(cols[i],x,37,22,[MINT,Color("b9d886"),SUN][i])
		txt([w.s.live.size(),w.s.woods,w.s.food.size()][i],x+18,38,19,PAPER,bold)
		hot(Rect2(x-16,16,82,40),"stats",["存活灵兔","灵树与幼苗","地面灵果"][i]+" · 查看种群统计")
		x+=82
	var shift=(W-1440)*.53
	x=712+shift
	btn(x-51,17,42,41,"pause","","play" if paused else "pause",3 if paused else 1,"暂停 / 继续    空格")
	rect(x,17,261,41,Color("0c2526"),10)
	for i in RATES.size():
		var a=x+4+i*51
		var inside=hot(Rect2(a,20,48,35),"rate%d"%i,"目标速度 %d× · 受模拟性能限制"%RATES[i])
		if i==speed_index:rect(a,21,48,33,MINT,7)
		elif inside:rect(a,21,48,33,PINE,7)
		txt("%d×"%RATES[i],a+24,37.5,16,NIGHT if i==speed_index else Color("cce3d5"),bold,1)
	btn(x+269,18,38,40,"step","","step",5,"暂停并前进一帧    .")
	btn(W-363,17,39,41,"help","","book",5,"实验说明与快捷键    H")
	btn(W-318,17,39,41,"sound","","audio" if audio_on else "mute",5,"环境音与事件提示    M")
	btn(W-270,17,40,41,"stats","","chart",5,"种群统计与里程碑    G")
	btn(W-213,17,87,41,"files","存档","save",1,"保存、读取或复制世界    F5")
	btn(W-117,17,99,41,"new","新世界","new",3,"种子、数量与实验设置    N")

func atlas():
	if is_player() or zen:return
	var x=area.position.x+22
	var y=area.position.y+19
	var width=125 if not w.s.assisted and not w.s.has("stock") else 162
	rect(x,y,width,34,Color("102e2cdb"),8)
	draw_circle(Vector2(x+16,y+17),3.6,MINT if not w.s.assisted else SUN)
	txt(("干预  " if w.s.assisted else ("迁入  " if w.s.has("stock") else "种子  "))+str(w.s.cfg.seed),x+27,y+17,14,PAPER,bold)
	hot(Rect2(x,y,width,34),"new","当前世界种子 · 点击设置")
	btn(x+width+9,y,163,34,"lab",mode_name(w.s.cfg),"brain",7,"查看本轮训练与对照说明",15)
	
	btn(x+width+181,y,121,34,"probe","记忆实验","play",7,"让两只灵兔看到相反方向的果子，再比较选择")
	var bx=left-60
	btn(bx,y,40,41,"focus","","focus",3 if follow else 7,"跟随选中的灵兔    F")
	btn(bx,y+49,40,41,"sight","","eye",3 if sight else 7,"显示视野、目标与声音    V")
	btn(bx,y+98,40,41,"soil","","leaf",3 if show_soil else 7,"灵气分布 · 青色富集，褐色稀薄    L")
	btn(bx,y+147,40,41,"map","","map",3 if small_map else 7,"谷地图    Tab")
	btn(bx,area.end.y-155,40,40,"zoom+","","plus",7,"放大    滚轮向上")
	btn(bx,area.end.y-109,40,40,"zoom-","","minus",7,"缩小    滚轮向下")
	btn(bx,area.end.y-63,40,40,"all","","search",7,"总览全谷 / 回到灵兔    Z")
	if small_map:
		var b=minimap
		var vx=b.position.x
		var vy=b.position.y
		rect(vx-5,vy-5,b.size.x+10,b.size.y+10,Color("112c2bec"),10,Color("92b490"))
		var sc=b.size.x/S.SIDE
		for i in w.s.soil.size():
			var base=b.position+Vector2(i%12,i/12)*b.size/12
			var col=Color("315644").lerp(Color("6a9161"),w.s.soil[i].rate*.47)
			draw_rect(Rect2(base,b.size/12+Vector2(.2,.2)),col)
		for o in w.s.fixed.values():
			if o.kind==S.TRUNK:draw_circle(b.position+o.p*sc,2.2,Color("244d3c"))
		for r in w.s.live.values():
			draw_circle(b.position+r.p*sc,1.28,Color("ecf7ce"),true,-1,true)
		if w.s.live.has(who):
			draw_circle(b.position+w.s.live[who].p*sc,3.5,Color("ffc768"))
		var cam=Rect2(b.position+realpos(area.position)*sc,area.size*sc/unit).intersection(b)
		draw_rect(cam,Color("ffffff11"))
		draw_rect(cam,Color("ffe2a4"),false,1.55)
		hot(b,"map_go","按住或点击小地图移动镜头")
	var x0=194 if small_map else 22
	var width0=276
	if speed_index>0 and not paused:
		rect(x0,area.end.y-55,132,32,Color("102e2cd8"),7)
		txt("实速  %.1f×"%actual,x0+12,area.end.y-39,14,PAPER,bold)
	elif paused:
		rect(x0,area.end.y-55,width0,32,Color("102e2cd8"),7)
		txt("已暂停    空格继续   ·   滚轮缩放",x0+14,area.end.y-39,14,PAPER,bold)

func markers():
	if zen:return
	var viewport=area.grow(-20)
	for r in w.s.live.values():
		if not shown(r.id):continue
		var p=screen(spot(r))
		if not viewport.has_point(p):continue
		var top=p.y-std_offset(r)
		var flag=who==r.id or r.id==picked
		if flag:
			var label=S.num(r.id)
			var bw=74
			var y=maxf(area.position.y+6,top-38)
			var fg=SUN if r.id==who else PAPER
			rect(p.x-bw*.5,y,bw,26,Color("133631ee"),7,fg)
			txt(label,p.x,y+13,14,fg,bold,1)
			draw_colored_polygon(PackedVector2Array([Vector2(p.x-5,y+26),Vector2(p.x+5,y+26),Vector2(p.x,y+31)]),fg)
		var gap=(w.s.tick-r.flash)
		if gap>=0 and gap<7 and unit>6 and not r.fx.is_empty():
			var x=p.x+15
			var y=top+11-gap*3
			txt(r.fx,x+1,y+1,16,Color("245336"),bold)
			txt(r.fx,x,y,16,Color("fff8be"),bold)
func std_offset(r)->float:
	return maxf(unit*(r.size*3.65+.81*jump_z(r)),8.0)

func dock():
	var y=H-BOTTOM
	rect(0,y,left,BOTTOM,NIGHT)
	var quarter=left*.38
	var middle=left*.655
	icon("chart",34,y+31,20,MINT)
	txt("种群走势",52,y+30,16,PAPER,bold)
	txt("近 %d 日"%maxi(1,ceili(w.s.samples.size()/24.0)),quarter-24,y+30,13,PALE,font,2)
	spark(w.s.samples,1,Rect2(26,y+63,quarter-55,59),MINT,true)
	hot(Rect2(0,y,quarter,BOTTOM),"stats","点击打开完整统计    G")
	line(quarter,y+23,quarter,y+BOTTOM-23,Color("345553"))
	var cols=[["累计出生",w.s.count.born],["累计死亡",w.s.count.dead],["最高世代",w.s.max_gen],["成功配对",w.s.count.mates]]
	for i in 4:
		var x=quarter+26+(i%2)*(middle-quarter-25)*.5
		var yy=y+26+(i/2)*60
		txt(cols[i][0],x,yy,13,PALE)
		txt(cols[i][1],x,yy+26,22,[MINT,PAPER,SUN,PAPER][i],bold)
	hot(Rect2(quarter,y,middle-quarter,BOTTOM),"stats","点击展开种群数据")
	line(middle,y+20,middle,y+BOTTOM-20,Color("345553"))
	icon("list",middle+32,y+29,19,SUN)
	txt("谷中纪事",middle+49,y+28,16,PAPER,bold)
	txt("查看全部",left-39,y+28,13,PALE,font,2)
	icon("next",left-25,y+29,13,PALE)
	hot(Rect2(middle,y,left-middle,48),"events","事件列表与首次记录")
	for i in mini(3,w.s.events.size()):
		var ev=w.s.events[i]
		var yy=y+59+i*28
		if hot(Rect2(middle+12,yy-13,left-middle-24,26),"pick%d"%ev[2],"查看相关个体"):rect(middle+12,yy-13,left-middle-24,26,PINE,6)
		draw_circle(Vector2(middle+28,yy),3.5,[PALE,MINT,SUN,Color("f78f6f")][ev[3]])
		txt("%d日"%(1+ev[0]/S.DAY),middle+42,yy,13,PALE)
		txt(ev[1],middle+99,yy,14,Color("e6edde"),font,0,left-middle-116)

func inspector():
	rect(left,TOP,right,H-TOP,PAPER)
	var r=w.find(who)
	var x=left+23
	var y=TOP+24.0
	var bw=right-46
	if r.is_empty():
		if w.s.family.has(who):
			var kin=w.s.family[who]
			txt("家族记录   "+S.num(who),x,y+14,19,INK,bold)
			txt("久远世代仅保留亲缘和生卒信息",x,y+52,15,MUTED)
			family(kin,y+90,true)
		else:
			txt("观察灵兔",x,y+14,21,INK,bold)
			txt("点击地图中的灵兔，查看它的一生。",x,y+56,15,MUTED)
		btn(x,H-68,bw,42,"next_r","选择存活个体","next",2)
		return
	txt("个体观察",x,y+4,15,MUTED,bold)
	btn(W-151,TOP+11,33,32,"mark","","flag",6 if who in w.s.marked else 0,"关注这只灵兔，保留详细档案")
	btn(W-102,TOP+11,33,32,"prev_r","","back",0,"上一只灵兔    ←")
	btn(W-61,TOP+11,33,32,"next_r","","next",0,"下一只灵兔    →")
	var avatar=Vector2(x+43,y+79)
	draw_circle(avatar,43,Color("dee9d3"),true,-1,true)
	draw_arc(avatar,44,0,TAU,64,Color("c9d7be"),1.4,true)
	shadowed(avatar+Vector2(0,32),55,12,Color(1,1,1,.45))
	pic(art.flowers[1],avatar+Vector2(21,22),Vector2.ONE*26)
	illustration(avatar+Vector2(0,32),.765,Vector2(.2,.9),int(r.red)+2*int(r.old),0,0,0,0,time*2.2)
	pic(art.flowers[10],avatar+Vector2(-26,26),Vector2.ONE*19)
	txt("灵兔 "+S.num(r.id),x+101,y+59,21,INK,bold)
	if hot(Rect2(x+96,y+39,bw-90,44),"find","查找编号 / 已关注    B"):line(x+101,y+76,x+225,y+76,TEAL)
	var sex=Color("597fb3") if r.sex else Color("bc6257")
	icon("male" if r.sex else "female",x+259,y+59,19,sex)
	var width0=tag("第 %d 代"%r.gen,x+101,y+98)
	tag(S.stage(r),x+109+width0,y+98,MUTED,Color("e5e5d9"))
	y+=137
	for i in 4:
		var tw=right/4
		var px=left+i*tw
		var inside=hot(Rect2(px,y,tw,43),"tab%d"%i)
		txt(TABS[i],px+tw*.5,y+20,16,TEAL if i==page or inside else MUTED,bold if i==page else font,1)
		if i==page:rect(px+tw*.5-22,y+39,44,4,TEAL,2)
	line(left,y+43,W,y+43)
	y+=64
	match page:
		0:attributes(r,x,y,bw)
		1:brain_page(r,x,y,bw)
		2:log_page(r,x,y,bw)
		3:family(w.s.family[r.id],y)
	if is_player():
		btn(x,H-68,bw,44,"take","交回大脑   ·   T","hand",2)
	elif r.dead:
		btn(x,H-68,bw,44,"next_r","寻找存活个体","focus",2)
	else:
		btn(x,H-68,bw,44,"take","接管灵兔   ·   T","hand",2,"自动保存干预前的世界，按 T 返回观察")

func meter(label:String,ic:String,v:float,cap:float,x:float,y:float,bw:float,tone:Color):
	icon(ic,x+9,y+11,18,tone)
	txt(label,x+26,y+11,15,INK,bold)
	txt(str(roundi(v))+" / "+str(roundi(cap)),x+bw,y+11,15,INK,bold,2)
	rect(x,y+32,bw,9,Color("e3e2d5"),5)
	if cap>0:rect(x,y+32,bw*clampf(v/cap,0,1),9,tone,5)
func attributes(r,x,y,bw):
	meter("血量","life",r.hp,r.max_hp,x,y,bw,Color("de6e52"))
	meter("精神力","leaf",r.mp,r.max_mp,x,y+58,bw,Color("389784"))
	y+=121
	line(x,y,x+bw,y)
	y+=24
	var values=[
		["力量","%.1f"%r.power],["步速","%.1f m/s"%r.speed],
		["年龄","%.1f 日"%S.age(r,r.dead if r.dead else w.s.tick)],["成长","%d%%"%roundi(r.growth*100)],
		["进食","%d 次"%r.eaten],["子女","%d 只"%r.child_count]]
	for i in values.size():
		var a=x+(bw*.5+9)*(i%2)
		var b=y+33*(i/2)
		txt(values[i][0],a,b,15,MUTED)
		txt(values[i][1],a+bw*.5-9,b,15,INK,bold,2)
	y+=97
	var active=not bool(r.dead)
	rect(x,y,bw,105,Color("e2ecdc"),11)
	icon("brain",x+24,y+22,18,TEAL)
	txt("当前决策" if active else "生命记录",x+42,y+22,14,TEAL,bold)
	var action=r.reason if active else r.why+"死亡"
	if active and r.blocked:action+="  /  受阻"
	txt(action,x+16,y+51,18,INK,bold,0,bw-28)
	txt("%d 次自主决策"%r.choices if active else S.stamp(r.dead)+"  享年 %.1f 日"%S.age(r,r.dead),x+16,y+81,14,MUTED,font,0,bw-28)
	hot(Rect2(x,y,bw,105),"tab1","查看实际选择概率与感知")
	y+=130
	txt("视距",x,y,14,MUTED)
	txt("20 米",x+bw*.5-10,y,15,INK,bold,2)
	txt("听觉",x+bw*.5+11,y,14,MUTED)
	txt("16 米",x+bw,y,15,INK,bold,2)
	y+=32
	txt("繁育状态",x,y,14,MUTED)
	var hint="尚未成年" if r.growth<1 else ("可以繁育" if S.ready(r,w.s.tick) else ("孕育 %d 只"%r.preg.size() if r.preg else "休养中"))
	if r.request!=0:hint="收到邀约"
	if r.dead:hint="已故"
	txt(hint,x+bw,y,15,TEAL if r.request else INK,bold,2)
	y+=22
	if is_player():
		txt("WASD 移动  ·  Shift 跑  ·  空格跳",x,y+13,14,INK,bold)
		txt("左键咬  ·  E 求偶 / 接受  ·  R 拒绝",x,y+39,14,TEAL,bold)
	else:
		btn(x,y+4,bw,38,"genes","查看身体与遗传特征","list",0)
		if H-68-y>90:txt("点击地图选兔  ·  按 F 跟随",x+bw/2,y+65,13,MUTED,font,1)

func footnote(label:String,n:int,take:int,x,bw):
	txt(label,x,H-98,13,MUTED)
	if n>take:
		btn(x+bw-69,H-114,30,30,"up","","fold",0)
		btn(x+bw-32,H-114,30,30,"down","","down",0)
		txt("%s/%s"%[scroll+1,n],x+bw-78,H-98,13,TEAL,bold,2)
func log_page(r,x,y,bw):
	txt("最近经历",x,y+8,17,INK,bold)
	txt("保留最近 36 条",x+bw,y+8,13,MUTED,null,2)
	var take=int((H-155-y)/51)
	scroll=clampi(scroll,0,maxi(0,r.journal.size()-take))
	y+=36
	for i in range(scroll,mini(scroll+take,r.journal.size())):
		var ev=r.journal[-i-1]
		var c=TINTS[ev[2]]
		if i<mini(scroll+take,r.journal.size())-1:line(x+6,y+8,x+6,y+59,LINE,2)
		draw_circle(Vector2(x+6,y+8),4,c,true,-1,true)
		txt(S.stamp(ev[0]),x+21,y+8,13,MUTED)
		txt(ev[1],x+21,y+27,15,c,bold,0,bw-21)
		y+=51
	footnote("最新事件排在上面",r.journal.size(),take,x,bw)
func kin_card(id:int,box:Rect2,title:String):
	var kin=w.s.family.get(id,{})
	var over=false
	if kin:over=hot(box,"pick%d"%id,"查看 "+S.num(id))
	rect(box.position.x,box.position.y,box.size.x,box.size.y,Color("d7ebd8") if over else GHOST,8)
	var x=box.position.x+10
	txt(title,x,box.position.y+16,13,MUTED)
	if kin:
		txt(S.num(id),x,box.position.y+41,16,TEAL,bold)
		txt("已故" if kin.dead else "存活",box.end.x-11,box.position.y+41,13,MUTED if kin.dead else TEAL,font,2)
	else:txt("—",x,box.position.y+41,16,MUTED)
func family(kin,y,archived=false):
	var x=left+23
	var bw=right-46
	var mid=left+right/2.0
	kin_card(kin.mom,Rect2(x,y,bw*.5-6,60),"母亲")
	kin_card(kin.dad,Rect2(mid+6,y,bw*.5-6,60),"父亲")
	y+=60
	line(mid-bw*.25,y,mid-bw*.25,y+13,MUTED)
	line(mid+bw*.25,y,mid+bw*.25,y+13,MUTED)
	line(mid-bw*.25,y+13,mid+bw*.25,y+13,MUTED)
	line(mid,y+13,mid,y+26,MUTED)
	y+=26
	rect(x,y,bw,67,TEAL,10)
	txt(S.num(kin.id)+"   ·   第 %d 代"%kin.gen,x+16,y+20,17,PAPER,bold)
	txt("出生  "+(S.stamp(kin.born) if kin.born>=0 else "初代")+"     "+("卒于 "+S.stamp(kin.dead) if kin.dead else "存活"),x+16,y+45,13,Color("d0eddb"))
	y+=93
	txt("直接后代   %d"%kin.kids.size(),x,y,16,INK,bold)
	txt("可点击追踪",x+bw,y,13,MUTED,null,2)
	y+=22
	var n=kin.kids.size()
	var take=maxi(2,int((H-130-y)/68)*2)
	if archived:take=mini(take,12)
	scroll=clampi(scroll,0,maxi(0,n-take))
	for i in range(scroll,mini(scroll+take,n)):
		var child=kin.kids[i]
		var k=w.s.family[child]
		kin_card(child,Rect2(x+(i-scroll)%2*(bw*.5+6),y+(i-scroll)/2*68,bw*.5-6,60),S.SEX[k.sex]+"  ·  第%d代"%k.gen)
	if n==0:txt("还没有出生的子女",x,y+18,14,MUTED)
	footnote("本支系 · 按出生时间排列",n,take,x,bw)

func nature_hint():
	if not area.has_point(scene_mouse) or unit<5 or tooltip or picked:return
	var p=realpos(scene_mouse)
	var best=INF
	var found={}
	for item in w.field.nearby(w.field.fruits,p):
		if not shown(item.id):continue
		var d=(item.p-Vector2(0,.48)).distance_squared_to(p)
		if d<best and d<1.05:
			found=item
			best=d
	if found:
		tooltip="大灵果  ·  最多恢复 90 点精神力" if found.big else "小灵果  ·  最多恢复 45 点精神力"
		return
	for item in w.field.nearby(w.field.solid,p):
		if not shown(item.id):continue
		var tree=item.kind==S.TRUNK
		var scale0=clampf(float(w.s.tick-item.born)/(3*S.DAY),.30,1.0) if tree else 1.0
		var bound=4.4*scale0 if tree else item.rad
		var middle=item.p-Vector2(0,bound*(1.10 if tree else .55))
		var d=middle.distance_squared_to(p)/(bound*bound)
		if d>1.1 or d>=best:continue
		best=d
		found=item
	if not found:return
	if found.kind==S.TRUNK:
		var age=1.0*(w.s.tick-found.born)/S.DAY
		var stage="幼苗" if age<3 else "灵树"
		tooltip=stage+"  ·  树龄 %.1f 日   /   蓄灵 %d   /   下次 "%[age,roundi(found.sap)]+("一颗大果" if found.big else "两颗小果")
	else:
		tooltip="岩石  ·  高 %.2f m"%found.high
		if w.s.live.has(who):
			tooltip+="   /   所选灵兔起跳上限 %.2f m"%S.jump_cap(w.s.live[who])
func pilot_hints():
	var r=w.s.live[w.s.control]
	var x=22
	var y=TOP+18
	var hint="接管中   ·   按 T 交回大脑"
	if r.request and r.until>=w.s.tick:hint=S.num(r.request)+" 邀约   ·   E 接受    R 拒绝"
	elif paused:hint="已暂停   ·   按 P 继续"
	rect(x,y,text_width(hint,16,bold)+36,38,Color("163b34ed"),8)
	txt(hint,x+18,y+19,16,SUN,bold)
	var a=screen(spot(r))
	var facing=r.face.angle()
	var rad=(S.reach(r)+.34)*unit
	draw_arc(a,rad,facing-1.11,facing+1.11,38,Color("ffefa4bb") if w.s.tick-r.jaw>=6 else Color("f3f6d956"),2.0,true)
	var tip=Vector2.from_angle(facing)
	draw_line(a+tip*(rad+3),a+tip*(rad+9),SUN,2.7,true)

const Neural=preload("res://sim/brain.gd")
static func mode_name(cfg:Dictionary)->String:
	if cfg.ordinary:return "常规训练 · 记忆"
	if cfg.delay:return "左右遮挡 · 记忆"
	return "随机初始网络" if not cfg.trained else ("综合训练 · 记忆" if cfg.memory else "每步清空记忆")

static func probability(p:float)->String:
	if p>0 and p<.001:return "<0.1%"
	return "%.1f%%"%(100*p)

func ranked(d:Dictionary)->Array:
	var ids=[]
	for i in Neural.A:
		if d.p[i]>0:ids.append(i)
	ids.sort_custom(func(a,b):return d.p[a]>d.p[b])
	return ids

func memory_strip(r,x,y,bw):
	for j in Neural.H:
		var h:float=r.mem[j]
		var c=Color("e7e6d9").lerp(Color("12856b") if h>=0 else Color("be7844"),absf(h))
		var stride=(bw+4)/Neural.H
		rect(x+j*stride,y,stride-4,19,c,4)
		hot(Rect2(x+j*stride,y,stride-4,19),"lab","GRU 分量 %02d    %+.3f"%[j+1,h])

func brain_page(r,x,y,bw):
	var d:Dictionary=r.decision
	if d.is_empty() or r.dead or is_player():
		txt("已停止决策" if r.dead else ("人工接管中" if is_player() else "等待首次观察"),x,y+12,17,INK,bold)
		if r.dead:btn(x,y+49,bw,42,"tab2","查看最后的经历","list",0)
		return
	var a:int=d.choice
	rect(x,y,bw,77,PINE,12)
	txt("本次选择",x+16,y+21,13,MINT,bold)
	txt(S.clock(r.thought)+"  ·  第 %d 次"%r.choices,x+bw-14,y+21,13,PALE,font,2)
	txt(Neural.name_of(a),x+16,y+51,19,PAPER,bold,0,bw-91)
	txt(probability(d.p[a]),x+bw-14,y+51,17,SUN,bold,2)
	hot(Rect2(x,y,bw,77),"lab","查看这次决策的输入和概率")
	y+=103
	txt("行动概率",x,y,15,INK,bold)
	txt("最高三项",x+bw,y,13,MUTED,font,2)
	var ids=ranked(d)
	for j in mini(3,ids.size()):
		var i:int=ids[j]
		var sy=y+34+j*31
		txt(Neural.name_of(i),x,sy,14,TEAL if i==a else INK,bold if a==i else font,0,121)
		var width=bw-191
		rect(x+123,sy-4,width,8,Color("e2e3d7"),4)
		rect(x+123,sy-4,maxf(2,width*d.p[i]),8,TEAL if a==i else Color("85b49b"),4)
		txt(probability(d.p[i]),x+bw,sy,14,INK,font,2)
	y+=126
	line(x,y,x+bw,y)
	y+=26
	txt("上次感知",x,y,15,INK,bold)
	txt("最近距离  /  米",x+bw,y,13,MUTED,font,2)
	for j in 4:
		var i=[0,2,6,7][j]
		var q=d.slots[i]
		var px=x+j%2*(bw+10)*.5
		var py=y+19+(j/2)*42
		rect(px,py,(bw-10)*.5,35,Color("e9ebde"),7)
		txt(["灵果","异性","岩石","声源"][j],px+10,py+17,14,MUTED)
		txt(("约 " if i==7 else "")+"%.1f"%q.d if q!=null else "—",px+(bw-10)*.5-10,py+17,14,TEAL if q!=null else MUTED,bold,2)
	y+=129
	txt("短期记忆",x,y,15,INK,bold)
	txt("12 维 GRU" if w.s.cfg.memory else "不跨步保留",x+bw,y,13,MUTED,font,2)
	memory_strip(r,x,y+21,bw)
	btn(x,y+60,bw,40,"lab","查看感知与记忆对照","brain",0)
