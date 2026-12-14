#pragma once

#include "garbage_collector.hpp"
#include "io_tqd_to_bin.hpp"
#include "io_writer.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace TQDF::IO {

struct BinToTqdfResult {
    bool ok{false};
    DocumentMap sections{};
    std::string error{};
};

[[nodiscard]] BinToTqdfResult binToTqdf(
    const std::uint8_t* data,
    std::size_t size,
    Guard::GarbageCollector& gc
);

[[nodiscard]] BinToTqdfResult binToTqdf(
    const std::vector<std::uint8_t>& buffer,
    Guard::GarbageCollector& gc
);

[[nodiscard]] BinToTqdfResult readTqdfBinFile(
    std::string_view filePath,
    Guard::GarbageCollector& gc
);

} // namespace TQDF::IO