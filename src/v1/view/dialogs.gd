extends "res://view/hud.gd"
const Experiments=preload("res://sim/experiments.gd")
const Census=preload("res://sim/census.gd")
var census={}
var census_page=0
var founder_mode=0
var founder_part=0
var stop_days=0
var results={}
var trial_group=0
var trial_metric=0
const PAGES=["生态总览","个体观察","手动接管","遗传实验"]
const SLOT_NAMES=["存档一","存档二","存档三","接管前","换图前","退出前"]
const DATASETS=["存活灵兔","地面灵果","灵树数量","累计出生","累计死亡","最高世代","进食个体","平均精神"]
const HELP=[
	[["观察一座会变化的山谷","蓝白灵兔的初始规则随机。它们可以探索、进食、求偶，也可能灭绝。\n每个模拟日是 24 秒。左上「传承实录」可看一条规则的来历。"],
	["时间与地图","空格暂停或继续，数字 1 – 5 调速，句号逐帧。倍速是上限，左下角显示实速。\n滚轮缩放，拖动地图平移，点击小地图定位。Z 总览，Tab 切换小地图。"],
	["不同的视角","L 查看灵气，青色更充足。G 展开统计，F5 在第一个空位存档。\nF2 隐藏界面，F8 截图存入相册。M 开关声音，Esc 退出当前页面。"],
	["树和果实","灵树吸收天地灵气。小果恢复 45 点，大果 90 点。少量果核可在有空间的地方\n发芽，落果也有机会扎根。地面上带亮星的大果可以直接食用。"]],
	[["找到一只灵兔","点击灵兔或左右方向键切换个体。F 跟随，V 显示视野轮廓和最后的目标。\n点旗帜保留个体档案，按 B 查找编号或关注列表。"],
	["身体的变化","白毛变红代表血量不超过三成，蓝色耳尾变灰紫表示进入老年。\n幼兔从成年属性的六成起步，进食才能长大。暮年精神上限下降。"],
	["感知、行动和经历","身体负责转向、碰撞、起跳和落地。大脑只能根据能看到、听到的信息做选择。\n侧栏可看决策、最近 36 条经历和亲缘关系。滚轮翻阅，点击成员继续追溯。"],
	["追查规则","倾向越高，规则越容易被选中。探索会尝试其他动作。点击一条规则可以查看\n最早的来源、原始权重和反馈次数。近期已故个体保留详情，久远祖先保留族谱。"]],
	[["接管与归还","选中一只存活的灵兔，按 T。接管前自动保存，干预将永久标记在当前世界。\nT 或 Esc 归还控制，原来的自动存档可在「接管前」读取。"],
	["移动与进食","WASD 移动，Shift 奔跑，空格跳跃。静止或行走只有缓慢的基础代谢。\n鼠标指向目标，近距离按左键撕咬。咬到果实才能进食，也可能误伤同类。"],
	["互动","E 向附近异性求偶或接受邀请，R 拒绝，Q 向附近同伴传递精神力。\n成年、健康、精神充足并结束休养的双方才能配对。单亲模式下 E 可独自繁殖。"],
	["同一副身体","操作期间可以看到的生物和物品受同样的视野遮挡限制。按 P 暂停。\n归还后 AI 恢复自己的规则。你的操作不会直接写成先天本能。"]],
	[["两种传递方式","后代从双亲继承身体与规则。经验传承开启时，每只幼兔还可能带走一条\n亲代反复验证的经验。首次写入额外消耗亲代 2 点精神，以后按先天规则传递。"],
	["有性与单亲","有性需发出并接受邀约，雌兔消耗 50、雄兔 30 点精神。单亲由一只承担 80。\n孕育期后产生一只 60 点或两只 30 点精神力的幼兔。幼兔有自己的遗传特征。"],
	["学习与选择","进食、受伤、繁殖等反馈会改变规则倾向。近 10 秒内针对同一目标的行动\n也能得到部分反馈。繁殖没有额外奖励。新世界可切换学习、变异和遗传。"],
	["如何做对照","种子和初代来源相同时可复测。用当前种群或存活样本开局，只带走先天特征。\nG 进入「行为与家系」。对比多个世界，单次结果不能证明因果关系。"]]]
