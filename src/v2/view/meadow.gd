extends Node2D
const S=preload("res://sim/spec.gd")
const World=preload("res://sim/world.gd")
const Art=preload("res://view/illustrations.gd")
const Grove=preload("res://sim/grove.gd")
var art=Art.new()
var w=World.new()
var area=Rect2(0,78,1078,668)
var center=Vector2(150,150)
var unit=14.5
var time=0.0
var blend=1.0
var who=0
var follow=true
var sight=false
var show_soil=false
var floor_tex:ColorRect
var scatter=[]
var scene_mouse=Vector2.ZERO
var picked=0
var W=1440.0
var H=900.0
var zen=false
var paused=false

func screen(p:Vector2)->Vector2:
	return area.get_center()+(p-center)*unit
func realpos(pos:Vector2)->Vector2:
	return (pos-area.get_center())/unit+center
func min_unit()->float:
	return minf(area.size.x,area.size.y)/S.SIDE
func constrain():
	unit=clampf(unit,min_unit(),42.0)
	var half=(area.size/(2*unit)).min(Vector2.ONE*S.SIDE*.5)
	center=center.clamp(half,Vector2.ONE*S.SIDE-half)
func zoom_to(value:float,where:Vector2):
	var p=realpos(where)
	unit=clampf(value,min_unit(),42.0)
	center+=p-realpos(where)
	constrain()
func is_player()->bool:
	return w.s.control!=0
func shown(id:int)->bool:
	if not is_player() or w.s.control==id:return true
	return id in w.s.live[w.s.control].seen

func prepare_field():
	var noise=FastNoiseLite.new()
	noise.seed=w.s.cfg.seed
	noise.frequency=.012
	noise.fractal_octaves=4
	noise.noise_type=FastNoiseLite.TYPE_SIMPLEX_SMOOTH
	var tex=ImageTexture.create_from_image(noise.get_seamless_image(768,768,false,false,.22))
	floor_tex.material.set_shader_parameter("map",tex)
	scatter.clear()
	var r=RandomNumberGenerator.new()
	r.seed=w.s.cfg.seed^612893
	for j in 100:
		var pieces=[]
		var base=Vector2(j%10,j/10)*30.0
		for i in 58:
			var p=Vector2(r.randf(),r.randf())*30+base
			var kind=r.randi_range(0,7)
			var sc=r.randf_range(.54,1.42)
			if i<6:kind=r.randi_range(8,15)
			if i<2:kind=16+r.randi()%art.shrubs.size()
			pieces.append([p,kind,sc])
		if r.randf()<.6:
			var p=Vector2(r.randf(),r.randf())*26+base
			var k=r.randi_range(8,13)
			for i in 9:pieces.append([p+Vector2(r.randfn(0,1.85),r.randfn(0,1.45)),k,r.randf_range(.5,1.1)])
		scatter.append(pieces)
func setup_field():
	art.build()
	floor_tex=ColorRect.new()
	floor_tex.z_index=-3
	floor_tex.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var shade=Shader.new()
	shade.code="""shader_type canvas_item;
uniform sampler2D map : filter_linear, repeat_enable;
uniform float sun;
float f(vec2 uv) {return texture(map,uv).r;}
void fragment(){
	vec2 q=UV;
	float n=f(q);
	float n2=f(q*4.9+vec2(.425));
	float n3=f(q*22.0);
	float grain=fract(52.982*fract(dot(floor(q*4096.),vec2(.06711,.005838))));
	float value=n*.8+n2*.28+n3*.14+.05*grain;
	float stripe=smoothstep(.68,.91,f(q*1.58+vec2(sun*.0012,0.37)));
	float meadow=smoothstep(.32,.9,value);
	vec3 grass=mix(vec3(.286,.528,.343),vec3(.592,.746,.378),meadow);
	grass+=vec3(.035,.03,.018)*smoothstep(.63,.69,value);
	float trail=1.-smoothstep(.006,.066,abs(f(q*.59+.4)+n2*.12-.557));
	vec3 sand=mix(vec3(.715,.689,.38),vec3(.852,.77,.49),n);
	grass=mix(grass,sand,trail*.75);
	grass*=.965+.07*n3+.020*grain;
	grass-=vec3(.062,.046,.01)*stripe;
	grass+=vec3(.032,.030,.0)*smoothstep(.67,.79,n2);
	float edge=min(min(q.x,q.y),min(1.-q.x,1.-q.y));
	grass=mix(vec3(.106,.29,.231),grass,smoothstep(.0,.018,edge));
	COLOR=vec4(grass,1.);
}"""
	var mat=ShaderMaterial.new()
	mat.shader=shade
	floor_tex.material=mat
	add_child(floor_tex)
