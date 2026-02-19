#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/array.hpp>
#include "koarr/fab_parser.hpp"
#include "koarr/symbol_table.hpp"
#include "koarr/batch_parser.hpp"
#include "koarr/asset_info.hpp"

using namespace godot;

class FabManager : public RefCounted {
    GDCLASS(FabManager, RefCounted)

protected:
    static void _bind_methods();

private:
    KoA::SymbolTable m_symbol_table;
    KoA::AssetInfo m_asset_info;
    std::map<std::string, KoA::Batch> m_batches;

public:
    FabManager();
    ~FabManager();

    bool load_symbol_table(const String& p_path);
    bool load_asset_info(const String& p_path);
    bool load_batch(const String& p_name, const String& p_path);
    Dictionary load_fab(const String& p_path);
    Dictionary deep_scan_ids(const String& p_path);
    TypedArray<String> list_fabs(const String& p_dir_path);
    String resolve_symbol(uint32_t p_offset);
    String get_asset_name(uint32_t p_id);
};
