#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include "material_parser.hpp"
#include "texture_parser.hpp"

namespace KoA {

struct Vector3 {
    float x, y, z;
};

struct Quaternion {
    float x, y, z, w;
};

struct Transform {
    Vector3 position;
    Quaternion rotation;
    float scale;
};

struct ResourceRef {
    uint32_t resourceId;
    int32_t parentIndex; // Index into m_refs, or -1 for root
    int32_t submeshIndex; // Index into visual data surfaces, or -1
    Transform transform;
};

struct FabProperty {
    uint32_t keySymbolOffset; // Offset into symbol_table_fab.bin
    uint32_t type;             // Guessed type ID
    std::vector<uint8_t> rawValue;
};

class Fab {
public:
    struct Header {
        uint32_t totalSize;        // Offset 0x00
        uint32_t magic;           // Offset 0x04, '30SE'
        uint32_t totalSizeRepeat;  // Offset 0x08
        uint32_t reserved;         // Offset 0x0C, usually 0
        uint32_t assetSectionOff;  // Offset 0x10
        uint32_t assetCount;       // Offset 0x14
        uint32_t unknownId;        // Offset 0x18
        uint32_t section2Off;      // Offset 0x1C
        uint32_t section3Off;      // Offset 0x20
        uint32_t section4Off;      // Offset 0x24
        uint32_t section5Off;      // Offset 0x28
        uint32_t section6Off;      // Offset 0x2C
        uint32_t section7Off;      // Offset 0x30
    };

    Fab() = default;

    bool load(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) return false;

        file.read(reinterpret_cast<char*>(&m_header), sizeof(Header));
        if (m_header.magic != 0x45533033) { // 'ES03' in LE
            std::cerr << "Invalid Fab magic: " << std::hex << m_header.magic << std::endl;
            return false;
        }

        // Initialize refs
        m_refs.clear();
        for (uint32_t i = 0; i < m_header.assetCount; ++i) {
            ResourceRef ref;
            ref.resourceId = 0;
            ref.parentIndex = -1;
            ref.submeshIndex = -1;
            ref.transform.position = {0,0,0};
            ref.transform.rotation = {0,0,0,1};
            ref.transform.scale = 1.0f;
            m_refs.push_back(ref);
        }

        // 1. Parse Assets (Resource IDs) - Section 1
        if (m_header.assetSectionOff > 0 && m_header.assetCount > 0) {
            file.seekg(m_header.assetSectionOff);
            for (uint32_t i = 0; i < m_header.assetCount; ++i) {
                uint32_t id;
                file.read(reinterpret_cast<char*>(&id), 4);
                if (i < m_refs.size()) {
                    m_refs[i].resourceId = id;
                    // Default mapping: node i uses submesh i if it exists
                    m_refs[i].submeshIndex = (int32_t)i;
                }
            }
        }

        // 2. Parse Transforms (Section 2)
        if (m_header.section2Off > 0 && m_header.assetCount > 0) {
            file.seekg(m_header.section2Off);
            uint32_t limit = m_header.section3Off > 0 ? m_header.section3Off : m_header.totalSize;
            
            for (uint32_t i = 0; i < m_header.assetCount; ++i) {
                uint32_t recStart = (uint32_t)file.tellg();
                if (recStart + 44 > limit) break;

                float f[12];
                uint32_t toRead = std::min(48u, limit - recStart);
                file.read(reinterpret_cast<char*>(f), toRead);
                
                m_refs[i].transform.scale = f[0];
                m_refs[i].transform.position = {f[1], f[2], f[3]};
                
                if (toRead >= 48) {
                    m_refs[i].transform.rotation = {f[8], f[9], f[10], f[11]};
                } else if (toRead >= 44) {
                    m_refs[i].transform.rotation = {f[7], f[8], f[9], f[10]};
                }
                
                file.seekg(recStart + (toRead >= 48 ? 48 : 44));
            }
        }

        // 3. Parse Parent Indices (Section 3 + 32 bytes)
        if (m_header.section3Off > 0 && m_header.assetCount > 0) {
            file.seekg(m_header.section3Off + 32);
            for (uint32_t i = 0; i < m_header.assetCount; ++i) {
                int16_t parentIdx;
                file.read(reinterpret_cast<char*>(&parentIdx), 2);
                if (i < m_refs.size()) {
                    m_refs[i].parentIndex = (int32_t)parentIdx;
                }
            }
        }
        
        return true;
    }

    const Header& getHeader() const { return m_header; }
    const std::vector<uint32_t>& getAssets() const { return m_assets; }
    const std::vector<ResourceRef>& getRefs() const { return m_refs; }

    std::vector<uint32_t> getMaterialIds() const {
        std::vector<uint32_t> mats;
        for (uint32_t id : m_assets) {
            if (id > 2000000) mats.push_back(id);
        }
        return mats;
    }

private:
    Header m_header;
    std::vector<uint32_t> m_assets;
    std::vector<ResourceRef> m_refs;
    std::vector<FabProperty> m_properties;
};

} // namespace KoA
