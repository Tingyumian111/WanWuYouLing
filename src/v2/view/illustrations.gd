extends RefCounted
## All illustrations in the field guide are drawn locally. The five parts of the
## rabbit are animated by the renderer, independently of the controller.
var rabbits=[]
var ears=[]
var feet=[]
var tails=[]
var trees=[]
var rocks=[]
var shrubs=[]
var flowers=[]
var icons={}
var fruit
var fruit_small
var stump
var light
var shade
var crest
var rng=RandomNumberGenerator.new()

static func sprite(w:int,h:int,paths:String,scale=1.0):
	var x=Image.new()
	var xml='<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">'%[w,h,w,h]+paths+'</svg>'
	var err=x.load_svg_from_string(xml,scale)
	assert(err==OK)
	x.generate_mipmaps()
	return ImageTexture.create_from_image(x)

static func grad(id:String,top:String,low:String)->String:
	return '<defs><linearGradient id="%s" x1="0%%" y1="0%%" x2="20%%" y2="100%%"><stop offset="0%%" stop-color="#%s"/><stop offset="100%%" stop-color="#%s"/></linearGradient></defs>'%[id,top,low]

static func el(x:float,y:float,rx:float,ry:float,fill:String,ang=0,opacity=1.0)->String:
	return '<ellipse cx="%.1f" cy="%.1f" rx="%.1f" ry="%.1f" fill="#%s" opacity="%.2f" transform="rotate(%.1f %.1f %.1f)"/>'%[x,y,rx,ry,fill,opacity,ang,x,y]

static func path(p:String,fill:String,stroke="",n=1)->String:
	var f=fill if fill=="none" or fill.begins_with("url(") else "#"+fill
	var st=' stroke="#%s" stroke-width="%.1f" stroke-linejoin="round" stroke-linecap="round"'%[stroke,n] if stroke else ''
	return '<path d="'+p+'" fill="'+f+'"'+st+'/>'

func build():
	rng.seed=609
	for i in 4:build_rabbit(i)
	for i in 9:
		trees.append(tree(i))
		rocks.append(rock(i))
		shrubs.append(bush(i))
	for i in 16:flowers.append(tuft(i))
	fruit=berry(false)
	fruit_small=berry(true)
	light=sprite(96,96,'<defs><radialGradient id="h"><stop offset="0" stop-color="#ffffff"/><stop offset="1" stop-color="#ffffff" stop-opacity="0"/></radialGradient></defs><circle cx="48" cy="48" r="47" fill="url(#h)"/>')
	shade=sprite(96,48,el(48,24,47,21,"0c3334",0,.16)+el(48,24,38,17,"103135",0,.24))
	crest=sprite(54,54,path("M27 3 Q45 12 49 22 Q52 37 27 51 Q6 40 5 26 Q7 13 27 3Z","c2edc1")+path("M15 17 Q16 10 25 26 Q31 9 36 12 Q42 14 33 27 Q42 39 27 41 Q7 39 20 26 Z","163c39")+el(23,32,1.6,2.1,"fff3d4")+el(31,32,1.6,2.1,"fff3d4")+path("M35 8 Q39 2 48 3 Q46 11 35 8","f7be66"),2)
	build_icons()

