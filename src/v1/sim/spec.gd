extends RefCounted
## Species limits. Physical constants and time are independent of the viewer's frame rate.
const SIDE = 300.0
const HZ = 6
const DT = 1.0 / HZ
const STEP = 3
const DAY = 24 * HZ
const CELL = 24.0
const SLOTS = 8
const LESSONS = 16
const MAX_RABBITS = 1300
const DEFAULT = {"seed":73129,"rabbits":200,"trees":80,"fruit":400,"rocks":60,
	"aging":true,"learning":true,"imprint":true,"mutation":true,"sexual":true,
	"rain":1.0,"generations":true}
enum {EMPTY, FRUIT, TRUNK, STONE, SAME, OTHER, SOUND, INVITE}
enum {REST, GO, DASH, LEFT, RIGHT, AWAY, JUMP, BITE, ASK, YES, NO, GIFT}
enum {ANY, NEAR, FAR, LOW, HURT, HEAVY, RED, OLD, BLOCKED, FULL, NEWBORN}
const CUES = ["四周","灵果","灵树","岩石","同性","异性","声音","邀约"]
const ACTIONS = ["停留","走近","奔向","左转","右转","远离","跳跃","撕咬","求偶","接受","拒绝","传灵"]
const CONDITIONS = ["不限","近处","远处","自己饥饿","自身受伤","大型","红色","灰紫色","碰壁","精神充沛","幼年"]
const SEX = ["雌","雄"]
const SOURCE = ["初生","父系","母系","变异","自学","传承"]
const LIMITS = {"vital":[86.0,145.0],"spirit":[100.0,140.0],"power":[21.0,42.0],
	"speed":[3.3,5.4],"eye":[15.0,23.0],"ear":[9.0,22.0],"life":[27.0,44.0],
	"curious":[0.08,0.48],"study":[0.35,1.0],"court":[0.12,0.95],
	"twins":[0.04,0.96],"save":[0.02,0.98],"bulk":[0.8,1.18]}
static func num(id:int)->String:
	return "#%04d"%id
static func date(tick:int)->String:
	return "第 %d 日"% (1+tick/DAY)
static func clock(tick:int)->String:
	return "%02d:%02d"%[(tick%DAY)/HZ,((tick%HZ)*60)/HZ]
static func stamp(tick:int)->String:
	return "%d日 %s"%[1+tick/DAY,clock(tick)]
static func caption(g:Dictionary)->String:
	var cond:String=CONDITIONS[g.c]
	return CUES[g.k]+("·"+cond if g.c else "")+" → "+ACTIONS[g.a]
static func key(p:Vector2)->int:
	return floori(p.x/CELL) + 32*floori(p.y/CELL)
const OFFSETS = [-33,-32,-31,-1,0,1,31,32,33]
static func pos(rng:RandomNumberGenerator,edge=4.0)->Vector2:
	return Vector2(rng.randf_range(edge,SIDE-edge),rng.randf_range(edge,SIDE-edge))
static func safe(p:Vector2,edge=0.8)->Vector2:
	return p.clamp(Vector2(edge,edge),Vector2(SIDE-edge,SIDE-edge))
static func clamp_config(opts:Dictionary)->Dictionary:
	var c=DEFAULT.duplicate()
	for k in c:
		if opts.has(k): c[k]=opts[k]
	c.seed=clampi(c.seed,1,99999999)
	c.rabbits=clampi(c.rabbits,0,600)
	c.trees=clampi(c.trees,0,180)
	c.fruit=clampi(c.fruit,0,1200)
	c.rocks=clampi(c.rocks,0,160)
	c.rain=clampf(c.rain,0.0,4.0)
	return c
static func age(r:Dictionary,t:int)->float:
	return float(t-r.born)/DAY
static func height_of(r:Dictionary)->float:
	return maxf(0.0,r.z)
static func is_adult(r:Dictionary)->bool:
	return r.growth>=1.0
static func ready(r:Dictionary,t:int)->bool:
	return r.growth>=1.0 and r.cool<=t and not r.red and r.preg.is_empty() and r.mp>=(34.0 if r.sex else 54.0)
static func stage(r:Dictionary)->String:
	if r.dead>0: return "已故"
	if r.growth<1: return "幼年"
	if r.old: return "老年"
	if not r.preg.is_empty():return "孕育"
	return "成年"
static func litter(r:Dictionary)->int:
	return r.preg.size()
static func base_cost(g:Dictionary)->float:
	return 0.10*(0.20+0.25*g.vital/115.0+0.18*g.power/31.0+0.2*g.speed/4.3+0.17*g.bulk)
static func reach(r:Dictionary)->float:
	return 0.68+r.size
static func jump_cap(r:Dictionary)->float:
	return clampf(1.19*r.power/30.0/r.g.bulk,0.48,1.65)
static func jump_cost(r:Dictionary)->float:
	return 1.4*r.size*jump_cap(r)
static func alive_body(r:Dictionary)->bool:
	return r.hp>0 and r.mp>0 and r.dead==0
