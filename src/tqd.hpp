#pragma once

#include "garbage_collector.hpp"
#include "io_bin_to_tqd.hpp"
#include "io_json_to_tqd.hpp"
#include "io_reader.hpp"
#include "io_tqd_to_bin.hpp"
#include "io_tqd_to_json.hpp"
#include "io_writer.hpp"
#include "parser.hpp"
#include "value_node.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace TQDF {

struct ReadTqdResult {
    bool ok{false};
    IO::DocumentMap sections{};
    std::string error{};
};

[[nodiscard]] Guard::GarbageCollector& sharedGc();
[[nodiscard]] Parse::Parser& sharedParser();

// Temel okuma / yazma (.tqd)
[[nodiscard]] ReadTqdResult readTQD(
    std::string_view filePath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser
);

[[nodiscard]] ReadTqdResult readTQD(std::string_view filePath);

[[nodiscard]] bool writeTQD(
    std::string_view filePath,
    const IO::DocumentMap& sections,
    std::string* outError = nullptr,
    bool pretty = true
);

// Dönüşümler (.tqb <-> .tqd, .tqd <-> .json)
[[nodiscard]] bool convertTQBtoTQD(
    std::string_view binPath,
    std::string_view tqdPath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser,
    std::string* outError = nullptr,
    bool pretty = true
);

[[nodiscard]] bool convertTQBtoTQD(
    std::string_view binPath,
    std::string_view tqdPath,
    std::string* outError = nullptr,
    bool pretty = true
);

[[nodiscard]] bool convertTQDtoTQB(
    std::string_view tqdPath,
    std::string_view binPath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser,
    std::string* outError = nullptr
);

[[nodiscard]] bool convertTQDtoTQB(
    std::string_view tqdPath,
    std::string_view binPath,
    std::string* outError = nullptr
);

[[nodiscard]] bool convertTQDtoJSON(
    std::string_view tqdPath,
    std::string_view jsonPath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser,
    int indent = 2,
    std::string* outError = nullptr
);

[[nodiscard]] bool convertTQDtoJSON(
    std::string_view tqdPath,
    std::string_view jsonPath,
    int indent = 2,
    std::string* outError = nullptr
);

[[nodiscard]] bool convertJSONtoTQD(
    std::string_view jsonPath,
    std::string_view tqdPath,
    Guard::GarbageCollector& gc,
    std::string* outError = nullptr,
    bool pretty = true
);

[[nodiscard]] bool convertJSONtoTQD(
    std::string_view jsonPath,
    std::string_view tqdPath,
    std::string* outError = nullptr,
    bool pretty = true
);

} // namespace TQDF