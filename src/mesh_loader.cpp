#include "mesh_loader.h"
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <fstream>
#include <vector>

void MeshLoader::_bind_methods() {
    ClassDB::bind_method(D_METHOD("load_mesh", "path"), &MeshLoader::load_mesh);
}

MeshLoader::MeshLoader() {}
MeshLoader::~MeshLoader() {}

Ref<ArrayMesh> MeshLoader::load_mesh(const String& p_path) {
    std::ifstream file(p_path.utf8().get_data(), std::ios::binary);
    if (!file.is_open()) {
        UtilityFunctions::printerr("Failed to open mesh file: ", p_path);
        return nullptr;
    }

    uint32_t numTotal = 0;
    uint32_t numVBs = 0;
    uint32_t numIBs = 0;
    
    file.read(reinterpret_cast<char*>(&numTotal), 4);
    file.read(reinterpret_cast<char*>(&numVBs), 4);
    file.read(reinterpret_cast<char*>(&numIBs), 4);
    
    // Heuristic: If numVBs is too large, it might be an old single-section file
    uint32_t startOffset = 12;
    if (numVBs == 0 || numVBs > 100) {
        numTotal = 1;
        numVBs = 1;
        numIBs = 1;
        startOffset = 0;
    }

    UtilityFunctions::print("MeshLoader: Total=", (int64_t)numTotal, " VBs=", (int64_t)numVBs, " IBs=", (int64_t)numIBs);

    struct VertexBuffer {
        uint32_t stride;
        uint32_t count;
        std::vector<uint8_t> data;
    };
    std::vector<VertexBuffer> vbs(numVBs);

    file.seekg(startOffset);
    for (uint32_t i = 0; i < numVBs; ++i) {
        file.read(reinterpret_cast<char*>(&vbs[i].stride), 4);
        file.seekg(file.tellg() + (std::streamoff)4); // Skip stride repeat
        file.read(reinterpret_cast<char*>(&vbs[i].count), 4);
        
        vbs[i].data.resize(vbs[i].stride * vbs[i].count);
        file.read(reinterpret_cast<char*>(vbs[i].data.data()), vbs[i].data.size());
        
        UtilityFunctions::print("MeshLoader: VB ", (int64_t)i, " Stride=", (int64_t)vbs[i].stride, " Count=", (int64_t)vbs[i].count);
    }

    Ref<ArrayMesh> mesh;
    mesh.instantiate();

    // Read Index Buffers
    for (uint32_t i = 0; i < numIBs; ++i) {
        uint32_t indexCount = 0;
        if (!file.read(reinterpret_cast<char*>(&indexCount), 4)) break;
        
        UtilityFunctions::print("MeshLoader: IB ", (int64_t)i, " IndexCount=", (int64_t)indexCount);

        PackedInt32Array indices;
        if (indexCount > 0 && indexCount < 2000000) {
            indices.resize(indexCount);
            std::vector<uint16_t> indexData(indexCount);
            file.read(reinterpret_cast<char*>(indexData.data()), indexCount * 2);
            for (uint32_t j = 0; j < indexCount; ++j) {
                indices[j] = indexData[j];
            }
        }

        // Associate with a VB. If numVBs == 1, use VB0. Otherwise try to match 1:1.
        uint32_t vbIdx = (numVBs == 1) ? 0 : (i % numVBs);
        const auto& vb = vbs[vbIdx];

        PackedVector3Array vertices;
        PackedVector2Array uvs;
        vertices.resize(vb.count);
        uvs.resize(vb.count);

        for (uint32_t j = 0; j < vb.count; ++j) {
            const float* pos = reinterpret_cast<const float*>(&vb.data[j * vb.stride]);
            vertices[j] = Vector3(pos[0], pos[1], pos[2]);
            
            const float* uv = reinterpret_cast<const float*>(&vb.data[j * vb.stride + 12]);
            uvs[j] = Vector2(uv[0], 1.0f - uv[1]);
        }

        Array meshArrays;
        meshArrays.resize(Mesh::ARRAY_MAX);
        meshArrays[Mesh::ARRAY_VERTEX] = vertices;
        meshArrays[Mesh::ARRAY_TEX_UV] = uvs;
        if (indices.size() > 0) {
            meshArrays[Mesh::ARRAY_INDEX] = indices;
        }

        mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, meshArrays);
    }

    return mesh;
}
