extends Node3D

@onready var pivot: Node3D = $Pivot
@onready var mesh_instance: MeshInstance3D = $Pivot/MeshInstance3D
@onready var camera: Camera3D = $Camera3D

var rotate_speed: float = 0.005
var zoom_speed: float = 0.1
var pan_speed: float = 0.01

var is_rotating: bool = false
var is_panning: bool = false

var fab_mgr: FabManager

func _ready() -> void:
	camera.far = 50000.0
	camera.look_at(pivot.global_position)

func set_fab_manager(mgr: FabManager) -> void:
	fab_mgr = mgr

func load_model(visual_data_path: String) -> void:
	# Fallback for when no FAB data is available, just load a single mesh
	for child in pivot.get_children():
		child.queue_free()
		
	if visual_data_path == "": return
	
	var loader = MeshLoader.new()
	var mesh = loader.load_mesh(visual_data_path)
	if mesh:
		var mi = MeshInstance3D.new()
		mi.mesh = mesh
		mi.material_override = load("res://placeholder_material.tres")
		pivot.add_child(mi)
		
		var aabb = mesh.get_aabb()
		pivot.position = -aabb.get_center()
		camera.position = Vector3(0, aabb.size.length() * 0.5, aabb.size.length() * 1.5)
		camera.look_at(Vector3.ZERO)

func load_fab_tree(fab_data: Dictionary, base_dir: String, archives: Array, main_visual_path: String = "") -> void:
	for child in pivot.get_children():
		child.queue_free()
		
	var main_mesh: ArrayMesh = null
	if main_visual_path != "":
		var loader = MeshLoader.new()
		main_mesh = loader.load_mesh(main_visual_path)
		if main_mesh:
			print("Renderer: Loaded main mesh with ", main_mesh.get_surface_count(), " surfaces.")
			var aabb = main_mesh.get_aabb()
			if aabb.size.length() > 0.001:
				pivot.position = -aabb.get_center()
				camera.position = Vector3(0, aabb.size.length() * 0.5, aabb.size.length() * 1.5)
				camera.look_at(Vector3.ZERO)
			else:
				pivot.position = Vector3.ZERO
				camera.position = Vector3(0, 10, 30)
				camera.look_at(Vector3.ZERO)

	var nodes = []
	for i in range(fab_data["refs"].size()):
		var ref = fab_data["refs"][i]
		var node = Node3D.new()
		node.name = "Node_%d_%d" % [i, ref["id"]]
		node.position = ref["pos"]
		node.quaternion = ref["rot"]
		var s = ref["scale"]
		node.scale = Vector3(s, s, s)
		nodes.append(node)
		
		# 1. Main Mesh Submesh Mapping
		var sub_idx = ref["submesh"]
		if main_mesh and sub_idx != -1 and sub_idx < main_mesh.get_surface_count():
			var mi = MeshInstance3D.new()
			mi.mesh = ArrayMesh.new()
			var arrays = main_mesh.surface_get_arrays(sub_idx)
			mi.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
			mi.material_override = load("res://placeholder_material.tres")
			mi.name = "Submesh_%d" % sub_idx
			node.add_child(mi)
		
		# 2. External Resource Discovery
		if ref["id"] != 0 and fab_mgr:
			var asset_name = fab_mgr.get_asset_name(ref["id"])
			if asset_name != "" and asset_name.ends_with(".fab_bxml"):
				var sub_fab_path = ""
				for arch in archives:
					var p = base_dir + arch + "/" + asset_name
					if FileAccess.file_exists(p):
						sub_fab_path = p
						break
				if sub_fab_path != "":
					var sub_data = fab_mgr.load_fab(sub_fab_path)
					if not sub_data.is_empty():
						var sub_vis = sub_fab_path.replace(".fab_bxml", ".fab_visual_data_streamable_bin")
						_load_sub_tree(node, sub_data, base_dir, archives, sub_vis)
			elif ref["id"] > 1000:
				var visual_filename = "%d.fab_visual_data_streamable_bin" % ref["id"]
				var found_p = ""
				for arch in archives:
					var p = base_dir + arch + "/" + visual_filename
					if FileAccess.file_exists(p):
						found_p = p
						break
				if found_p != "":
					var loader = MeshLoader.new()
					var mesh = loader.load_mesh(found_p)
					if mesh:
						var mi = MeshInstance3D.new()
						mi.mesh = mesh
						mi.material_override = load("res://placeholder_material.tres")
						mi.name = "Mesh_%d" % ref["id"]
						node.add_child(mi)

	for i in range(fab_data["refs"].size()):
		var ref = fab_data["refs"][i]
		var node = nodes[i]
		if ref["parent"] != -1 and ref["parent"] < nodes.size() and ref["parent"] != i:
			nodes[ref["parent"]].add_child(node)
		else:
			pivot.add_child(node)
	
	print("Renderer: Assembled tree with ", nodes.size(), " nodes.")

func _load_sub_tree(parent_node: Node3D, fab_data: Dictionary, base_dir: String, archives: Array, visual_path: String) -> void:
	var sub_mesh: ArrayMesh = null
	if FileAccess.file_exists(visual_path):
		var loader = MeshLoader.new()
		sub_mesh = loader.load_mesh(visual_path)

	var sub_nodes = []
	for i in range(fab_data["refs"].size()):
		var ref = fab_data["refs"][i]
		var node = Node3D.new()
		node.name = "SubNode_%d_%d" % [i, ref["id"]]
		node.position = ref["pos"]
		node.quaternion = ref["rot"]
		var s = ref["scale"]
		node.scale = Vector3(s, s, s)
		sub_nodes.append(node)
		
		var sub_idx = ref["submesh"]
		if sub_mesh and sub_idx != -1 and sub_idx < sub_mesh.get_surface_count():
			var mi = MeshInstance3D.new()
			mi.mesh = ArrayMesh.new()
			var arrays = sub_mesh.surface_get_arrays(sub_idx)
			mi.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
			mi.material_override = load("res://placeholder_material.tres")
			node.add_child(mi)
			
	for i in range(fab_data["refs"].size()):
		var ref = fab_data["refs"][i]
		var node = sub_nodes[i]
		if ref["parent"] != -1 and ref["parent"] < sub_nodes.size() and ref["parent"] != i:
			sub_nodes[ref["parent"]].add_child(node)
		else:
			parent_node.add_child(node)

func set_node_visible(node_name: String, visible: bool) -> void:
	var node = pivot.find_child(node_name, true, false)
	if node:
		node.visible = visible

func _input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_RIGHT:
			is_rotating = event.pressed
		elif event.button_index == MOUSE_BUTTON_MIDDLE:
			is_panning = event.pressed
		elif event.button_index == MOUSE_BUTTON_WHEEL_UP:
			camera.position -= camera.transform.basis.z * camera.position.length() * zoom_speed
		elif event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			camera.position += camera.transform.basis.z * camera.position.length() * zoom_speed

	if event is InputEventMouseMotion:
		if is_rotating:
			pivot.rotate_y(-event.relative.x * rotate_speed)
			pivot.rotate_object_local(Vector3.RIGHT, -event.relative.y * rotate_speed)
		elif is_panning:
			var up = camera.transform.basis.y
			var right = camera.transform.basis.x
			camera.position += (right * -event.relative.x + up * event.relative.y) * pan_speed