var draft={}
var seed_text=""
var seed_focus=false
var fresh_key=false
var help_at=0
var graph_key=1
var info_index=0
var slots=[]
var file_ask=""
var find_input=""
var marked_page=0
var event_page=0

func overlay():
	pointer_blocked=false
	hotspots.clear()
	hover_item=""
	tooltip=""
	draw_rect(Rect2(0,0,W,H),Color("0d2227ab"))
	var bw=838.0
	var bh=674.0
	if modal in ["genes","details","find"]:bw=664.0
	if modal in ["details","find"]:bh=518.0
	if modal=="files":bh=670
	var x=(W-bw)*.5
	var y=(H-bh)*.5
	var labels={"new":"创建新世界","stats":"种群统计","census":"行为与家系","trials":"实测对照","events":"谷中纪事","help":"观察手册",
	"genes":"身体与遗传特征","details":"规则来源","files":"世界存档","find":"寻找灵兔"}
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
		"census":census_dialog(ax,ay,wide)
		"trials":trial_dialog(ax,ay,wide)
		"events":events_dialog(ax,ay,wide)
		"help":help_dialog(ax,ay,wide)
		"files":files_dialog(ax,ay,wide)
		"find":find_dialog(ax,ay,wide)
		"genes":gene_dialog(ax,ay,wide)
		"details":rule_dialog(ax,ay,wide)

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
	txt("初代来源",x,y+21,16,INK,bold)
	var hints0=["随机产生身体特征和先天规则","使用本谷现存灵兔的先天特征 · 若数量不足则重复采样","种子 73129 度过 100 日后的 159 只灵兔","种子 73129 度过 365 日后的 24 只灵兔"]
	for i in 4:
		btn(x+108+i*114,y,104,37,"source"+str(i),["全新随机","当前种群","百日样本","周年样本"][i],"",2 if founder_mode==i else 0,hints0[i])
	if founder_mode:
		var tips=["先天规则和各项数值都来自样本","只带先天行为规则，身体和倾向重新随机","只带身体数值和探索、学习、求偶等倾向，规则重新随机"]
		btn(x+573,y,197,37,"part",["带入全部特征","只带行为规则","只带数值特征"][founder_part],"switch",4,tips[founder_part]+" · 点击切换")
	y+=47
	txt("灵气补充",x,y+21,16,INK,bold)
	var rates=[0.0,.45,1.0,1.75]
	for i in rates.size():
		btn(x+108+i*114,y,104,41,"rain"+str(i),["枯竭","稀薄","常态","丰沛"][i],"",2 if is_equal_approx(draft.rain,rates[i]) else 0)
	y+=51
	line(x,y,x+bw,y)
	y+=11
	var names=["后天学习","经验传承","跨代变异","遗传特征","自然衰老","有性繁殖"]
	var hints=["允许增删和调整规则","经验可写入子代本能","新生时可能产生变异","关闭后每代随机生成","兔会衰老，老树会枯萎","关闭后可单亲繁殖"]
	var ids=["learning","imprint","mutation","generations","aging","sexual"]
	for i in 6:
		var a=x+(i%2)*(bw*.5+12)
		var b=y+(i/2)*59
		var on=draft[ids[i]]
		var hover0=hot(Rect2(a-6,b,bw*.5-12,58),"cfg"+ids[i])
		if hover0:rect(a-6,b,bw*.5-12,58,GHOST,7)
		rect(a+3,b+18,40,23,TEAL if on else Color("a3afa5"),12)
		draw_circle(Vector2(a+3+(28 if on else 12),b+29.5),8.2,PAPER,true,-1,true)
		txt(names[i],a+56,b+18,16,INK,bold)
		txt(hints[i],a+56,b+41,13,MUTED)
	y+=179
	line(x,y,x+bw,y)
	txt("开始前自动保存到「换图前」" if not founder_mode else "仅复制先天特征，样本不足会重复采样。原世界存入「换图前」。",x,y+34,14,MUTED)
	if stop_days:
		btn(x+bw-197,y-239,197,40,"nolimit","满 %d 日暂停"%stop_days,"close",6,"点击取消自动暂停")
	btn(x+bw-185,y+12,185,45,"create","开始观察","new",2)

