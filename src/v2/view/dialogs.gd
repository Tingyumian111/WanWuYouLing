extends "res://view/hud.gd"
const PAGES=["生态总览","个体观察","手动接管","网络与遗传"]
const SLOT_NAMES=["存档一","存档二","存档三","接管前","换图前","退出前"]
const DATASETS=["存活灵兔","地面灵果","灵树数量","累计出生","累计死亡","最高世代","进食个体","平均精神"]
const HELP=[
	[["观察一座会变化的山谷","蓝白灵兔拥有独立的短期记忆。它们可以探索、进食、求偶，也可能灭绝。\n每个模拟日是 24 秒。左上角的网络按钮可查看一次具体决策。"],
	["时间与地图","空格暂停或继续，数字 1 – 5 调速，句号逐帧。倍速是上限，左下角显示实速。\n滚轮缩放，拖动地图平移，点击小地图定位。Z 总览，Tab 切换小地图。"],
	["不同的视角","L 查看灵气，青色更充足。G 展开统计，F5 在第一个空位存档。\nF2 隐藏界面，F8 截图存入相册。M 开关声音，Esc 退出当前页面。"],
	["树和果实","灵树吸收天地灵气。小果恢复 45 点，大果 90 点。少量果核可在有空间的地方\n发芽，落果也有机会扎根。地面上带亮星的大果可以直接食用。"]],
	[["找到一只灵兔","点击灵兔或左右方向键切换个体。F 跟随，V 显示视野轮廓和最后的目标。\n暂停时可见九条地形测距线。点旗帜保留档案，按 B 查找编号。"],
	["身体的变化","白毛变红代表血量不超过三成，蓝色耳尾变灰紫表示进入老年。\n幼兔从成年属性的六成起步，进食才能长大。暮年精神上限下降。"],
	["感知、行动和经历","身体负责转向、碰撞、起跳和落地。大脑只能根据能看到、听到的信息做选择。\n侧栏可看决策、最近 36 条经历和亲缘关系。滚轮翻阅，点击成员继续追溯。"],
	["查看大脑","大脑页列出各项动作的采样概率，兔子有可能选中低概率动作。\n点开记忆对照，查看同一时刻清空上一拍记忆后的变化。"]],
	[["接管与归还","选中一只存活的灵兔，按 T。接管前自动保存，干预将永久标记在当前世界。\nT 或 Esc 归还控制，原来的自动存档可在「接管前」读取。"],
	["移动与进食","WASD 移动，Shift 奔跑，空格跳跃。静止或行走只有缓慢的基础代谢。\n鼠标指向目标，近距离按左键撕咬。咬到果实才能进食，也可能误伤同类。"],
	["互动","E 求偶或接受邀请，R 拒绝。操作雌兔时，按住 Shift 再按 E 选择双仔。\n成年、健康、精神充足并结束休养的双方才能配对。幼兔要自己寻找灵果。"],
	["同一副身体","操作期间可以看到的生物和物品受同样的视野遮挡限制。按 P 暂停。\n交回控制时继续使用接管前的记忆。干预期间不更新网络。"]],
	[["共享网络与个体记忆","同一世界的灵兔共用一组固定权重。它们的身体状态和短期记忆各自独立。\n幼兔出生时记忆为空。身体能力受种族、年龄和成长限制。"],
	["自主配对","一方邀请、另一方接受后才能孕育。雌兔选择胎数，消耗 50 点精神，雄兔消耗 30。\n孕育约 0.55 日后产下一只或两只幼兔，分配 60 点精神力。"],
	["遗传与变异","双方只传递行动倾向，即每个动作概率计算前的偏置。子代逐项继承，可发生变异。\n没有繁殖的灵兔不会留下后代。模型训练与谷中世代更替分开进行。"],
	["如何做对照","按 N 保持种子和地形设置不变，切换网络或逐步清空记忆。\nG 查看种群数据。地图上的圆形视野是示意，实际输入见「感知与记忆对照」。"]]]
var draft={}
var seed_text=""
var seed_focus=false
var fresh_key=false
var help_at=0
var graph_key=1
var slots=[]
var file_ask=""
var find_input=""
var event_page=0