func choose_focus()->int:
	var best=-1e8
	var choice=0
	for r in w.s.live.values():
		var p:Vector2=r.p
		if p.x<34 or p.y<30 or p.x>S.SIDE-34 or p.y>S.SIDE-30:continue
		var score=-p.distance_to(Vector2(150,150))*.028+r.g.bulk*1.5
		var crowd=0
		var fruit=0
		var trees=0
		for o in w.field.nearby(w.field.solid,p):
			if o.p.distance_to(p)<6:score-=7
			if o.kind==S.TRUNK and p.distance_to(o.p)<26:trees+=1
		for f in w.field.nearby(w.field.fruits,p):
			if p.distance_to(f.p)<16:fruit+=1
		for other in w.field.nearby(w.field.living,p):
			if other.id==r.id:continue
			if p.distance_to(other.p)<5:score-=4
			if p.distance_to(other.p)<26:crowd+=1
		score+=minf(6,trees)*1.25-absf(6-crowd)*.6-absf(fruit-6)*.44
		if score>best:
			best=score
			choice=r.id
	if not choice and w.s.live:choice=w.s.live.keys()[0]
	return choice
func spot(r)->Vector2:
	return r.prev.lerp(r.p,blend)
func follow_view(dt:float):
	if (follow or is_player()) and w.s.live.has(who):
		var p=spot(w.s.live[who])
		var vec=(p-center)*unit
		var diff=vec-vec.limit_length(minf(112.0,area.size.y*.23))
		center+=diff/unit*(1-exp(-dt*6))
	constrain()
	floor_tex.position=screen(Vector2.ZERO)
	floor_tex.size=Vector2.ONE*unit*S.SIDE
	floor_tex.material.set_shader_parameter("sun",time)
func entry(p:Vector2,size:float)->int:
	var id=0
	var best=INF
	for r in w.s.live.values():
		if not shown(r.id):continue
		var dd=p.distance_to(screen(spot(r))-Vector2(0,unit*r.size*1.45))
		if dd<maxf(11.5,size*unit*r.size) and dd<best:
			best=dd
			id=r.id
	return id
func pic(tex:Texture2D,pos:Vector2,dims:Vector2,col=Color.WHITE,ang=0.0):
	if absf(ang)<.001:
		draw_texture_rect(tex,Rect2(pos-dims*.5,dims),false,col)
	else:
		draw_set_transform(pos,ang)
		draw_texture_rect(tex,Rect2(dims*-.5,dims),false,col)
		draw_set_transform(Vector2.ZERO)
func shadowed(p:Vector2,wide:float,depth:float,col=Color.WHITE):
	pic(art.shade,p,Vector2(wide,depth),col)

