#include "fab_manager.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

FabManager::FabManager() {}
FabManager::~FabManager() {}

void FabManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("load_symbol_table", "path"), &FabManager::load_symbol_table);
    ClassDB::bind_method(D_METHOD("load_asset_info", "path"), &FabManager::load_asset_info);
    ClassDB::bind_method(D_METHOD("load_batch", "name", "path"), &FabManager::load_batch);
    ClassDB::bind_method(D_METHOD("load_fab", "path"), &FabManager::load_fab);
    ClassDB::bind_method(D_METHOD("deep_scan_ids", "path"), &FabManager::deep_scan_ids);
    ClassDB::bind_method(D_METHOD("list_fabs", "dir_path"), &FabManager::list_fabs);
    ClassDB::bind_method(D_METHOD("resolve_symbol", "offset"), &FabManager::resolve_symbol);
    ClassDB::bind_method(D_METHOD("get_asset_name", "id"), &FabManager::get_asset_name);
}

TypedArray<String> FabManager::list_fabs(const String& p_dir_path) {
    TypedArray<String> list;
    fs::path dir(p_dir_path.utf8().get_data());
    if (fs::exists(dir) && fs::is_directory(dir)) {
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".fab_bxml") {
                list.push_back(String(entry.path().filename().string().c_str()));
            }
        }
    }
    return list;
}

bool FabManager::load_symbol_table(const String& p_path) {
    return m_symbol_table.load(p_path.utf8().get_data());
}

bool FabManager::load_batch(const String& p_name, const String& p_path) {
    KoA::Batch batch;
    if (batch.load(p_path.utf8().get_data())) {
        m_batches[p_name.utf8().get_data()] = batch;
        return true;
    }
    return false;
}

Dictionary FabManager::load_fab(const String& p_path) {
    KoA::Fab fab;
    Dictionary dict;
    if (!fab.load(p_path.utf8().get_data())) {
        return dict;
    }

    const auto& header = fab.getHeader();
    dict["total_size"] = header.totalSize;
    dict["asset_count"] = header.assetCount;

    UtilityFunctions::print("FAB: ", p_path);
    UtilityFunctions::print("  Section 2 (Assets?): ", (int64_t)header.assetSectionOff);
    UtilityFunctions::print("  Section 3 (Children?): ", (int64_t)header.section3Off);
    UtilityFunctions::print("  Section 4 (Properties?): ", (int64_t)header.section4Off);
    UtilityFunctions::print("  Section 5: ", (int64_t)header.section5Off);
    UtilityFunctions::print("  Section 6: ", (int64_t)header.section6Off);
    UtilityFunctions::print("  Section 7: ", (int64_t)header.section7Off);

    Array assets;
    for (uint32_t id : fab.getAssets()) {
        assets.push_back(id);
    }
    dict["assets"] = assets;

    Array refs;
    for (const auto& ref : fab.getRefs()) {
        Dictionary rd;
        rd["id"] = ref.resourceId;
        rd["parent"] = ref.parentIndex;
        rd["submesh"] = ref.submeshIndex;
        
        Vector3 pos(ref.transform.position.x, ref.transform.position.y, ref.transform.position.z);
        Quaternion rot(ref.transform.rotation.x, ref.transform.rotation.y, ref.transform.rotation.z, ref.transform.rotation.w);
        float s = ref.transform.scale;

        // Validation
        if (!pos.is_finite()) pos = Vector3(0, 0, 0);
        if (!rot.is_finite() || rot.length_squared() < 0.001f) rot = Quaternion(0, 0, 0, 1);
        if (!std::isfinite(s) || std::abs(s) < 0.0001f) s = 1.0f;

        rd["pos"] = pos;
        rd["rot"] = rot;
        rd["scale"] = s;
        
        refs.push_back(rd);
    }
    dict["refs"] = refs;

    return dict;
}

Dictionary FabManager::deep_scan_ids(const String& p_path) {
    Dictionary results;
    std::ifstream file(p_path.utf8().get_data(), std::ios::binary);
    if (!file.is_open()) return results;

    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(size);
    file.read(reinterpret_cast<char*>(buffer.data()), size);

    int matches = 0;
    for (size_t i = 0; i <= size - 4; ++i) {
        uint32_t id = *reinterpret_cast<uint32_t*>(&buffer[i]);
        // Heuristic: valid resource IDs are usually within a specific range
        if (id > 1000 && id < 10000000) {
            const KoA::AssetEntry* entry = m_asset_info.getAsset(id);
            if (entry) {
                results[id] = String(entry->name.c_str());
                matches++;
            }
        }
    }
    UtilityFunctions::print("DeepScan: Found ", (int64_t)matches, " valid asset references in file.");
    return results;
}

String FabManager::resolve_symbol(uint32_t p_offset) {
    return String(m_symbol_table.getSymbol(p_offset).c_str());
}

bool FabManager::load_asset_info(const String& p_path) {
    bool success = m_asset_info.load(p_path.utf8().get_data());
    return success;
}

String FabManager::get_asset_name(uint32_t p_id) {
    return String(m_asset_info.getName(p_id).c_str());
}
