extends "res://view/meadow.gd"
const NIGHT=Color("112e2f")
const PINE=Color("1b4140")
const TEAL=Color("157662")
const INK=Color("173d38")
const PAPER=Color("f7f4e9")
const MUTED=Color("597169")
const PALE=Color("a2bbb2")
const LINE=Color("dcded1")
const MINT=Color("a7ebc8")
const SUN=Color("ffd58a")
const CORAL=Color("ce593e")
const GHOST=Color("ecede1")
const TOP=76
const BOTTOM=148
const RATES=[1,5,10,20,50]
const TABS=["属性","大脑","经历","族谱"]
const TINTS=[Color("416958"),Color("19865d"),Color("997030"),CORAL]
var font: SystemFont
var bold: SystemFont
var serif:SystemFont
var strikes={}
var hotspots:Array=[]
var tooltip=""
var left=1080.0
var right=360.0
var minimap=Rect2()
var small_map=true
var page=0
var scroll=0
var speed_index=0
var actual=0.0
var draw_rate=0.0
var modal=""
var msg=""
var msg_until=0.0
var elapsed=0.0
var alert=false
var skin=0
var modal_scroll=0
var pointer_blocked=false
var manual_n=0
var hover_item=""
var panel_style=0
var ticker=0
var audio_on=false

func set_fonts():
	font=SystemFont.new()
	font.font_names=["Microsoft YaHei UI","Microsoft YaHei","Noto Sans SC","DengXian","PingFang SC"]
	bold=SystemFont.new()
	bold.font_names=font.font_names
	bold.font_weight=700
	serif=SystemFont.new()
	serif.font_names=["Noto Serif SC","Source Han Serif SC","STZhongsong","SimSun","Microsoft YaHei"]
	serif.font_weight=730
func layout():
	var dims=get_viewport_rect().size
	W=dims.x
	H=dims.y
	right=clampf(W*.245,348,394)
	left=W-right
	area=Rect2(0,TOP,left,H-TOP-BOTTOM)
	if zen:area=Rect2(0,0,W,H)
	minimap=Rect2(area.position+Vector2(22,area.size.y-169),Vector2(148,148))
func rect(x:float,y:float,width:float,height:float,c:Color,rad=0,border=Color.TRANSPARENT,thick=1):
	var area_rect=Rect2(x,y,width,height)
	if width<.01 or height<.01:return
	if rad==0 and border.a==0:
		draw_rect(area_rect,c)
		return
	var k=Vector4i(c.to_rgba32(),border.to_rgba32(),rad,thick)
	if not strikes.has(k):
		var box=StyleBoxFlat.new()
		box.bg_color=c
		box.set_corner_radius_all(rad)
		if border.a>0:
			box.border_color=border
			box.set_border_width_all(thick)
		strikes[k]=box
	draw_style_box(strikes[k],area_rect)

func line(x:float,y:float,x2:float,y2:float,col=LINE,width=1.0):
	draw_line(Vector2(x,y),Vector2(x2,y2),col,width,true)
func text_width(s:String,px:int=16,f=null)->float:
	return (font if not f else f).get_string_size(s,HORIZONTAL_ALIGNMENT_LEFT,-1,px).x
func txt(t,x:float,y:float,px:int=16,col=INK,f=null,align=0,limit:float=-1):
	# Coordinates denote the vertical centre of the text box.
	var strval=str(t)
	var use:Font=font if not f else f
	if limit>0 and text_width(strval,px,use)>limit:
		var raw=strval
		while raw.length()>0 and text_width(raw+"…",px,use)>limit:raw=raw.left(-1)
		strval=raw+"…"
	var mid=(use.get_ascent(px)-use.get_descent(px))*.5
	var pos=Vector2(x,y+mid-1)
	if align!=0:pos.x-=text_width(strval,px,use)*(.5 if align==1 else 1.0)
	draw_string(use,pos.round(),strval,HORIZONTAL_ALIGNMENT_LEFT,-1,px,col)
func icon(k:String,x:float,y:float,sz:float=20.0,col:Color=INK):
	if art.icons.has(k):pic(art.icons[k],Vector2(x,y),Vector2.ONE*sz,col)
func hover(box:Rect2)->bool:
	return box.has_point(scene_mouse) and not pointer_blocked
func hot(box:Rect2,action:String,tip="")->bool:
	if pointer_blocked:return false
	hotspots.append([box,action])
	if hover(box):
		hover_item=action
		tooltip=tip
		return true
	return false