func illustration(base:Vector2,scale_factor:float,dir:Vector2,coat:int,stride:float,phase:float,hop:float,chew:float,breath:float):
	var flip=-1.0 if dir.x<-.05 else 1.0
	var orientation=2 if dir.y<-.54 else (1 if absf(dir.x)>.53 else 0)
	var step1=sin(phase)*stride
	var beat=absf(cos(phase))*stride
	var nod=sin(breath)*1.55
	var bob=beat*5+nod
	var tuck=minf(hop,1.0)*6
	var lower=chew*5
	var tilt=deg_to_rad(-2.2*step1+lower*.96)
	var side=1.0 if orientation==1 else 0.0
	var body=base-Vector2(0,hop*scale_factor*21)
	var sf=Vector2(flip,1)*scale_factor
	draw_set_transform(body,0,sf)
	if orientation==1:
		draw_texture_rect(art.tails[coat],Rect2(-40,-33-bob*.55,22,22),false)
	for i in [-1,1]:
		var fx=i*14+step1*i*4.2-tuck*i
		var fy=-12-absf(maxf(i*step1,0))*5-tuck
		draw_texture_rect(art.feet[coat],Rect2(fx-11,fy,22+beat*3,13.5),false)
	for i in [-1,1]:
		var pivot=Vector2(i*11+side*4,-41-bob+lower)
		var angle= i*(.22+sin(breath+i)*.065+beat*.11)-stride*.29-side*.19
		draw_set_transform(body+Vector2(flip,1)*pivot*scale_factor,angle*flip,sf)
		draw_texture_rect(art.ears[coat],Rect2(-10,-40,20,43),false)
	draw_set_transform(body,tilt,sf)
	draw_texture_rect(art.rabbits[coat][orientation],Rect2(-40,-60-bob+lower,80,58+nod*.45),false)
	if orientation==2:draw_texture_rect(art.tails[coat],Rect2(-12,-26-bob*.42,24,24),false)
	draw_set_transform(Vector2.ZERO)
func rabbit(r:Dictionary,p:Vector2):
	var id:int=r.id
	var u=unit*r.size
	var h:float=jump_z(r)
	if u<3.9:
		draw_circle(p,maxf(2.0,.98*u),Color("224d48"))
		draw_circle(p,maxf(1.35,.71*u),Color("fe5042") if r.red else Color("fafff0"))
		return
	shadowed(p+Vector2(0,.08*u),u*2.7,u*.87)
	var gait=clampf(r.pace/5,0,1)
	var chew=clampf(1-(w.s.tick-r.jaw+blend-1.0)/3.0,0,1)
	var bob=time*2.5+id*1.29
	var phase=r.step-(1-blend)*r.pace*S.DT*1.8
	illustration(p,u*.039,r.face,int(r.red)+2*int(r.old),gait,phase,h,chew,bob)
	if w.s.tick-r.last_hit<3:
		for i in 4:
			var a=Vector2.RIGHT.rotated(3.7+i*.53)
			draw_line(p-Vector2(0,u*1.4)+a*u*1.7,p-Vector2(0,u*1.4)+a*u*2.17,Color("ff9840"),2.0,true)
	if r.request or w.s.tick-r.invite_at<5:
		var at=p-Vector2(0,u*3.95+2*sin(time*4))
		pic(art.icons.life,at,Vector2.ONE*maxf(11,u),Color("853949"))
		pic(art.icons.life,at-Vector2(0,2),Vector2.ONE*maxf(11,u),Color("ffd7af"))
	if not r.preg.is_empty():
		draw_circle(p+Vector2(u*.95,-.52*u),maxf(2.2,u*.23),Color("eff9ba"))
		draw_circle(p+Vector2(u*.95,-.52*u),maxf(1.4,u*.15),Color("eb9d36"))
