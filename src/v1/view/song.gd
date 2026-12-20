extends RefCounted
## Optional miniature synthesizer. No external audio files or network requests.
var host
var tones={}
var voices=[]
var index=0
var next_at=0.0
var rng=RandomNumberGenerator.new()
func setup(parent):
	host=parent
	rng.seed=27
	for i in 6:
		var player=AudioStreamPlayer.new()
		host.add_child(player)
		voices.append(player)
	for k in ["press","eat","hatch","jump","bird","note","mark"]:
		tones[k]=sound(k)
func sound(name:String):
	var hz=22050
	var duration={"press":.085,"eat":.19,"hatch":.65,"jump":.15,"bird":1.05,"note":1.55,"mark":.32}[name]
	var n=roundi(duration*hz)
	var data=PackedByteArray()
	data.resize(n*2)
	for i in n:
		var t=i/float(hz)
		var u=i/float(n)
		var amp=minf(1,t*130)*minf(1,(duration-t)*20)
		var sample=0.0
		match name:
			"press":sample=sin(TAU*(810-310*u)*t)*exp(-u*6.0)
			"eat":sample=(sin(TAU*t*(490+u*195))+sin(TAU*t*(735+u*100))*.35)*exp(-u*5)
			"hatch":
				for j in [0,1,2]:
					var s=t-j*.095
					if s>0:sample+=sin(TAU*s*[523.25,659.25,784][j])*exp(-s*7)*.47*minf(s*100,1)
			"jump":sample=sin(TAU*t*(300+u*220))*sin(u*PI)
			"bird":
				for j in 3:
					var s=t-[.0,.164,.392][j]
					if s>0 and s<.112:sample+=sin(TAU*s*(1750+300*j+sin(s*24)*300))*sin(s*PI/.112)*.28
			"note":sample=(sin(TAU*392*t)+.4*sin(TAU*784*t)+.32*sin(TAU*588*t))*exp(-3.4*t)*.52
			"mark":sample=sin(TAU*1046.5*t)*exp(-u*5)*.8
		data.encode_s16(i*2,clampi(roundi(sample*amp*26000),-32767,32767))
	var wav=AudioStreamWAV.new()
	wav.format=AudioStreamWAV.FORMAT_16_BITS
	wav.mix_rate=hz
	wav.data=data
	return wav
func play(k:String,gain=-19.0,pitch=1.0):
	if not host.audio_on:return
	var p=voices[index]
	index=(index+1)%voices.size()
	p.stream=tones[k]
	p.pitch_scale=pitch
	p.volume_db=gain
	p.play()
func tick(t):
	if t>next_at and host.audio_on:
		next_at=t+rng.randf_range(4,10)
		if rng.randf()<.55:play("bird",-23,rng.randf_range(.8,1.2))
		else:play("note",-24,[.67,.75,.89,1.0,1.12,1.34,1.5][rng.randi()%7])
