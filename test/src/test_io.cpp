#include "test_io.hpp"
#include "io_reader.hpp"
#include "io_writer.hpp"
#include "value_node.hpp"

#include <chrono>
#include <cstddef>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace fs = std::filesystem;

namespace TQDF::Test {

namespace {

std::string getCurrentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto wholeSeconds = std::chrono::time_point_cast<std::chrono::seconds>(now);
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now - wholeSeconds).count();

    const std::time_t nowTime = std::chrono::system_clock::to_time_t(wholeSeconds);

    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &nowTime);
#else
    localtime_r(&nowTime, &localTm);
#endif

    std::ostringstream oss;
    oss << std::put_time(&localTm, "%Y-%m-%d %H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << millis;
    return oss.str();
}

void collectSectionRecursive(
    const TQDF::Data::Node* section,
    const TQDF::Parse::Parser& parser,
    std::string_view fallbackPath,
    TQDF::IO::DocumentMap& outMap
) {
    if (section == nullptr) {
        return;
    }

    const std::string resolvedPath = parser.sectionPathOf(section);
    const std::string pathStr = !resolvedPath.empty()
        ? resolvedPath
        : std::string(fallbackPath);

    if (!pathStr.empty()) {
        auto& entry = outMap[pathStr];
        for (const auto& [key, valPtr] : section->fields()) {
            entry.fields[key] = static_cast<const TQDF::Data::Node*>(valPtr);
        }
    }

    std::size_t idx = 0;
    for (const TQDF::Data::Node* childSec : section->children()) {
        if (childSec == nullptr) {
            continue;
        }

        const std::string childResolved = parser.sectionPathOf(childSec);
        const std::string childFallback = !childResolved.empty()
            ? childResolved
            : (pathStr.empty()
                ? ("section_" + std::to_string(idx++))
                : (pathStr + ".section_" + std::to_string(idx++)));

        collectSectionRecursive(childSec, parser, childFallback, outMap);
    }
}

TQDF::IO::DocumentMap collectDocumentMap(
    const TQDF::Data::Node* rootSection,
    const TQDF::Parse::Parser& parser
) {
    TQDF::IO::DocumentMap docMap;
    if (rootSection == nullptr) {
        return docMap;
    }

    for (const TQDF::Data::Node* childSec : rootSection->children()) {
        collectSectionRecursive(childSec, parser, "", docMap);
    }

    return docMap;
}

} // namespace

bool runIoTests(
    TQDF::Guard::GarbageCollector& gc,
    TQDF::Parse::Parser& parser,
    std::string_view assetDir
) {
    std::error_code ec;
    fs::create_directories(assetDir, ec);
    if (ec) {
        std::cerr << "[IO_TEST] Failed to create asset directory: " << ec.message() << '\n';
        return false;
    }

    const auto parsed = parser.parseText(sampleDocument);
    if (!parsed.ok) {
        std::cerr << "[IO_TEST] Initial parse error: "
                  << (parsed.error.has_value() ? parsed.error->message : "unknown error") << '\n';
        return false;
    }

    const fs::path baseNoExt = fs::path(assetDir) / "io_sample";
    const fs::path tqdfFile = fs::path(TQDF::IO::normalizeTqdfPath(baseNoExt.string()));
    const auto initialMap = collectDocumentMap(parsed.rootSection, parser);

    std::cout << "[IO_TEST_1] Write -> " << tqdfFile.string() << '\n';
    std::cout << "Start Time: " << getCurrentTimestamp() << '\n';
    std::string ioError;
    if (!TQDF::IO::writeTqdfFile(baseNoExt.string(), initialMap, &ioError, true)) {
        std::cerr << "[IO_TEST] Write error: " << ioError << '\n';
        return false;
    }
    std::cout << "Finish Time: " << getCurrentTimestamp() << '\n';

    std::cout << "[IO_TEST_2] Read -> " << tqdfFile.string() << '\n';
    std::cout << "Start Time: " << getCurrentTimestamp() << '\n';
    const auto readRes = TQDF::IO::readTqdfFile(baseNoExt.string(), gc, parser);
    if (!readRes.ok) {
        std::cerr << "[IO_TEST] Read error: "
                  << (readRes.error.has_value() ? readRes.error->message : "unknown error") << '\n';
        return false;
    }
    std::cout << readRes.resolvedPath
              << " | sections: " << readRes.sections.size()
              << " | headerTree roots: " << readRes.headerTree.size() << '\n';
    std::cout << "Finish Time: " << getCurrentTimestamp() << '\n';

    return true;
}

} // namespace TQDF::Test