func overlay():
	pointer_blocked=false
	hotspots.clear()
	hover_item=""
	tooltip=""
	draw_rect(Rect2(0,0,W,H),Color("0d2227ab"))
	var bw=838.0
	var bh=674.0
	if modal in ["genes","find"]:bw=664.0
	if modal=="find":bh=518.0
	if modal=="files":bh=670
	var x=(W-bw)*.5
	var y=(H-bh)*.5
	var labels={"new":"创建新世界","stats":"种群统计","lab":"感知与记忆对照","probe":"记忆实验   /   果子去哪了","events":"谷中纪事","help":"观察手册",
	"genes":"身体与遗传特征","files":"世界存档","find":"寻找灵兔"}
	rect(x-1,y+8,bw+2,bh+3,Color("0c242645"),18)
	rect(x,y,bw,bh,PAPER,18)
	pic(art.crest,Vector2(x+47,y+44),Vector2(40,40))
	txt(labels[modal],x+79,y+44,23,INK,bold)
	btn(x+bw-63,y+23,40,40,"cancel","","close",0,"关闭    Esc")
	line(x+24,y+85,x+bw-24,y+85)
	var ax=x+34
	var ay=y+106
	var wide=bw-68
	match modal:
		"new":new_dialog(ax,ay,wide)
		"stats":stats_dialog(ax,ay,wide)
		"lab":lab_dialog(ax,ay,wide)
		"probe":probe_dialog(ax,ay,wide)
		"events":events_dialog(ax,ay,wide)
		"help":help_dialog(ax,ay,wide)
		"files":files_dialog(ax,ay,wide)
		"find":find_dialog(ax,ay,wide)
		"genes":gene_dialog(ax,ay,wide)

func new_dialog(x,y,bw):
	txt("世界种子",x,y+22,16,INK,bold)
	rect(x+101,y,215,43,GHOST,8,TEAL if seed_focus else LINE)
	txt(seed_text+(" Ⅰ" if seed_focus and fmod(elapsed,1)>.45 else ""),x+118,y+21,19,INK,bold)
	hot(Rect2(x+101,y,215,43),"seed","点击后输入 1 – 8 位数字")
	btn(x+327,y,96,43,"roll","随机","switch",0)
	btn(x+bw-216,y,103,43,"copycfg","沿用本局","",4)
	btn(x+bw-102,y,102,43,"default","默认设置","",4)
	var labels=["初代灵兔","成熟灵树","地面灵果","岩石数量"]
	var keys=["rabbits","trees","fruit","rocks"]
	y+=65
	for i in 4:
		var a=x+i*(bw+12)/4
		var b=(bw-36)/4
		rect(a,y,b,95,GHOST,10)
		txt(labels[i],a+b*.5,y+23,15,MUTED,bold,1)
		btn(a+7,y+42,36,39,"lower"+keys[i],"","minus",4)
		txt(draft[keys[i]],a+b*.5,y+60,21,INK,bold,1)
		btn(a+b-43,y+42,36,39,"raise"+keys[i],"","plus",4)
	y+=104
	txt("决策网络",x,y+21,16,INK,bold)
	var mode=2 if not draft.trained else (3 if draft.ordinary else (4 if draft.delay else (0 if draft.memory else 1)))
	for i in 5:
		btn(x+108+i*133,y,125,39,"model"+str(i),MODES[i],"",2 if mode==i else 0,MODE_TIPS[i],14)
	y+=47
	txt("灵气补充",x,y+21,16,INK,bold)
	var rates=[0.0,.45,1.0,1.75]
	for i in rates.size():
		btn(x+108+i*114,y,104,41,"rain"+str(i),["枯竭","稀薄","常态","丰沛"][i],"",2 if is_equal_approx(draft.rain,rates[i]) else 0)
	y+=51
	line(x,y,x+bw,y)
	y+=11
	var names=["继承行动倾向","跨代变异","自然衰老","有性繁殖","身体能力","短期记忆"]
	var hints=["关闭后每代随机生成行动偏置","新生时行动偏置可能发生小幅变化","灵兔逐渐衰老，树木也会枯萎","固定开启 · 发出邀请并等待对方选择","固定种族上限，进食才能长大","12 维 GRU · 个体独立，出生时清空"]
	var ids=["generations","mutation","aging"]
	for i in 6:
		var a=x+(i%2)*(bw*.5+12)
		var b=y+(i/2)*59
		if i>=3:
			txt(names[i],a+4,b+18,16,INK,bold)
			txt(hints[i],a+4,b+41,13,MUTED)
			continue
		var on=draft[ids[i]]
		var hover0=hot(Rect2(a-6,b,bw*.5-12,58),"cfg"+ids[i])
		if hover0:rect(a-6,b,bw*.5-12,58,GHOST,7)
		rect(a+3,b+18,40,23,TEAL if on else Color("a3afa5"),12)
		draw_circle(Vector2(a+3+(28 if on else 12),b+29.5),8.2,PAPER,true,-1,true)
		txt(names[i],a+56,b+18,16,INK,bold)
		txt(hints[i],a+56,b+41,13,MUTED)
	y+=179
	line(x,y,x+bw,y)
	txt("开始前自动保存到「换图前」",x,y+34,14,MUTED)
	btn(x+bw-185,y+12,185,45,"create","开始观察","new",2)

