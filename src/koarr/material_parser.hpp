#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>

namespace KoA {

struct TextureLink {
    uint32_t resourceId;
    uint32_t slotId;
};

struct Material {
    struct Header {
        uint32_t dataSize; // file_size - 16
        uint32_t unknown1;
        uint32_t unknown2;
        uint32_t unknown3;
    };

    Header header;
    uint32_t shaderId;
    std::vector<TextureLink> textures;
    std::vector<float> properties;

    bool load(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) return false;

        file.read(reinterpret_cast<char*>(&header), sizeof(Header));
        
        // Shader ID is consistently at 0x18 (8 bytes after header)
        file.seekg(0x18);
        file.read(reinterpret_cast<char*>(&shaderId), 4);

        // Basic texture table parsing (based on Slot 1, 6 observations)
        // Note: Real parsing requires identifying the float property boundaries.
        // For the editor, we'll scan the remaining bytes for Resource ID patterns.
        file.seekg(0x20);
        uint32_t potentialId;
        while(file.read(reinterpret_cast<char*>(&potentialId), 4)) {
            // Very basic heuristic: if it looks like an ID we saw in assetinfos
            if (potentialId > 1000 && potentialId < 3000000) {
                uint32_t slot;
                if (file.read(reinterpret_cast<char*>(&slot), 4) && slot < 32) {
                    textures.push_back({potentialId, slot});
                }
            }
        }

        return true;
    }
};

} // namespace KoA
