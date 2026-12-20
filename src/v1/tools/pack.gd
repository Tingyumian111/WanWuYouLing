extends SceneTree
## This project contains no imported textures or external data packs.
## Runtime art and audio are generated in memory by the viewer.
const Folder="res://dist/WanWuYouLing/"
const PackPath=Folder+"WanWuYouLing.pck"

func must(code:Error,stage:String)->bool:
	if code==OK:return true
	push_error(stage+": "+error_string(code))
	quit(1)
	return false

func pack_files():
	var p=PCKPacker.new()
	if not must(p.pck_start(PackPath),"create pck"):return false
	if not must(ProjectSettings.save_custom("res://.lab/project.binary"),"project settings"):return false
	if not must(p.add_file("res://project.binary","res://.lab/project.binary"),"project.binary"):return false
	var paths=["res://main.tscn"]
	for group in ["sim","view","examples"]:
		var folder="res://"+group+"/"
		for file in DirAccess.get_files_at(folder):
			if file.ends_with(".gd") or file.ends_with(".wwyl") or file=="trials.json":paths.append(folder+file)
	paths.sort()
	for path in paths:
		if not must(p.add_file(path,path),"pack "+path):return false
	if not must(p.flush(),"flush pack"):return false
	print("Resources included: ",paths.size()+1)
	return true

func notices():
	var f=FileAccess.open(Folder+"Godot-NOTICES.txt",FileAccess.WRITE)
	if not f:return false
	f.store_line("Godot Engine "+str(Engine.get_version_info().string))
	f.store_line("https://godotengine.org")
	f.store_line(Engine.get_license_text())
	for item in Engine.get_copyright_info():
		f.store_line("\n"+item.name)
		for part in item.parts:
			f.store_line("Files: "+", ".join(part.files))
			f.store_line("Copyright: "+"\n".join(part.copyright))
			f.store_line("License: "+part.license)
	var licenses=Engine.get_license_info()
	for k in licenses:f.store_line("\n"+k+"\n"+licenses[k])
	f.close()
	return true

func _initialize():
	for folder in [Folder,"res://.lab"]:
		if not must(DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(folder)),folder):return
	if not pack_files():return
	if not notices():
		push_error("Godot-NOTICES")
		quit(2)
		return
	print("PCK ready ",PackPath)
	quit()