func btn(x:float,y:float,bw:float,bh:float,action:String,label:String,glyph="",style=0,tip="",sz=15):
	# flat light, dark, green, bright, light outline, dark flat, honey
	var fill=[GHOST,Color("254947"),TEAL,MINT,PAPER,NIGHT,Color("f2ddae"),Color("123735dd")][style]
	var ink=[INK,Color("eaf3df"),PAPER,NIGHT,TEAL,Color("d5e5d9"),INK,PAPER][style]
	var active=hot(Rect2(x,y,bw,bh),action,tip)
	if active:fill=fill.lerp(Color.WHITE if style in [1,2,5,7] else Color("7ed8a9"),.16 if style!=5 else .1)
	rect(x,y,bw,bh,fill,8,LINE if style==4 else Color.TRANSPARENT)
	var i_size=18.5 if label else 21
	var total=text_width(label,sz,bold) if label else 0.0
	if glyph:total+=i_size+(6 if label else 0)
	var first=x+(bw-total)*.5
	if glyph:
		icon(glyph,first+i_size*.5,y+bh*.5,i_size,ink)
		first+=i_size+6
	if label:txt(label,first,y+bh*.5,sz,ink,bold)

func tag(t:String,x:float,y:float,fg=TEAL,bg=Color("dcecd8"),size=13):
	var wid=text_width(t,size,bold)+17
	rect(x,y-12,wid,24,bg,6)
	txt(t,x+wid*.5,y,size,fg,bold,1)
	return wid
func note(t:String):
	msg=t
	msg_until=elapsed+3.4

func hud_overlay():
	if msg and msg_until>elapsed:
		var extent=text_width(msg,16,bold)+46
		var x=area.get_center().x
		var y=area.position.y+80
		rect(x-extent*.5,y-22,extent,44,Color("103634ee"),11,Color("6ca493"))
		txt(msg,x,y,16,PAPER,bold,1)
	elif tooltip:
		var wid=text_width(tooltip,14)+26
		var x=clampf(scene_mouse.x-wid*.5,10,W-wid-12)
		var y=scene_mouse.y+26
		if y>H-42:y=scene_mouse.y-49
		rect(x,y,wid,34,Color("102c2aee"),7,Color("456b62"))
		txt(tooltip,x+13,y+17,14,Color("fffdf3"))

func spark(data:Array,key:int,box:Rect2,col:Color,small=false):
	var mx=1.0
	var mn=INF
	for row in data:
		mx=maxf(mx,row[key])
		mn=minf(mn,row[key])
	var extra=maxf((mx-mn)*.25,mx*.08)
	var top=mx+extra
	var low=maxf(0,mn-extra)
	var span=maxf(.1,top-low)
	var points=PackedVector2Array()
	for k in 3:
		var y=box.position.y+box.size.y*float(k)/2
		draw_dashed_line(Vector2(box.position.x,y),Vector2(box.end.x,y),Color("a4beaa35") if small else Color("dadccc"),1,4)
		if not small:txt(roundi(top-k*span*.5),box.position.x-12,y,13,MUTED,null,2)
	var sam=maxi(1,ceili(data.size()/box.size.x))
	for i in range(0,data.size(),sam):
		var row=data[i]
		var x=box.position.x+box.size.x*(1.0 if data.size()<2 else float(i)/(data.size()-1))
		points.append(Vector2(x,box.end.y-(row[key]-low)/span*box.size.y))
	if not points.is_empty():
		if points.size()==1:points.insert(0,Vector2(box.position.x,points[0].y))
		if points[-1].x<box.end.x:
			points.append(Vector2(box.end.x,box.end.y-(data[-1][key]-low)/span*box.size.y))
		var fill=points.duplicate()
		fill.append(box.end)
		fill.append(Vector2(box.position.x,box.end.y))
		# The sampler has monotonic X. Quad strips keep long histories cheap.
		if points.size()>=2:
			for i in range(1,points.size()):
				var a=points[i-1]
				var b=points[i]
				var h=maxf(0,box.end.y-(a.y+b.y)*.5)
				if h>.05:draw_rect(Rect2(a.x,box.end.y-h,b.x-a.x+.10,h),Color(col,.115))
			draw_polyline(points,col,2.25,true)
		draw_circle(points[-1],4.6,col,true,-1,true)