func build_rabbit(i:int):
	var red=i%2==1
	var old=i>=2
	var ink="233949"
	var fur="fffff5" if not red else "f34735"
	var shadow="a4c9dd" if not red else "9f2c2d"
	var mark="4eacf3" if not old else "8884a4"
	var light_mark="abe8ff" if not old else "cdc2dc"
	var dark="1868a6" if not old else "585166"
	var row=[]
	# Rear, profile and three-quarter faces share a round haunch and a forelock.
	for side in 3:
		var art=grad("fur",fur,fur if red else "e1edf6")
		art+=path("M20 51 C9 43 13 18 27 12 Q25 9 30 5 L36 8 L40 4 L43 9 C62 7 72 20 71 34 C78 54 58 61 44 59 C36 61 27 59 20 51Z","url(#fur)",ink,3)
		art+=path("M16 36 Q19 50 38 52 Q57 57 71 41 C69 55 57 58 43 57 Q18 60 16 36",shadow)
		if side==0:
			art+=path("M34 13 L42 25 L49 13 L44 14 L42 18 L39 14Z",mark)
			for x in [29,56]:
				art+=el(x,32,4.4,6,ink)+el(x-1,30,1.8,2,"ffffff")
			art+=path("M39 35 L45 35 Q42 39 39 35M42 37 Q39 41 36 39 M42 37 Q45 41 48 39","none",ink,1.8)
			art+=el(22,40,4.6,2.1,"edba65",-5)+el(62,40,4.6,2.1,"edba65",5)
		elif side==1:
			art+=path("M55 13 L59 22 L63 16 L61 14 L59 17 L58 14Z",mark)
			art+=el(57,30,4.8,6,ink)+el(58,28,1.8,2.2,"ffffff")+el(48,38,5,2.4,"e5a952",5)
			art+=path("M68 35 Q75 33 71 38 Q68 38 68 35 M70 38 Q69 42 65 40","none",ink,2.0)
			art+=path("M23 48 Q17 38 26 32 Q35 27 40 36","none",shadow,2)
		else:
			art+=path("M28 14 Q40 35 56 14 Q52 29 46 31 L42 36 L37 31 Q31 28 28 14",mark)
			art+=path("M32 15 Q41 27 52 15 Q43 33 32 15",light_mark)
		row.append(sprite(84,64,art,2.1))
	rabbits.append(row)
	var ear=grad("blue",light_mark,mark)+path("M8 52 C1 39 0 3 11 3 C25 1 25 43 18 52Z","url(#blue)",ink,3)
	ear+=path("M10 44 C6 15 9 11 12 12 Q19 17 15 44Z",dark)
	ear+=path("M6 39 L11 43 L14 39 L19 42 L18 51 L9 51Z",fur)
	ears.append(sprite(25,55,ear,2.2))
	feet.append(sprite(28,18,path("M3 12 Q1 1 11 2 Q24 1 25 12 Q23 17 10 16 Q4 16 3 12","%s"%fur,ink,2.4)+path("M5 12 Q10 16 23 11 L23 14 L9 15 Z",shadow),2.5))
	tails.append(sprite(30,30,path("M4 17 Q-1 7 8 7 Q12 0 21 6 Q31 7 26 18 Q24 29 14 26 Q4 27 4 17",mark,ink,2.3)+el(11,10,6,3,light_mark,-26),2))

func berry(small:bool):
	var a=grad("b","ffef84" if not small else "ffdd79","f86824" if not small else "f14b32")
	a+=path("M19 20 Q21 8 35 7 Q34 18 19 20","6acc62","21513a",2.3)
	a+=path("M22 19 Q21 5 7 5 Q6 16 22 19","bcf26c","23583a",2.2)
	a+=path("M19 21 Q19 12 25 7","none","614635",2.5)
	a+=path("M20 15 C36 9 42 34 24 38 Q19 42 13 38 C-1 31 4 10 20 15Z","url(#b)","743d2b",2.6)
	a+=path("M7 25 Q18 38 34 23 Q32 36 22 37 Q11 38 7 25","d64724" if small else "f67c27")
	a+=el(14,21,4,2.5,"fff8d7",-35)
	if not small:a+=path("M27 17 L28 22 L33 23 L28 25 L27 30 L25 25 L21 23 L25 22Z","fffeca")
	return sprite(40,42,a,2)

func ri(n:int)->int:
	return rng.randi()%n
func rand(a:float,b:float)->float:
	return rng.randf_range(a,b)
func tree(idx:int):
	var palettes=[
		["195841","278459","4ca654","95ce56","d9eb80"],
		["18554a","257355","419c60","74c961","c7e866"],
		["155452","237f68","40a373","6ccf83","c1ec85"],
		["2c6144","498c42","7db33d","bad853","f7ec83"]]
	var c=palettes[[0,1,2,0,1,3,0,2,1][idx]]
	var trunk="5e4434"
	var a=path("M95 164 Q82 177 93 183 L71 193 L97 188 L107 194 L119 186 L146 192 L133 179 Q129 164 130 147 L172 103 L130 124 L110 66 L84 95 L94 138 L50 106 L64 141Z","81533a","493c32",4)
	a+=path("M77 124 Q113 136 99 176 L87 186 L105 180 L117 155 L111 174 L112 186 L103 188 L122 187 L134 188 L126 180 L123 150 L152 120 L115 141 L98 121Z",trunk)
	a+=path("M92 144 Q102 157 92 177 L85 183 Q109 175 101 145Z M109 163 L119 144 L111 181 L104 185Z","c47f46")
	a+=el(122,175,3,6,"48322a",8)
	for i in 12:
		var left=1 if i%2==0 else -1
		a+=el(108+left*rand(12,44),rand(181,190),rand(3,9),rand(2,5),c[ri(3)],left*rand(-45,-5))
	# Tiered crowns with scalloped clumps, lit on their north-west side.
	var crown=[[69,123,41],[122,129,43],[161,113,42],[43,101,28],[76,82,45],[148,70,44],[110,50,40],[33,116,20],[182,108,25],[109,108,44],[73,105,28],[133,78,38],[96,64,34],[107,52,26]]
	var layers=""
	for j in crown.size():
		var q=crown[j]
		var x=q[0]+rand(-7,7)
		var y=q[1]+rand(-5,5)
		var r=q[2]*rand(.87,1.06)
		var tone=0 if j<7 else 1
		if j>10:tone=2
		layers+=el(x+2,y+5,r*1.04,r*.85,c[maxi(0,tone-1)])
		for k in 7:
			var u=k*TAU/7.0
			layers+=el(x+r*.72*cos(u),y+sin(u)*r*.52,r*.40,r*.36,c[tone])
		layers+=el(x-3,y-r*.13,r*.91,r*.64,c[tone+1])
		for k in 16:
			var u=rand(0,TAU)
			var d=r*rand(.2,.91)
			var hue=mini(4,tone+1+(1 if k%4==0 or sin(u)<-.3 else 0))
			layers+=el(x-3+d*cos(u),y-r*.17+.66*d*sin(u),r*rand(.10,.29),r*rand(.09,.21),c[hue],rand(-35,35))
		for k in 6:
			layers+=el(x+rand(-r*.85,r*.4),y+rand(-r*.65,r*.18),rand(2,5),rand(1,2.5),c[mini(4,tone+2+ri(2))],rand(-40,30))
	a+=layers
	for k in 7:
		var u=rand(.28,2.92)
		var x=110+68*cos(u)+rand(-15,15)
		var y=72+61*sin(u)+rand(-12,12)
		a+=el(x+1,y+2,5,5,c[0])+el(x,y,4.2,4.8,"fc9645")+el(x-1.5,y-2,2,2,"ffe871")
	for k in 20:
		a+=el(rand(46,161),rand(44,106),1.4,1.4,"faffb1")
	return sprite(220,204,a,1.55)

