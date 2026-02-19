#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>

namespace KoA {

enum class PixelFormat : uint8_t {
    BC1 = 1, // DXT1
    BC3 = 5  // DXT5
};

enum class TextureType : uint8_t {
    TwoD = 1,
    Cube = 3
};

struct Texture {
    // Custom KOA Archive Header
    struct ArchiveHeader {
        uint32_t assetId;
        uint16_t maxWidth;
        uint16_t maxHeight;
        uint8_t variationLevel;
        uint8_t padding[7];
        uint32_t magic; // 0x4E45454B ('KEEN' in LE)
    };

    // Specific Texture instance header (following magic)
    struct InstanceHeader {
        uint16_t width;
        uint16_t height;
        uint16_t depth;
        uint16_t flags;
        uint8_t type;
        uint8_t format;
        uint8_t lutFormat;
        uint8_t multiSampleType;
        uint8_t addrU, addrV, addrW;
        uint8_t levelCount;
        uint8_t cpuAccess;
        uint8_t gpuAccess;
    };

    ArchiveHeader archiveHeader;
    InstanceHeader instanceHeader;
    std::vector<uint8_t> pixelData;

    bool load(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) return false;

        file.read(reinterpret_cast<char*>(&archiveHeader), sizeof(ArchiveHeader));
        if (archiveHeader.magic != 0x4E45454B) return false; // 'KEEN'

        file.read(reinterpret_cast<char*>(&instanceHeader), sizeof(InstanceHeader));
        
        file.seekg(0, std::ios::end);
        size_t totalSize = file.tellg();
        size_t headerSize = sizeof(ArchiveHeader) + sizeof(InstanceHeader);
        
        if (totalSize > headerSize) {
            pixelData.resize(totalSize - headerSize);
            file.seekg(headerSize);
            file.read(reinterpret_cast<char*>(pixelData.data()), pixelData.size());
        }

        return true;
    }

    // Helper to help the editor export to standard DDS for previewing
    bool saveAsStandardDDS(const std::string& outPath) {
        std::ofstream file(outPath, std::ios::binary);
        if (!file.is_open()) return false;

        // Write DDS Magic
        file.write("DDS ", 4);

        // Minimal DDS Header (124 bytes)
        uint32_t header[31] = {0};
        header[0] = 124; // size
        header[1] = 0x1 | 0x2 | 0x4 | 0x1000; // flags (caps, height, width, pixelformat)
        header[2] = instanceHeader.height;
        header[3] = instanceHeader.width;
        header[4] = pixelData.size(); // pitch/linear size
        header[18] = 32; // PF size
        header[19] = 0x4; // PF flags (fourcc)
        
        if (instanceHeader.format == 1) { // BC1
            header[20] = 0x31545844; // 'DXT1'
        } else { // BC3
            header[20] = 0x35545844; // 'DXT5'
        }
        
        header[27] = 0x1000; // caps (texture)

        file.write(reinterpret_cast<char*>(header), 124);
        file.write(reinterpret_cast<char*>(pixelData.data()), pixelData.size());
        return true;
    }
};

} // namespace KoA