func stats_dialog(x,y,bw):
	var s=w.s
	var q=s.roll
	var kind="干预过" if s.assisted else ({"both":"全部迁入","rules":"仅迁入规则","traits":"仅迁入数值"}[s.stock.get("part","both")] if s.has("stock") else "自然演化")
	txt("种子  %s    ·    %s    ·    %s"%[s.cfg.seed,S.date(s.tick),kind],x,y+14,16,TEAL,bold)
	btn(x+bw-300,y-6,146,38,"census","行为与家系","lineage",2)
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
		["成功配对" if s.cfg.sexual else "单亲孕育",s.count.mates],["经验写入",s.count.taught],["平均世代","%.1f"%q.gen],["最高世代",s.max_gen]]
	for i in vals.size():
		var a=x+i%4*(bw+8)/4
		var c=y+(i/4)*48
		rect(a,c,(bw+8)/4-8,40,GHOST,7)
		txt(vals[i][0],a+10,c+20,13,MUTED)
		txt(vals[i][1],a+(bw+8)/4-18,c+20,16,INK,bold,2)
	y+=224
	txt("累计进食 %d 次   ·   传灵 %d 次   ·   发芽 %d 次"%[s.count.eaten,s.count.gifts,s.count.sprout],x,y,15,MUTED)
	btn(x+bw-288,y-19,122,38,"trials","实测对照","chart",0,"实测数据与复现入口")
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
			ev=[ev.t,ev.msg+("  ·  "+S.caption(ev.extra) if not ev.extra.is_empty() else ""),ev.id,2]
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
	txt("万物有灵  /  初生     v0.1",x,y+7,14,TEAL,bold)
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
		["探索倾向",r.g.curious],["学习速度",r.g.study],["求偶倾向",r.g.court],["双仔倾向",r.g.twins],
		["经验传承倾向",r.g.save],["体型系数",r.g.bulk]]
	txt("灵兔 "+S.num(who)+"   ·   第 %d 代"%r.gen,x,y+11,18,INK,bold)
	y+=42
	for i in values.size():
		var pos=x+i%2*(bw+8)/2
		var py=y+i/2*53
		rect(pos,py,(bw-8)/2,45,GHOST,6)
		txt(values[i][0],pos+17,py+22,15,MUTED)
		var v=values[i][1]
		txt(v if v is String else "%.3f"%v,pos+bw/2-20,py+22,16,TEAL,bold,2)
	txt("成年数值由遗传决定。幼年成长、暮年衰老会改变当前能力。",x,y+452,14,MUTED)
	txt("呼吸与行走只计基础代谢。奔跑每秒额外消耗 0.2 点精神力。",x,y+481,14,MUTED)
func rule_dialog(x,y,bw):
	var r=w.find(who)
	var rule=r.rules[info_index]
	tag(S.SOURCE[rule.src],x,y+20)
	txt(S.caption(rule),x+72,y+19,19,TEAL,bold)
	y+=58
	var data=[["规则编号","%d"%rule.locus],["初次出现",S.stamp(rule.since)],["产生者",S.num(rule.origin)],
		["变异前编号",str(rule.parent_locus) if rule.parent_locus else "—"],
		["出生倾向","%.2f"%r.genes[info_index].w if info_index<r.genes.size() else "后天获得"],
		["当前倾向","%.2f"%rule.w],["一生使用次数",str(rule.used)],["正向反馈次数",str(rule.wins)]]
	for i in data.size():
		var a=x+i%2*(bw+12)/2
		var b=y+i/2*56
		rect(a,b,(bw-12)/2,48,GHOST,6)
		txt(data[i][0],a+12,b+24,15,MUTED)
		txt(data[i][1],a+bw*.5-17,b+24,15,INK,bold,2)
	y+=238
	txt("倾向会随结果调整。规则的产生者在繁育和变异时均有记录。",x,y+13,14,MUTED)
	if w.s.family.has(rule.origin) and who!=rule.origin:
		btn(x,y+44,196,40,"pick%d"%rule.origin,"追踪产生者","lineage",2)
	btn(x+bw-132,y+44,132,40,"cancel","返回大脑","back",0)

