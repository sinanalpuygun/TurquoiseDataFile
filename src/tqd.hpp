#pragma once

#include <string>
#include <string_view>

#if defined(__has_include)
#if __has_include("internal/io_reader.hpp")
#define TQDF_INTERNAL_PREFIX "internal/"
#else
#define TQDF_INTERNAL_PREFIX ""
#endif
#else
#define TQDF_INTERNAL_PREFIX "internal/"
#endif

#define TQDF_INCLUDE_INTERNAL(header) <tqdf/header> 

#if defined(__has_include)
#if __has_include("internal/io_reader.hpp")
#include "internal/io_reader.hpp"
#include "internal/garbage_collector.hpp"
#include "internal/io_writer.hpp"
#include "internal/parser.hpp"
#include "internal/section_query.hpp"
#else
#include "io_reader.hpp"
#include "garbage_collector.hpp"
#include "io_writer.hpp"
#include "parser.hpp"
#include "section_query.hpp"
#endif
#else
#include "internal/io_reader.hpp"
#include "internal/garbage_collector.hpp"
#include "internal/io_writer.hpp"
#include "internal/parser.hpp"
#include "internal/section_query.hpp"
#endif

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

} 