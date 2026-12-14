#pragma once

#include "io_writer.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace TQDF::IO {

inline std::string normalizeTqbPath(std::string_view filePath) {
    std::string path(filePath);
    const auto slashPos = path.find_last_of("/\\");
    const auto dotPos = path.find_last_of('.');

    if (dotPos == std::string::npos || (slashPos != std::string::npos && dotPos < slashPos)) {
        path += ".tqb";
    }
    return path;
}

[[nodiscard]] std::vector<std::uint8_t> tqdfToBin(const DocumentMap& sections);

[[nodiscard]] bool writeTqdfBinFile(
    std::string_view filePath,
    const DocumentMap& sections,
    std::string* outError = nullptr
);

} // namespace TQDF::IO