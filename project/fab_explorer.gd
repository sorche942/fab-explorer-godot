extends Control

@onready var fab_list: ItemList = $VBox/HSplit/FabList
@onready var hierarchy: Tree = $VBox/HSplit/Details/Hierarchy
@onready var log_label: RichTextLabel = $VBox/HSplit/Details/Log
@onready var load_button: Button = $VBox/Toolbar/LoadButton
@onready var renderer: Node3D = $VBox/HSplit/Details/PreviewContainer/SubViewport/Renderer

var fab_mgr: FabManager
var base_dir = "/home/sorche/.local/share/Steam/steamapps/common/Kingdoms of Amalur Re-Reckoning/unpacked/"
var archives = ["patch_0", "DATA_01", "initial_0", "fatesworn"]
var current_archive = "DATA_01"
var symbol_path = base_dir + "patch_0/symbol_table_fab.bin"
var asset_info_path = base_dir + "patch_0/assetinfos.bin"

func _ready() -> void:
	fab_mgr = FabManager.new()
	renderer.set_fab_manager(fab_mgr)
	
	hierarchy.set_column_title(0, "Property")
	hierarchy.set_column_title(1, "Value")
	
	load_button.pressed.connect(_on_load_pressed)
	fab_list.item_selected.connect(_on_fab_selected)
	hierarchy.item_edited.connect(_on_hierarchy_item_edited)
	
	if fab_mgr.load_symbol_table(symbol_path):
		_log("Symbol table loaded.")
	else:
		_log("ERROR: Failed to load symbol table.")
		
	# Load asset info from all archives
	for arch in archives:
		var p = base_dir + arch + "/assetinfos.bin"
		if FileAccess.file_exists(p):
			if fab_mgr.load_asset_info(p):
				_log("Loaded asset info from " + arch)
			else:
				_log("ERROR: Failed to load asset info from " + arch)

func _on_hierarchy_item_edited() -> void:
	var item = hierarchy.get_edited()
	var node_name = item.get_metadata(0)
	if node_name:
		var visible = item.is_checked(0)
		renderer.set_node_visible(node_name, visible)

func _on_load_pressed() -> void:
	var data_dir = base_dir + current_archive + "/"
	_log("Loading FABs from " + data_dir)
	var files = fab_mgr.list_fabs(data_dir)
	fab_list.clear()
	for f in files:
		fab_list.add_item(f)
	_log("Found " + str(files.size()) + " FABs.")

func _on_fab_selected(index: int) -> void:
	var fab_name = fab_list.get_item_text(index)
	var fab_path = base_dir + current_archive + "/" + fab_name
	_log("Selecting FAB: " + fab_name)
	
	var data = fab_mgr.load_fab(fab_path)
	if data.is_empty():
		_log("ERROR: Failed to load " + fab_name)
		return
		
	var deep_assets = fab_mgr.deep_scan_ids(fab_path)
	_update_hierarchy(data, deep_assets)
	
	var visual_filename = fab_name.replace(".fab_bxml", ".fab_visual_data_streamable_bin")
	var found_path = ""
	
	# Search across all archives for the visual data
	for arch in archives:
		var p = base_dir + arch + "/" + visual_filename
		if FileAccess.file_exists(p):
			found_path = p
			break
			
	if found_path != "":
		_log("Found visual data in " + found_path.get_base_dir().get_file())
		renderer.load_fab_tree(data, base_dir, archives, found_path)
	else:
		_log("WARNING: Visual data not found for " + fab_name)
		renderer.load_model("") # fallback

func _update_hierarchy(data: Dictionary, deep_assets: Dictionary) -> void:
	hierarchy.clear()
	var root = hierarchy.create_item()
	root.set_text(0, "FAB Root")
	root.set_text(1, str(data["total_size"]) + " bytes")
	
	var info_node = hierarchy.create_item(root)
	info_node.set_text(0, "Internal Metadata")
	
	var assets_node = hierarchy.create_item(info_node)
	assets_node.set_text(0, "Header Assets (Indices)")
	assets_node.set_text(1, str(data["asset_count"]))
	
	for id in data["assets"]:
		var item = hierarchy.create_item(assets_node)
		item.set_text(0, "Engine ID")
		item.set_text(1, str(id))

	var h_node = hierarchy.create_item(root)
	h_node.set_text(0, "Hierarchical Assets")
	h_node.set_text(1, str(data["refs"].size()))
	h_node.set_collapsed(false)
	
	var h_map = {}
	var submesh_counts = {}
	
	for i in range(data["refs"].size()):
		var ref = data["refs"][i]
		var parent_item = h_node
		if ref["parent"] != -1 and h_map.has(ref["parent"]):
			parent_item = h_map[ref["parent"]]
			
		var item = hierarchy.create_item(parent_item)
		var asset_name = fab_mgr.get_asset_name(ref["id"])
		
		# 1. Setup Checkbox
		item.set_cell_mode(0, TreeItem.CELL_MODE_CHECK)
		item.set_editable(0, true)
		item.set_checked(0, true)
		
		# 2. Type and Name
		var type_tag = ""
		var sub_idx = ref["submesh"]
		
		if asset_name != "":
			if asset_name.ends_with(".mat_bxml"): type_tag = "[Material] "
			elif asset_name.ends_with(".anm_bxml"): type_tag = "[Anim] "
			elif asset_name.ends_with(".shader_bxml"): type_tag = "[Shader] "
			elif asset_name.ends_with(".dds"): type_tag = "[Texture] "
			elif asset_name.ends_with(".fab_bxml"): type_tag = "[Sub-FAB] "
		
		if sub_idx != -1:
			type_tag += "[Mesh] "
			if submesh_counts.has(sub_idx):
				type_tag = "[LOD/Instance] " + type_tag
			submesh_counts[sub_idx] = submesh_counts.get(sub_idx, 0) + 1
		elif type_tag == "":
			type_tag = "[Group/Logic] "
			
		var display_name = ""
		if asset_name != "":
			display_name = asset_name
		elif ref["id"] != 0:
			display_name = "ID: %d" % ref["id"]
		else:
			display_name = "Node_%d" % i
			
		item.set_text(0, type_tag + display_name)
		
		# 3. Details
		var detail = ""
		if sub_idx != -1:
			detail = "Submesh: %d" % sub_idx
		elif ref["id"] != 0:
			detail = "ID: %d" % ref["id"]
		item.set_text(1, detail)
		
		# 4. Metadata for Renderer
		item.set_metadata(0, "Node_%d_%d" % [i, ref["id"]])
		
		h_map[i] = item

	var resolved_node = hierarchy.create_item(root)
	resolved_node.set_text(0, "Resolved Game Assets")
	resolved_node.set_text(1, str(deep_assets.size()))
	resolved_node.set_collapsed(true)
	
	for id in deep_assets:
		var item = hierarchy.create_item(resolved_node)
		item.set_text(0, deep_assets[id])
		item.set_text(1, "ID: " + str(id))

func _log(text: String) -> void:
	log_label.text += "\n" + text
	print(text)