func census_dialog(x,y,bw):
	var s=w.s
	for i in 3:
		btn(x+i*148,y,139,37,"group%d"%i,["先天规则","后天经验","母系家族"][i],"",2 if census_page==i else 0)
	btn(x+bw-138,y,138,37,"stats","种群统计","back",4)
	y+=62
	var vals=[
		["现存母系",str(census.lines.size())],
		["经验写入",str(s.count.taught)],
		["靠传承咬果",str(s.count.applied)+" 次"],
		["已故平均寿命","%.1f 日"%census.lived if census.complete else "—"]]
	var tips=["沿母系追溯到初代，统计仍有成员存活的家族","出生时带有父母新学经验的幼兔数，每只至多一条","亲代新写入的咬果规则实际命中目标并补充精神力的次数","只计本谷出生且已死亡的灵兔，样本 %d 只"%census.complete]
	for i in 4:
		var a=x+i*(bw+8)/4
		var span=(bw+8)/4-8
		rect(a,y,span,61,GHOST,8)
		txt(vals[i][0],a+13,y+16,13,MUTED)
		txt(vals[i][1],a+13,y+41,18,TEAL,bold)
		hot(Rect2(a,y,span,61),"noop",tips[i])
	y+=87
	var rows=[census.genes,census.lessons,census.lines][census_page]
	var labels=[
		["观察到的先天规则","初代占比","现存占比","现存只数","示例"],
		["有过正反馈的自学规则","","现存占比","现存只数","示例"],
		["初代母系祖先","幼年","成年及以上","家族只数","最远后代"]][census_page]
	var columns=[14,341,471,609,bw-18]
	for i in 5:txt(labels[i],x+columns[i],y,14,MUTED,bold,0 if i==0 else 2)
	y+=22
	modal_scroll=clampi(modal_scroll,0,maxi(0,rows.size()-7))
	for i in range(modal_scroll,mini(rows.size(),modal_scroll+7)):
		var row=rows[i]
		var a=y+(i-modal_scroll)*39
		var over=false
		if row.id:over=hot(Rect2(x,a,bw,36),"pick%d"%row.id,"点击追踪 "+S.num(row.id))
		rect(x,a,bw,35,Color("d5e9cd") if over else GHOST,6)
		var values=[row.caption,"","","%d"%row.num,S.num(row.id) if row.id else "—"]
		if census_page==2:
			values[1]=str(row.young)
			values[2]=str(row.adult)
		else:
			if census_page==0:values[1]="%.1f%%"%(100.0*row.before/float(s.cfg.rabbits))
			values[2]="%.1f%%"%(100.0*row.num/maxi(1,s.live.size())) if s.live else "—"
		for j in 5:
			txt(values[j],x+columns[j],a+17,15,TEAL if j==2 or j==4 else INK,bold if j==2 or j==0 else font,0 if j==0 else 2)
	if not rows:
		txt("尚无记录",x+bw/2,y+90,16,MUTED,font,1)
	y+=293
	var tips2=["按行为内容合并，每只灵兔只计一次。点击行可定位现存个体。","仅统计还在记忆中且至少获得过一次正反馈的自学规则。","仅追踪母系。家族数量不等于所有遗传来源的数量。"]
	txt(tips2[census_page],x,y,14,MUTED)
	if rows.size()>7:
		txt("%d – %d / %d"%[modal_scroll+1,mini(rows.size(),modal_scroll+7),rows.size()],x+bw-110,y,14,MUTED,null,2)
		btn(x+bw-90,y-19,40,36,"up","","fold",0)
		btn(x+bw-40,y-19,40,36,"down","","down",0)

