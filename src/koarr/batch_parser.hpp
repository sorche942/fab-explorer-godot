#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>
#include <map>

namespace KoA {

class Batch {
public:
    struct Entry {
        uint32_t id;
        uint32_t size;
        uint32_t offset;
    };

    bool load(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) return false;

        uint32_t count;
        file.read(reinterpret_cast<char*>(&count), 4);

        uint32_t currentOffset = 4 + (count * 8);
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t id, size;
            file.read(reinterpret_cast<char*>(&id), 4);
            file.read(reinterpret_cast<char*>(&size), 4);
            
            m_entries[id] = {id, size, currentOffset};
            currentOffset += size;
        }

        m_filePath = filePath;
        return true;
    }

    std::vector<uint8_t> getResource(uint32_t id) {
        auto it = m_entries.find(id);
        if (it == m_entries.end()) return {};

        std::ifstream file(m_filePath, std::ios::binary);
        if (!file.is_open()) return {};

        std::vector<uint8_t> data(it->second.size);
        file.seekg(it->second.offset);
        file.read(reinterpret_cast<char*>(data.data()), data.size());
        
        return data;
    }

    bool hasResource(uint32_t id) const {
        return m_entries.find(id) != m_entries.end();
    }

    const std::map<uint32_t, Entry>& getEntries() const {
        return m_entries;
    }

private:
    std::string m_filePath;
    std::map<uint32_t, Entry> m_entries;
};

} // namespace KoA