func obstacle(ob:Dictionary,near:Array):
	var p=screen(ob.p)
	var i=-ob.id%9
	var alpha=1.0
	if ob.kind==S.TRUNK:
		var sc=clampf(float(w.s.tick-ob.born)/(3*S.DAY),.30,1.0)*(1.0+.05*(i-4))
		# A canopy gently thins over animals behind it. The trunk still blocks vision.
		if unit>4:
			for r in near:
				var rel=spot(r)-ob.p
				if rel.y>0 or absf(rel.x)>sc*7 or rel.y<sc*-11:continue
				rel.y+=sc*5.1-1.2*r.size
				var distance=Vector2(rel.x,rel.y*1.18).length()/sc
				alpha=minf(alpha,lerpf(.17 if r.id==who else .38,1,smoothstep(4.4,7.3,distance)))
		var col=Color(1,1,1,alpha)
		pic(art.trees[i],p-Vector2(0,unit*4.12*sc),Vector2(11.95,11.2)*unit*sc,col,.024*sin(time*.75+i))
		if unit>7 and ob.sap>72:
			pic(art.light,p+Vector2(-2,-6)*unit,Vector2.ONE*5*unit,Color(.96,1,.49,.25*alpha))
	else:
		if unit>4:
			for r in near:
				var rel=spot(r)-ob.p
				if rel.y<=0 and absf(rel.x)<ob.rad*1.2 and rel.y>=-ob.rad*1.65:alpha=.55
		pic(art.rocks[i],p-Vector2(0,ob.rad*.57*unit),Vector2(2.5,2.1)*ob.rad*unit,Color(1,1,1,alpha))
func fallen(f:Dictionary):
	var p=screen(f.p)
	var sc=unit*(1.65 if f.big else 1.24)
	if unit<4:draw_circle(p,maxf(1,unit*.51),Color("fba33c"))
	else:
		shadowed(p,sc,sc*.39)
		if f.big:pic(art.light,p,Vector2.ONE*sc*2.2,Color(1,.87,.31,.38))
		pic(art.fruit if f.big else art.fruit_small,p-Vector2(0,sc*.36),Vector2.ONE*sc)
func ground(rect:Rect2):
	if unit<3:return
	for j in scatter.size():
		var base=Vector2(j%10,j/10)*30.0
		if not rect.intersects(Rect2(base-Vector2.ONE*4,Vector2.ONE*38)):continue
		for g in scatter[j]:
			if not rect.has_point(g[0]):continue
			var k=g[1]
			var p=screen(g[0])
			if k<16:
				pic(art.flowers[k],p,Vector2.ONE*(unit*1.4*g[2]))
			else:
				pic(art.shrubs[k-16],p,Vector2(3,2.25)*unit*g[2])
func draw_sense(focus:Dictionary):
	var p=screen(spot(focus))
	var radius:float=unit*focus.g.eye
	var a=focus.face.angle()
	var points=PackedVector2Array([p])
	var blocks=w.field.nearby(w.field.solid,focus.p)
	for i in 111:
		var ray=Vector2.from_angle(a-2.15+4.3*i/110.0)
		var d=radius
		for b in blocks:
			if b.high<=focus.z+.60*focus.size:continue
			var delta:Vector2=b.p-spot(focus)
			var h=delta.dot(ray)
			if h<=0:continue
			var perp=delta.length_squared()-h*h
			if perp<b.rad*b.rad:d=minf(d,(h-sqrt(b.rad*b.rad-perp))*unit)
		points.append(p+ray*maxf(1,d))
	points.append(p)
	var poly=points.slice(0,points.size()-1)
	if Geometry2D.triangulate_polygon(poly).size()>0:draw_colored_polygon(poly,Color(.78,1,.77,.14))
	draw_polyline(points,Color(.9,1,.7,.75),1.5,true)
	if focus.heard.x>0:
		var heard=screen(focus.heard)
		for i in 3:draw_arc(heard,5+(i+fmod(time,1.0))*6,0,TAU,32,Color(1,.84,.47,.87-i*.19),2,true)
	if not is_player() and not focus.decision.is_empty():
		# Map is the spectator's view. Show the actual last sensed contacts,
		# including their old locations when an animal has moved away.
		var d:Dictionary=focus.decision
		for q in d.slots:
			if q==null or q.k==S.SOUND:continue
			var point=screen(q.p)
			var size0=maxf(4.0,unit*.83)
			var tint=Color("fff0a4") if q.id==focus.target else Color("eaffd3b0")
			draw_arc(point,size0,0,TAU,30,tint,1.45,true)
		if paused:
			for i in World.Field.FAN.size():
				var ray:Vector2=d.dir.rotated(World.Field.FAN[i])
				var end=screen(d.origin+ray*9.0*(1.0-d.rays[i*2]))
				draw_dashed_line(screen(d.origin),end,Color("dbffc582"),1.2,4)
				draw_circle(end,2.4,Color("fff2ad") if d.rays[i*2]>.01 else Color("c6faba"))
	if not is_player() and focus.target:
		draw_dashed_line(p,screen(focus.goal),Color("fff0ae"),1.4,6)
