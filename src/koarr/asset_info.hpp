#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>
#include <map>

#ifdef STANDALONE_DEBUG
#include <iostream>
#define KOA_LOG(msg) std::cout << msg << std::endl
#else
#include <godot_cpp/variant/utility_functions.hpp>
#define KOA_LOG(msg) godot::UtilityFunctions::print(msg)
#endif

namespace KoA {

struct AssetEntry {
    uint32_t id;
    uint8_t tag;
    std::string name;
};

class AssetInfo {
public:
    bool load(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        uint32_t counts[2] = {0, 0};
        file.read(reinterpret_cast<char*>(counts), 8);
        uint32_t total = counts[0] + counts[1];

        for (uint32_t i = 0; i < total; ++i) {
            uint32_t id = 0;
            uint8_t tag = 0;
            uint8_t nameLen = 0;
            
            if (!file.read(reinterpret_cast<char*>(&id), 4)) break;
            if (!file.read(reinterpret_cast<char*>(&tag), 1)) break;
            if (!file.read(reinterpret_cast<char*>(&nameLen), 1)) break;
            
            std::string name(nameLen, '\0');
            if (nameLen > 0) {
                file.read(&name[0], nameLen);
            }
            
            m_assets[id] = {id, tag, name};
        }
        return true;
    }

    const AssetEntry* getAsset(uint32_t id) const {
        auto it = m_assets.find(id);
        if (it != m_assets.end()) return &it->second;
        return nullptr;
    }

    std::string getName(uint32_t id) const {
        const AssetEntry* entry = getAsset(id);
        return entry ? entry->name : "";
    }

    size_t get_count() const {
        return m_assets.size();
    }

private:
    std::map<uint32_t, AssetEntry> m_assets;
};

} // namespace KoA