func stats_dialog(x,y,bw):
	var s=w.s
	var q=s.roll
	var kind=mode_name(s.cfg)+("  ·  干预过" if s.assisted else "")
	txt("种子  %s    ·    %s    ·    %s"%[s.cfg.seed,S.date(s.tick),kind],x,y+14,16,TEAL,bold)
	btn(x+bw-300,y-6,146,38,"lab","感知与记忆","brain",2)
	btn(x+bw-144,y-6,144,38,"export","导出趋势 CSV","save",0)
	y+=50
	for i in DATASETS.size():
		btn(x+i*(bw+6)/8,y,(bw+6)/8-6,34,"graph"+str(i+1),DATASETS[i],"",2 if graph_key==i+1 else 0,"",14)
	var b=Rect2(x+58,y+70,bw-80,125)
	spark(s.samples,graph_key,b,TEAL)
	txt(S.date(s.samples[0][0]),b.position.x,b.end.y+19,13,MUTED)
	txt("每秒取样 · 最近 1,200 个样本",b.get_center().x,b.end.y+19,13,MUTED,null,1)
	txt(S.date(s.tick),b.end.x,b.end.y+19,13,MUTED,null,2)
	y+=250
	var vals=[
		["存活 / 初代","%d / %d"%[s.live.size(),s.cfg.rabbits]],["雌兔 / 雄兔","%d / %d"%[q.f,maxi(0,s.live.size()-q.f)]],
		["幼年 / 老年","%d / %d"%[q.young,q.old]],["孕育中",q.mothers],
		["累计诞生",s.count.born],["死于饥饿",s.count.hunger],["死于衰老",s.count.age],["死于受伤",s.count.hurt],
		["平均力量","%.1f"%q.power],["平均步速","%.1f"%q.speed],["平均精神上限","%.1f"%q.energy],["平均年龄","%.1f 日"%q.age],
		["成功配对",s.count.mates],["发出邀请",s.count.offers],["平均世代","%.1f"%q.gen],["最高世代",s.max_gen]]
	for i in vals.size():
		var a=x+i%4*(bw+8)/4
		var c=y+(i/4)*48
		rect(a,c,(bw+8)/4-8,40,GHOST,7)
		txt(vals[i][0],a+10,c+20,13,MUTED)
		txt(vals[i][1],a+(bw+8)/4-18,c+20,16,INK,bold,2)
	y+=224
	txt("累计进食 %d 次   ·   跳跃 %d 次   ·   发芽 %d 次"%[s.count.eaten,s.count.jump,s.count.sprout],x,y,15,MUTED)
	btn(x+bw-288,y-19,122,38,"new","新建对照","new",0,"更换网络，保留种子")
	btn(x+bw-156,y-19,156,38,"milestones","查看首次记录","flag",2)

func events_dialog(x,y,bw):
	var rows=w.s.events if event_page==0 else w.s.milestones.values()
	btn(x,y,128,38,"recent","最近事件","list",2 if event_page==0 else 0)
	btn(x+139,y,133,38,"firsts","首次记录","flag",2 if event_page else 0)
	txt("点击一行查看相关个体",x+bw,y+20,14,MUTED,font,2)
	y+=57
	modal_scroll=clampi(modal_scroll,0,maxi(0,rows.size()-10))
	if not rows:txt("等待第一条记录",x,y+25,15,MUTED)
	for i in range(modal_scroll,mini(rows.size(),modal_scroll+10)):
		var ev=rows[i]
		if event_page:
			ev=[ev.t,ev.msg,ev.id,2]
		var active=false
		if ev[2]>0:active=hot(Rect2(x,y,bw,40),"pick%d"%ev[2])
		rect(x,y,bw,39,Color("dbead5") if active else GHOST,6)
		txt(S.stamp(ev[0]),x+16,y+20,14,MUTED)
		txt(ev[1],x+160,y+20,15,TINTS[ev[3]],bold)
		if ev[2]>0:
			txt(S.num(ev[2]),x+bw-40,y+20,14,TEAL,bold,2)
			icon("next",x+bw-19,y+20,15,TEAL)
		y+=44
	if rows.size()>10:
		txt("第 %d – %d 条，共 %d 条"%[modal_scroll+1,mini(rows.size(),modal_scroll+10),rows.size()],x,y+20,14,MUTED)
		btn(x+bw-90,y+4,40,36,"up","","fold",0)
		btn(x+bw-40,y+4,40,36,"down","","down",0)