func rock(idx:int):
	var x=rand(39,64)
	var y=rand(7,24)
	var a=path("M6 67 L18 33 L41 13 L72 14 L96 34 L104 70 L74 85 L35 82Z","516767","365353",4)
	a+=path("M7 66 L18 34 L%.1f %.1f L68 21 L63 55 L34 72Z"%[x,y],"99aaa0")
	a+=path("M16 36 L40 13 L73 14 L96 34 L64 49 L34 41Z","cbd3b5")
	a+=path("M63 50 L96 34 L101 67 L73 81 L37 79Z","677f78")
	a+=path("M96 34 L101 67 L75 80 L85 56Z M38 45 L48 62 L33 67 L21 65Z","496461")
	a+=path("M23 34 L43 15 L73 17 L85 26 L65 24 L51 33Z","e1dfbc")
	for i in 8:
		var xx=rand(21,79)
		var yy=rand(32,64)
		a+=el(xx,yy,rand(1,3),rand(1,2),"233b40",-12,.33)
	if idx%3!=0:
		for i in 22:
			var xx=rand(23,63)
			var yy=rand(22,34)
			a+=el(xx,yy,rand(3,10),rand(2,6),["558d48","a9c957","89ac4a"][ri(3)])
		a+=path("M28 29 Q34 67 35 36 L42 35 L40 45 L45 33","578447")
	for i in 11:
		var xx=rand(6,94)
		a+=el(xx,rand(77,85),rand(3,8),rand(2,4),["3e7a45","638f44","97bd4c"][ri(3)],rand(-70,45))
	return sprite(110,92,a,2.0)
func bush(idx:int):
	var shade_set=[["236748","357c4c","72ae55","b5d65f"],["285d50","257355","469957","8ec654"],["497d39","78a53e","a2c549","dde36e"]][idx%3]
	var a=el(40,45,36,10,"225640",0,.42)
	for j in 4:
		for i in 6:
			a+=el(rand(14+j*2,67-j*3),rand(37-j*6,42-j*6),rand(5,10),rand(4,9),shade_set[j],rand(-50,40))
	if idx%2:
		for k in 5:a+=el(rand(21,57),rand(12,29),2,2,"ffee9f")
	return sprite(80,60,a,1.6)
func tuft(idx:int):
	var a=""
	if idx<8:
		for i in 5:
			a+=el(rand(7,26),rand(15,23),rand(1,2.3),rand(3,8),["448946","aed45c","d8e676","60993e"][ri(4)],rand(-57,57),.93)
	elif idx<14:
		var petals=["fffde2","ffbf4a","fffada","fffbed","f1977a","bdacfe"][idx-8]
		for i in 3:
			var x=rand(6,26)
			var y=rand(7,19)
			a+=el(x-1,y+5,1.5,5,"488849",20)
			for j in 5:
				var b=j*TAU/5
				a+=el(x+2.9*cos(b),y+2.5*sin(b),2.2,2,petals)
			a+=el(x,y,2,2,"ec922f")
	else:
		for i in 3:
			var x=rand(4,26)
			var y=rand(7,24)
			a+=el(x,y,4,2.8,"3d7551")+el(x,y-1,3.8,2.3,"abc082")
	return sprite(33,33,a,1.7)

