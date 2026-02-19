#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <fstream>
#include <vector>

using namespace godot;

class MeshLoader : public RefCounted {
    GDCLASS(MeshLoader, RefCounted)

protected:
    static void _bind_methods();

public:
    MeshLoader();
    ~MeshLoader();

    Ref<ArrayMesh> load_mesh(const String& p_path);
};