func help_dialog(x,y,bw):
	for i in 4:
		btn(x+i*(bw+8)/4,y,(bw-24)/4,39,"manual"+str(i),PAGES[i],"",2 if help_at==i else 0)
	y+=66
	for pair in HELP[help_at]:
		rect(x,y+4,4,19,TEAL,2)
		txt(pair[0],x+15,y+13,17,INK,bold)
		txt(pair[1].get_slice("\n",0),x+15,y+47,15,MUTED)
		txt(pair[1].get_slice("\n",1),x+15,y+73,15,MUTED)
		y+=112
	txt("万物有灵  /  初识     v0.2",x,y+7,14,TEAL,bold)
	btn(x+bw-148,y-12,148,38,"cancel","返回世界","back",2)
func files_dialog(x,y,bw):
	for i in SLOT_NAMES.size():
		var occupied=slots[i].has("summary")
		rect(x,y,bw,70,GHOST,8)
		txt(SLOT_NAMES[i],x+17,y+34,16,TEAL,bold)
		if occupied:
			txt(slots[i].summary,x+118,y+22,15,INK,bold,0,410)
			txt(slots[i].at,x+118,y+48,14,MUTED)
		else:txt("空",x+118,y+34,15,MUTED)
		if i<3:
			var key="save%d"%i
			btn(x+bw-203,y+16,92,38,key,"确认覆盖" if file_ask==key else "写入","",6 if file_ask==key else 4)
		if occupied:
			var key="load%d"%i
			btn(x+bw-105,y+16,90,38,key,"确认读档" if file_ask==key else "读取","",6 if file_ask==key else 2)
		y+=78
	txt("读取会替换当前世界，重要进度请先写入上方存档。",x,y+27,14,MUTED)
	btn(x+bw-150,y+6,150,40,"folder","打开目录","save",0)
func find_dialog(x,y,bw):
	txt("编号",x,y+22,16,MUTED)
	rect(x+58,y,245,44,GHOST,8,TEAL)
	txt("# "+find_input+(" Ⅰ" if fmod(elapsed,1)>.45 else ""),x+70,y+22,18,INK,bold)
	btn(x+bw-138,y,138,44,"findgo","查看个体","search",2)
	y+=74
	txt("已关注的灵兔",x,y+10,17,INK,bold)
	y+=36
	var n=w.s.marked.size()
	if not n:txt("点击个体观察右上角的小旗添加关注。",x,y+25,15,MUTED)
	modal_scroll=clampi(modal_scroll,0,maxi(0,n-9))
	for i in range(modal_scroll,mini(n,modal_scroll+9)):
		var k=i-modal_scroll
		kin_card(w.s.marked[i],Rect2(x+k%3*(bw+8)/3,y+k/3*71,(bw-16)/3,64),"关注")
	txt("输入编号后按 Enter 查询",x,y+248,14,MUTED)
	if n>9:
		btn(x+bw-90,y+30+193,40,36,"up","","fold",0)
		btn(x+bw-40,y+30+193,40,36,"down","","down",0)
func gene_dialog(x,y,bw):
	var r=w.find(who)
	var values=[
		["成年血量",r.g.vital],["成年精神上限",r.g.spirit],["成年力量",r.g.power],["成年步速",r.g.speed],
		["视距  m",r.g.eye],["听觉半径  m",r.g.ear],["跳跃上限  m",S.jump_cap(r)],["起跳支出",S.jump_cost(r)],
		["自然寿命  日",r.g.life if w.s.cfg.aging else "关闭"],["每秒基础代谢",r.cost],
		["直行偏置",r.bias[1]],["跳跃偏置",r.bias[7]],["走向最近灵果",r.bias[8]],["咬最近灵果",r.bias[24]],
		["接受邀约偏置",r.bias[33]],["拒绝邀约偏置",r.bias[34]]]
	txt("灵兔 "+S.num(who)+"   ·   第 %d 代"%r.gen,x,y+11,18,INK,bold)
	y+=42
	for i in values.size():
		var pos=x+i%2*(bw+8)/2
		var py=y+i/2*53
		rect(pos,py,(bw-8)/2,45,GHOST,6)
		txt(values[i][0],pos+17,py+22,15,MUTED)
		var v=values[i][1]
		txt(v if v is String else "%.3f"%v,pos+bw/2-20,py+22,16,TEAL,bold,2)
	txt("下方六项为可遗传的行动偏置。正值提高相应动作的相对概率。",x,y+452,14,MUTED)
	txt("呼吸与行走只计基础代谢。奔跑每秒额外消耗 0.2 点精神力。",x,y+481,14,MUTED)