func trial_dialog(x,y,bw):
	var group=trial_group
	for i in 3:
		btn(x+i*145,y,136,38,"series%d"%i,["百日对照","换谷 40 日","365 日追踪"][i],"",2 if group==i else 0)
	btn(x+bw-138,y,138,38,"stats","种群统计","back",4)
	y+=55
	var metrics=["alive","fruits","born","injury","teach","used_bite_lesson","peak_gen"]
	var key=metrics[trial_metric]
	var labels=["存活数","地面灵果","累计出生","受伤死亡","经验传承","传承咬果","最远世代"]
	var tips=["截止日期尚存的灵兔","尚未被吃掉或发芽的灵果","不含初代","血量归零的死亡数","生来带有亲代新学规则的幼兔数","亲代新写入的咬果规则命中并恢复精神的次数","曾出生的最高世代"]
	for i in metrics.size():
		var width=(bw+7)/7
		btn(x+i*width,y,width-7,34,"measure"+str(i),labels[i],"",2 if trial_metric==i else 0,tips[i],14)
	y+=61
	if not results:
		txt("未载入对照数据",x,y+16,16,MUTED)
		return
	var groups=Experiments.SERIES[group]
	if group==2:groups=["full","extended"]
	var n=Experiments.N[group]
	var col=(bw-201)/n
	txt("配置 / 种子",x+8,y,14,MUTED,bold)
	for j in n:txt(Experiments.FIRST[group]+j,x+134+(j+.5)*col,y,14,MUTED,bold,1)
	txt("中位数",x+bw-3,y,14,MUTED,bold,2)
	var ceiling=1
	for mode in groups:
		for rec in results[mode].slice(0,n):ceiling=maxi(ceiling,int(rec[key]))
	y+=18
	var cell_h=[48.0,55.0,59.0][group]
	for mode in groups:
		var name=Experiments.NAMES[mode] if group!=2 else ("满 365 日" if mode=="extended" else "满 100 日")
		var hint=Experiments.TIPS[mode]
		txt(name,x+8,y+cell_h*.5,15,INK,bold)
		hot(Rect2(x,y,131,cell_h),"noop",hint)
		var vals=[]
		for j in n:
			var rec=results[mode][j]
			var v=int(rec[key])
			vals.append(v)
			var a=x+134+j*col
			var span=col-5
			var tip="点击复现 · "+name+"   种子 "+str(int(rec.seed))+"   存活 "+str(int(rec.alive))+"   出生 "+str(int(rec.born))+"   死亡 "+str(int(rec.dead))
			var id="preset/%s/%d/%d"%[mode,int(rec.seed),int(rec.target_days)]
			var on=hot(Rect2(a,y,span,cell_h),id,tip)
			rect(a,y+4,span,cell_h-8,Color("c1e8ca") if on else GHOST,6)
			rect(a+5,y+cell_h-10,(span-10)*v/float(ceiling),3,TEAL,1)
			txt(v,a+span*.5,y+cell_h*.5-2,16,INK,bold,1)
		vals.sort()
		var median=(vals[(n-1)/2]+vals[n/2])*.5
		txt(str(int(median)) if floorf(median)==median else "%.1f"%median,x+bw-3,y+cell_h*.5,16,TEAL,bold,2)
		y+=cell_h
	if group==2:
		y+=22
		rect(x,y,bw,139,GHOST,9)
		txt("三个世界都延续到 365 日",x+19,y+27,18,TEAL,bold)
		txt("同一列是同个世界在两个时间点的记录。每个世界到 365 日时，都只剩下一条母系。",x+19,y+69,15,INK)
		txt("母系沿母亲一路上溯。父亲传下的规则仍可能在家族里流传。",x+19,y+103,15,MUTED)
		y+=146
	y+=19
	line(x,y,x+bw,y)
	txt("点任意数据格，把这次实验的种子与配置带到新世界。",x,y+27,16,TEAL,bold)
	var foots=["初代均为 200 只。提前灭绝按 0 只计。悬停组名查看各组修改。","迁入样本来自种子 73129，仅复制先天特征。各组地形、食物、出生点相同。","每组只有三个种子，结果只代表这次模拟。"]
	txt(foots[group],x,y+61,14,MUTED)
