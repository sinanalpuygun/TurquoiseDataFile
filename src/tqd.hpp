#pragma once

#include "garbage_collector.hpp"
#include "io_writer.hpp"
#include "parser.hpp"
#include "section_query.hpp"
#include <string>
#include <string_view>

namespace TQDF {

struct ReadTqdResult {
    bool ok{false};
    IO::DocumentMap sections{};
    std::string error{};

    [[nodiscard]] Query::SectionQuery query() const noexcept {
        return Query::SectionQuery{sections};
    }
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