# A counterfactual forward pass. Reuses exactly what the actor observed, legal
# action mask and inherited biases. Never advances the world, RNG or memory.
func lab_dialog(x,y,bw):
	var r=w.find(who)
	if not r or r.decision.is_empty() or r.dead or is_player():
		txt("选择一只存活的灵兔，等待它自主行动一次。",x,y+28,17,MUTED)
		btn(x,y+86,150,40,"next_r","切换灵兔","next",2)
		return
	var d:Dictionary=r.decision
	var fresh=Neural.distribution(w.policy.forward(d.x,Neural.zero_memory()),d.offset)
	var chosen:int=d.choice
	var x2=x+358
	txt("灵兔 "+S.num(r.id)+"    /    "+S.stamp(r.thought),x,y+17,17,INK,bold)
	tag(mode_name(w.s.cfg),x2,y+17)
	txt("本次选择     "+Neural.name_of(chosen),x+bw,y+17,15,TEAL,bold,2)
	y+=57
	line(x+333,y-6,x+333,y+372)
	txt("感知对象",x,y+8,16,INK,bold)
	txt("距离 · 米",x+201,y+8,13,MUTED,font,2)
	txt("相对方位",x+309,y+8,13,MUTED,font,2)
	for i in 8:
		var q=d.slots[i]
		var sy=y+32+i*35
		if i%2==0:rect(x-5,sy,318,34,GHOST,6)
		txt(Neural.NAMES[i],x+7,sy+17,14,INK if q!=null else MUTED)
		if q!=null:
			var dot0:float=d.x[32+i*8+1]
			var angle=rad_to_deg(atan2(d.x[32+i*8+2],dot0))
			var bearing="正前" if absf(angle)<4 else (("左 " if angle<0 else "右 ")+"%d°"%roundi(absf(angle)))
			if q.d<.001:bearing="近身"
			txt(("约 " if i==7 else "")+"%.1f"%q.d,x+201,sy+17,15,TEAL,bold,2)
			txt(bearing,x+304,sy+17,14,INK,font,2)
		else:txt("未听到" if i==7 else "未见",x+303,sy+17,14,MUTED,font,2)
	txt("地形测距",x,y+337,14,INK,bold)
	txt("左   ←   9 个方向   →   右",x+309,y+337,13,MUTED,font,2)
	for i in 9:
		var d0=9.0*(1.0-d.rays[i*2])
		var px=x+i*35
		var c=TEAL if d0>=8.99 else (CORAL if d0<2 else Color("8d672b"))
		rect(px,y+355,31,26,Color(c,.12),5)
		txt("9+" if d0>=8.99 else "%.1f"%d0,px+15.5,y+368,13,c,bold,1)
	txt("动作",x2,y+8,16,INK,bold)
	txt("本次概率",x+bw-100,y+8,13,MUTED,font,2)
	txt("清空记忆后",x+bw,y+8,13,MUTED,font,2)
	var ids=ranked(d).slice(0,8)
	if chosen not in ids:ids[-1]=chosen
	for j in ids.size():
		var i=ids[j]
		var sy=y+32+j*35
		if i==chosen:rect(x2-6,sy,bw-346,34,Color("dce9db"),6)
		elif j%2==0:rect(x2-6,sy,bw-346,34,GHOST,6)
		txt(Neural.name_of(i),x2+6,sy+17,14,TEAL if i==chosen else INK,bold if i==chosen else font)
		txt(probability(d.p[i]),x+bw-100,sy+17,15,TEAL,bold,2)
		txt(probability(fresh[i]),x+bw-5,sy+17,14,MUTED,font,2)
	txt("本次更新后的记忆",x2,y+337,14,INK,bold)
	txt("棕色为负，青色为正",x+bw,y+337,13,MUTED,font,2)
	memory_strip(r,x2,y+358,bw-358)
	line(x,y+399,x+bw,y+399)
	txt("右栏只清空决策前的记忆，保留当时的感知和身体状态，重新计算概率。",x,y+427,15,INK)
	txt("这次试算不会改变它的行动。颜色深浅表示记忆分量的绝对值。",x,y+457,14,MUTED)
	btn(x+bw-137,y+418,137,42,"cancel","回到山谷","back",2)