func build_icons():
	var shapes={
		"pause":"M8 5V19 M16 5V19","plus":"M5 12H19M12 5V19","minus":"M5 12H19",
		"close":"M5 5L19 19M19 5L5 19","back":"M15 5L8 12L15 19","next":"M9 5L16 12L9 19",
		"save":"M4 3H16L21 8V21H3V3ZM8 3V9H16V3 M7 21V14H17V21",
		"menu":"M4 5H20M4 12H20M4 19H20",
		"new":"M12 22V10 M12 17 Q3 18 3 9 Q12 9 12 17 M12 12 Q12 3 21 3 Q21 12 12 12",
		"book":"M12 6Q6 3 2 5V19Q6 17 12 20Q17 17 22 19V5Q16 3 12 6V20",
		"chart":"M3 4V20H21 M6 14L11 9L14 12L21 5",
		"map":"M2 6L9 3L15 6L22 3V18L15 21L9 18L2 21V6 M9 3V18 M15 6V21",
		"focus":"M2 9V3H8 M16 3H22V9 M22 15V21H16 M8 21H2V15 M8 12a4 4 0 1 0 8 0a4 4 0 1 0-8 0",
		"eye":"M2 12 Q12 -3 22 12 Q12 27 2 12 M9 12a3 3 0 1 1 6 0a3 3 0 1 1 -6 0",
		"sun":"M7 12a5 5 0 1 0 10 0a5 5 0 1 0-10 0 M12 1V3M12 21V23M1 12H3M21 12H23M4 4L6 6M18 18L20 20M4 20L6 18M18 6L20 4",
		"switch":"M4 8Q5 2 13 3 Q20 4 21 11 M4 3V9H10 M20 16Q17 22 11 21 Q3 20 3 13 M20 21V15H14",
		"flag":"M6 22V3L19 4L17 9L19 14L6 13",
		"life":"M3 12 C-3 2 10 0 12 7C16 -1 26 4 21 12 L12 21Z",
		"leaf":"M4 16 Q-1 6 21 3 Q20 23 6 19 M3 22 L15 10",
		"fruit":"M12 7 C20 3 25 13 18 20C15 23 13 21 12 21C6 24 1 17 3 10 Q5 5 12 7 M12 7Q9 1 5 2Q8 7 12 7Q13 3 17 2",
		"tree":"M12 20V11 M8 21H16 M8 16C0 16 1 9 5 8 C4 0 18 -1 19 8C24 10 23 16 16 16 M8 10L12 14L16 10",
		"lineage":"M8 3H16V9H8Z M12 9V12M5 16V12H19V16 M2 16H8V21H2Z M16 16H22V21H16Z",
		"brain":"M10 21C6 22 4 19 5 16 C1 15 2 9 5 9Q5 3 9 3L12 5L15 3Q20 3 19 9 C23 10 23 15 19 16Q19 22 14 21L12 19L10 21 M12 5V19M5 16L8 14M19 9L16 11",
		"list":"M3 5H4M3 12H4M3 19H4M9 5H21M9 12H21M9 19H21",
		"clock":"M2 12a10 10 0 1 0 20 0a10 10 0 1 0 -20 0M12 6V12L16 15",
		"hand":"M4 12L8 15L8 5C8 3 11 3 11 5V11V3Q13 1 14 3V11V5Q16 3 17 5V12V8Q20 6 20 9V14Q20 21 14 22H11L3 14Q1 12 4 12Z",
		"check":"M4 11L10 17L21 5","female":"M6 9a6 6 0 1 0 12 0a6 6 0 1 0-12 0 M12 15V22M8 19H16",
		"male":"M3 14a7 7 0 1 0 14 0a7 7 0 1 0-14 0M15 9L22 2M15 2H22V9",
		"hare":"M7 11C1 -1 9 -1 11 9H13C15 -1 23 -1 17 11 C27 25 -3 25 7 11Z M9 15V16 M15 15V16",
		"info":"M2 12a10 10 0 1 0 20 0a10 10 0 1 0-20 0M12 11V17 M12 7V7.1",
		"search":"M3 10a7 7 0 1 0 14 0a7 7 0 1 0-14 0 M15 15L21 21",
		"step":"M4 5L14 12L4 19Z M19 5V19","fold":"M5 15L12 8L19 15",
		"down":"M5 9L12 16L19 9","hamb":"M4 7H20M4 12H20M4 17H20",
		"audio":"M3 9H7L12 4V20L7 15H3ZM16 8Q20 12 16 16M19 5Q26 12 19 19",
		"mute":"M3 9H7L12 4V20L7 15H3ZM16 9L22 15M22 9L16 15"
	}
	for k in shapes:icons[k]=sprite(24,24,path(shapes[k],"none","ffffff",3.6 if k=="pause" else 1.95),3)
	icons.play=sprite(24,24,path("M6 4L20 12L6 20Z","ffffff","ffffff",2),3)
