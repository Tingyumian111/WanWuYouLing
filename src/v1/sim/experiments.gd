extends RefCounted
## Display presets and command-line trials share the same switches and samples.
const S=preload("res://sim/spec.gd")
const World=preload("res://sim/world.gd")
const SOURCE="res://examples/trials.json"
const SERIES=[
	["full","unlearned","innate","random","eternal","solo"],
	["wild","rules100","traits100","stock100","stock365"],
	["extended"]]
const NAMES={
	"full":"全部开启","unlearned":"关闭经验传承","innate":"关闭后天学习",
	"random":"后代重新随机","eternal":"关闭自然衰老","solo":"单亲繁殖","extended":"默认规则",
	"wild":"全新随机","rules100":"百日 · 仅规则","traits100":"百日 · 仅数值",
	"stock100":"百日 · 全部","stock365":"周年 · 全部"}
const TIPS={
	"full":"默认设置。幼兔有机会继承亲代的一条后天经验。",
	"unlearned":"保留各自的学习能力，后天经验无法写入幼兔的先天规则。",
	"innate":"关闭后天学习和经验传承，继续探索并保留跨代遗传与变异。",
	"random":"子代的规则和数值都重新随机，仍可在一生中学习。",
	"eternal":"老兔的精神力上限不再下降，老树也不再自然枯萎。",
	"solo":"单亲承担 80 点精神力，无需另一只兔子的邀请与同意。",
	"extended":"默认设置延长至 365 日。前三个种子与百日对照相同。",
	"wild":"随机生成灵兔。各组同一种子的地形、食物和初始位置一致。",
	"rules100":"只复制先天行为规则，身体与学习、求偶等数值倾向重新随机。",
	"traits100":"只复制身体与各项数值倾向，先天行为规则重新随机。",
	"stock100":"原谷度过 100 日后的 159 只存活灵兔，仅复制其先天特征。",
	"stock365":"原谷度过 365 日后的 24 只存活灵兔，循环抽样补足 200 只。"}
const DAYS=[100,40,365]
const N=[6,6,3]
const FIRST=[73129,81001,73129]

static func settings(mode:String,seed0:int)->Dictionary:
	var cfg={"seed":seed0}
	match mode:
		"innate":cfg.merge({"learning":false,"imprint":false})
		"solo":cfg.merge({"sexual":false})
		"unlearned":cfg.merge({"imprint":false})
		"random":cfg.merge({"generations":false,"mutation":false,"imprint":false})
		"eternal":cfg.merge({"aging":false})
	var source=3 if mode=="stock365" else (2 if mode in ["stock100","traits100","rules100"] else 0)
	var part=2 if mode=="traits100" else (1 if mode=="rules100" else 0)
	return {"cfg":S.clamp_config(cfg),"source":source,"part":part}

static func make_stock(source:int,part:int,world=null)->Dictionary:
	var stock={}
	if source==1 and world!=null:stock=world.gene_pool()
	elif source>1:stock=World.example_stock(100 if source==2 else 365)
	if stock and part:stock.part=["both","rules","traits"][part]
	return stock

static func data()->Dictionary:
	if not FileAccess.file_exists(SOURCE):return {}
	var result=JSON.parse_string(FileAccess.get_file_as_string(SOURCE))
	return result if result is Dictionary else {}