func depth(o:Dictionary)->float:
	if o.id<0:return o.p.y
	return spot(o).y
func jump_z(r)->float:
	if r.air>0 or (r.landed==w.s.tick and r.landed>0):
		var u=clampf((5.0-r.air+blend)/6.0,0,1)
		return 4.0*u*(1.0-u)*r.jump_h
	return r.z
func paint_land():
	var rect=Rect2(realpos(area.position),area.size/unit).grow(11)
	var s=w.s
	var obs=[]
	var selected=w.s.live.get(who,{})
	ground(rect)
	for ob in s.fixed.values():
		if not rect.has_point(ob.p) or not shown(ob.id):continue
		var p=screen(ob.p)
		if ob.kind==S.TRUNK:
			var sc=clampf(float(s.tick-ob.born)/(3*S.DAY),.3,1)
			shadowed(p+Vector2(1.1,.0)*unit*sc,unit*10*sc,unit*4.4*sc)
		else:
			shadowed(p+Vector2(.32,.12)*unit*ob.rad,unit*3*ob.rad,unit*1.6*ob.rad)
		obs.append(ob)
	if show_soil:
		for i in s.soil.size():
			var tile=s.soil[i]
			var corner=Vector2(i%12,i/12)*Grove.PITCH
			draw_rect(Rect2(screen(corner),Vector2.ONE*Grove.PITCH*unit),Color("b97640").lerp(Color("38feef"),clampf(tile.level/205,0,1))*Color(1,1,1,.34))
	for f in s.food.values():
		if rect.has_point(f.p) and shown(f.id):obs.append(f)
	if (sight or is_player()) and not selected.is_empty():draw_sense(selected)
	var here=[]
	for r in s.live.values():
		if not rect.has_point(r.p) or not shown(r.id):continue
		here.append(r)
		obs.append(r)
	if unit>4:obs.sort_custom(func(a,b):return depth(a)<depth(b))
	for r in obs:
		if r.id<0:
			if r.kind==S.FRUIT:fallen(r)
			else:obstacle(r,here)
			continue
		var p=screen(spot(r))
		if (r.id==who and not zen) or r.id==picked:
			var half=maxf(11.5,unit*r.size*1.8)+sin(time*3.0)
			draw_set_transform(p,0,Vector2(1,.55))
			draw_circle(Vector2.ZERO,half,Color(1,.94,.61,.18))
			draw_arc(Vector2.ZERO,half,0,TAU,48,Color("275449"),4.6,true)
			draw_arc(Vector2.ZERO,half,0,TAU,48,Color("ffed94") if r.id==who else Color("f3ffec"),2.8,true)
			draw_set_transform(Vector2.ZERO)
		rabbit(r,p)
	if unit>6:
		for i in 95:
			var p=area.position+Vector2(fposmod(i*119.64-time*5,area.size.x),fposmod(i*73.19-time*7,area.size.y))
			var fade=sin(i*17.37+time*1.3)
			if fade<.3 or not Rect2(Vector2.ZERO,Vector2.ONE*S.SIDE).has_point(realpos(p)):continue
			pic(art.light,p,Vector2(16,16),Color(.96,1,.58,fade*.26))
			draw_circle(p,1.6,Color(1,1,.67,fade*.8))