const Probe=preload("res://sim/probe.gd")
const MODES=["综合训练","综合 · 清空","随机初始","常规训练","左右遮挡"]
const MODE_TIPS=["遮挡练习、自由探索与常规山谷训练","每次决策前清空综合网络的记忆","未经训练，保持同样的身体能力","只在常规山谷中训练","额外学习短暂遮挡，容易在原地打转"]
const PROBE_KEYS=["valley","reset","initial","ordinary","delay"]
const DELAYS=[1,2,3,5,8]
var probe_id=0
var probe_side=-1
var probe_gap=0
var contrasts=[]
func update_probe():
	contrasts.clear()
	for side in [probe_side,-probe_side]:
		contrasts.append(Probe.run(PROBE_KEYS[probe_id],50,side,DELAYS[probe_gap]))

func probe_dialog(x,y,bw):
	for i in 5:
		btn(x+i*156,y,146,38,"net_"+str(i),MODES[i],"",2 if probe_id==i else 0,MODE_TIPS[i])
	y+=64
	txt("先看一眼灵果",x,y+12,16,INK,bold)
	txt("果子被悄悄拿走后，两次输入完全相同",x+322,y+12,16,INK,bold)
	var p0=Vector2(x+145,y+169)
	rect(x,y+41,290,216,Color("dce8cf"),12)
	for side in [-1,1]:
		var sel=side==probe_side
		var at=p0+Vector2(95*side,-61)
		draw_dashed_line(p0,at,Color("508872") if sel else Color("bdceaf"),2,6)
		draw_circle(at,21,Color("f8f1d5") if sel else Color("cfdec5"))
		if sel:pic(art.fruit,at,Vector2.ONE*35)
		btn(at.x-35,y+203,70,35,"cue_left" if side<0 else "cue_right","左边" if side<0 else "右边","",2 if sel else 4)
		hot(Rect2(at-Vector2.ONE*22,Vector2.ONE*44),"cue_left" if side<0 else "cue_right")
	shadowed(p0,52,20)
	illustration(p0,.79,Vector2.UP,0,0.0,0.0,0.0,0.0,0.0)
	txt("朝前",p0.x,p0.y+21,13,TEAL,bold,1)
	var rx=x+322
	for row in 2:
		var d=contrasts[row]
		var col=TEAL if row==0 else Color("966631")
		var sy=y+44+row*113
		var side=probe_side*(1 if row==0 else -1)
		var a=d.p
		var l:float=a[2]+a[4]
		var right0:float=a[3]+a[5]
		txt("之前在"+("左边" if side<0 else "右边"),rx,sy+10,15,col,bold)
		txt("本次抽到   "+Neural.name_of(d.choice),x+bw,sy+10,14,INK,font,2)
		var row_values=[l,maxf(0.0,1-l-right0),right0]
		for i in 3:
			var px=rx+i*153
			var v:float=row_values[i]
			rect(px,sy+34,138,11,Color("e1e4d6"),5)
			rect(px,sy+34,138*v,11,col,5)
			txt(["向左","其他","向右"][i],px,sy+69,14,MUTED)
			txt(probability(v),px+138,sy+69,15,INK,bold,2)
	line(x,y+283,x+bw,y+283)
	txt("经过几次观察再选择",x,y+328,16,INK,bold)
	for i in 5:
		btn(x+197+i*116,y+307,105,41,"delay_"+str(i),"%d 次"%DELAYS[i],"",2 if i==probe_gap else 0)
	txt("兔子保持原地不动，前方出现同一棵树。两次实验只改变最初灵果的方向。",x,y+385,15,INK)
	txt("横条显示本次决策的转向概率。其他动作包括直行、跳跃、停留等。",x,y+415,14,MUTED)
	txt("独立试验   ·   不消耗山谷时间",x,y+462,14,TEAL,bold)
	btn(x+bw-140,y+438,140,43,"cancel","回到山谷","back",2)
