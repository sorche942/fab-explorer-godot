#pragma once

#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>

namespace KoA {

class SymbolTable {
public:
    struct Entry {
        uint32_t symbolId;
        uint32_t unknown;
        uint32_t offset;
    };

    bool load(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) return false;

        uint32_t header[2];
        file.read(reinterpret_cast<char*>(header), 8);
        
        file.seekg(0, std::ios::end);
        size_t fileSize = file.tellg();
        
        // Corrected based on perl discovery
        uint32_t stringsOffset = 45059;
        uint32_t numSymbols = (stringsOffset - 8) / sizeof(Entry); 

        file.seekg(8);
        std::vector<Entry> entries(numSymbols);
        file.read(reinterpret_cast<char*>(entries.data()), numSymbols * sizeof(Entry));

        if (fileSize < stringsOffset) return false;
        
        std::vector<char> stringsBlob(fileSize - stringsOffset);
        file.seekg(stringsOffset);
        file.read(stringsBlob.data(), stringsBlob.size());

        for (const auto& entry : entries) {
            if (entry.offset < stringsBlob.size()) {
                std::string name = &stringsBlob[entry.offset];
                m_symbols[entry.offset] = name;
                m_idToName[entry.symbolId] = name;
            }
        }

        return true;
    }

    std::string getSymbol(uint32_t offset) const {
        auto it = m_symbols.find(offset);
        return (it != m_symbols.end()) ? it->second : "UNKNOWN_SYMBOL";
    }

    std::string getNameFromId(uint32_t id) const {
        auto it = m_idToName.find(id);
        return (it != m_idToName.end()) ? it->second : "UNKNOWN_ID";
    }

private:
    std::map<uint32_t, std::string> m_symbols;
    std::map<uint32_t, std::string> m_idToName;
};

} // namespace KoA
