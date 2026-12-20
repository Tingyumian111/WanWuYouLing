extends "res://view/main.gd"
## The video uses the actual renderer and simulations. Measurements in the end
## card are computed from the initial population and the two shipped samples.
var stage=0
var section=0.0
var display_counts=[]
func fill_numbers():
	for pool in [w.s.live.values(),World.example_stock(100).members,World.example_stock(365).members]:
		var n=0
		for r in pool:
			if r.genes.any(func(h):return h.k==S.FRUIT and h.c==S.ANY and h.a==S.BITE):n+=1
		display_counts.append([n,pool.size()])
func _draw():
	super._draw()
	if not stage or w.s.is_empty():return
	var cx=W*.5
	if stage==1:
		var base=H-209
		rect(0,base-32,W,245,Color("0c2a2bea"))
		pic(art.crest,Vector2(cx-172,base+15),Vector2.ONE*43)
		txt("万物有灵",cx-139,base+13,24,MINT,serif)
		txt("生态实录     /     种子 73129",cx+94,base+13,17,Color("bcdccb"),bold,1)
		txt("母亲学会的事，能成为女儿的本能吗？",cx,base+85,41,PAPER,bold,1)
		txt("两代灵兔    ·    一条觅食规则    ·    全程无人工接管",cx,base+153,21,Color("f7dba8"),font,1)
	else:
		rect(0,0,W,H,Color("0c2a2b6c"))
		var base=(H-465)*.50
		rect(cx-509,base+12,1018,462,Color("0b291e42"),25)
		rect(cx-511,base,1022,464,Color("102e2efb"),24,Color("7daba0"))
		pic(art.crest,Vector2(cx-438,base+60),Vector2.ONE*52)
		txt("万物有灵   /   种子 73129",cx-395,base+60,20,MINT,bold)
		txt("先天规则 · 灵果 → 撕咬",cx+452,base+60,18,SUN,bold,2)
		line(cx-455,base+106,cx+455,base+106,Color("37564d"))
		txt("还有多少只兔子，天生就有这一条？",cx,base+159,33,PAPER,bold,1)
		for i in 3:
			var x=cx+(i-1)*298
			var d=display_counts[i]
			txt(["初代","100 日后","365 日后"][i],x,base+221,18,PALE,bold,1)
			txt("%d / %d"%d,x,base+278,38,PAPER,bold,1)
			rect(x-108,base+321,216,10,Color("355852"),5)
			var progress=clampf((section-i*.17)*1.55,0,1)
			rect(x-108,base+321,216*progress*d[0]/float(d[1]),10,[SUN,MINT,MINT][i],5)
		txt("分母为当时的存活数。这里只统计相同行为，不限于第 1478 号规则的后代。",cx,base+394,18,Color("d0e4d4"),font,1)
