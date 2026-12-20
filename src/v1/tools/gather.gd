extends SceneTree
## Collect self-contained local tables and a UTF-8 spreadsheet. Run after trials.
const E=preload("res://sim/experiments.gd")
var labels=["组别","种子","目标日数","步数","实际模拟日数","初代数","存活","灵树","地面灵果","累计出生","累计死亡","受伤死亡","精神耗尽死亡","衰老死亡","最高世代","进食次数","无先天咬果规则的进食次数","孕育次数","经验写入数","传承咬果生效次数","发芽数","种群峰值","亲代新学咬果规则传下且生效","早期经验跨代生效","存活母系数","运行秒数"]
func stop(msg):
	push_error(msg)
	quit(1)
func _initialize():
	var data={}
	var lines=[PackedStringArray(labels)]
	var total=0
	for group in 3:
		for mode in E.SERIES[group]:
			var f=FileAccess.open("res://.lab/"+mode+".csv",FileAccess.READ)
			if not f:return stop("Missing data "+mode)
			var fields=f.get_csv_line()
			if fields.size()!=labels.size():return stop("column count "+mode)
			var rows=[]
			while f.get_position()<f.get_length():
				var row=f.get_csv_line()
				if row.size()<2:continue
				if row.size()!=fields.size():return stop("incomplete row")
				var rec={}
				for i in range(1,fields.size()):rec[fields[i]]=float(row[i]) if row[i].contains(".") else int(row[i])
				if rec.target_days!=E.DAYS[group] or rec.seed!=E.FIRST[group]+rows.size() or mode!=row[0]:return stop("Unexpected seed or duration "+mode)
				if rec.start+rec.born!=rec.dead+rec.alive or rec.old_age+rec.hunger+rec.injury!=rec.dead:return stop("Population balance")
				if rec.ticks!=rec.target_days*144 and rec.alive!=0:return stop("Early stop "+mode)
				row[0]=E.NAMES[mode]
				lines.append(row)
				rows.append(rec)
				total+=1
			if rows.size()!=E.N[group]:return stop("Incomplete "+mode)
			data[mode]=rows
	var json=FileAccess.open(E.SOURCE,FileAccess.WRITE)
	json.store_string(JSON.stringify(data,"\t"))
	json.close()
	var out=FileAccess.open("res://docs/生态实验数据.csv",FileAccess.WRITE)
	out.store_string(String.chr(65279))
	for row in lines:out.store_csv_line(row)
	out.close()
	print("Validated ",total," runs across ",data.size()," groups")
	quit()
