extends RefCounted
## All bodies use the same species limits. Genes are residual actor biases,
## never memories, weights from unaligned networks or scripted reflexes.
const ACTION_COUNT=38
static func species()->Dictionary:
	return {"vital":115.0,"spirit":120.0,"power":31.0,"speed":4.3,"bulk":1.0,
		"eye":20.0,"ear":16.0,"life":36.0}

static func initial(rng:RandomNumberGenerator)->PackedFloat32Array:
	var a=PackedFloat32Array()
	for i in ACTION_COUNT:a.append(clampf(rng.randfn(0,.21),-.85,.85))
	return a

static func child(w,m:Dictionary,f:Dictionary,_id:int)->Dictionary:
	var a=PackedFloat32Array()
	if w.s.cfg.generations:
		for i in ACTION_COUNT:
			var v:float=m.bias[i] if w.rng.randf()<.5 else f.bias[i]
			if w.s.cfg.mutation and w.rng.randf()<.10:v+=w.rng.randfn(0,.14)
			a.append(clampf(v,-.85,.85))
	else:a=initial(w.rng)
	return {"g":species(),"bias":a}
