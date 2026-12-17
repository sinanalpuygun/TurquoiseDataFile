#include "tqd.hpp"
#include "io_bin_to_tqd.hpp"
#include "io_json_to_tqd.hpp"
#include "io_reader.hpp"
#include "io_tqd_to_bin.hpp"
#include "io_tqd_to_json.hpp"

#include <fstream>
#include <sstream>

namespace TQDF {

namespace {

bool readTextFile(std::string_view filePath, std::string& outContent, std::string* outError) {
    std::ifstream ifs{std::string(filePath), std::ios::in | std::ios::binary};
    if (!ifs.is_open()) {
        if (outError != nullptr) {
            *outError = "The file could not be opened: " + std::string(filePath);
        }
        return false;
    }

    std::ostringstream oss;
    oss << ifs.rdbuf();
    if (!ifs.good() && !ifs.eof()) {
        if (outError != nullptr) {
            *outError = "An error occurred whilst reading the file: " + std::string(filePath);
        }
        return false;
    }

    outContent = oss.str();
    return true;
}

bool writeTextFile(std::string_view filePath, std::string_view content, std::string* outError) {
    std::ofstream ofs{std::string(filePath), std::ios::out | std::ios::binary | std::ios::trunc};
    if (!ofs.is_open()) {
        if (outError != nullptr) {
            *outError = "The target file could not be opened: " + std::string(filePath);
        }
        return false;
    }

    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!ofs.good()) {
        if (outError != nullptr) {
            *outError = "An error occurred whilst writing to the target file: " + std::string(filePath);
        }
        return false;
    }

    return true;
}

void setError(std::string* outError, std::string_view msg) {
    if (outError != nullptr) {
        *outError = std::string(msg);
    }
}

} // namespace

Guard::GarbageCollector& sharedGc() {
    static Guard::GarbageCollector gc;
    return gc;
}

Parse::Parser& sharedParser() {
    static Parse::Parser parser{sharedGc()};
    return parser;
}

ReadTqdResult readTQD(
    std::string_view filePath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser
) {
    const auto res = IO::readTqdfFile(filePath, gc, parser);
    if (!res.ok) {
        const std::string errMsg = res.error.has_value() ? res.error->message : "TQD read error.";
        return ReadTqdResult{false, {}, errMsg};
    }
    return ReadTqdResult{true, res.sections, {}};
}

ReadTqdResult readTQD(std::string_view filePath) {
    return readTQD(filePath, sharedGc(), sharedParser());
}

bool writeTQD(
    std::string_view filePath,
    const IO::DocumentMap& sections,
    std::string* outError,
    bool pretty
) {
    return IO::writeTqdfFile(filePath, sections, outError, pretty);
}

bool convertTQBtoTQD(
    std::string_view binPath,
    std::string_view tqdPath,
    Guard::GarbageCollector& gc,
    Parse::Parser& /*parser*/,
    std::string* outError,
    bool pretty
) {
    const auto binRes = IO::readTqdfBinFile(binPath, gc);
    if (!binRes.ok) {
        setError(outError, binRes.error);
        return false;
    }

    return IO::writeTqdfFile(tqdPath, binRes.sections, outError, pretty);
}

bool convertTQBtoTQD(
    std::string_view binPath,
    std::string_view tqdPath,
    std::string* outError,
    bool pretty
) {
    return convertTQBtoTQD(binPath, tqdPath, sharedGc(), sharedParser(), outError, pretty);
}

bool convertTQDtoTQB(
    std::string_view tqdPath,
    std::string_view binPath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser,
    std::string* outError
) {
    const auto readRes = readTQD(tqdPath, gc, parser);
    if (!readRes.ok) {
        setError(outError, readRes.error);
        return false;
    }

    return IO::writeTqdfBinFile(binPath, readRes.sections, outError);
}

bool convertTQDtoTQB(
    std::string_view tqdPath,
    std::string_view binPath,
    std::string* outError
) {
    return convertTQDtoTQB(tqdPath, binPath, sharedGc(), sharedParser(), outError);
}

bool convertTQDtoJSON(
    std::string_view tqdPath,
    std::string_view jsonPath,
    Guard::GarbageCollector& gc,
    Parse::Parser& parser,
    int indent,
    std::string* outError
) {
    const auto readRes = readTQD(tqdPath, gc, parser);
    if (!readRes.ok) {
        setError(outError, readRes.error);
        return false;
    }

    const std::string jsonText = IO::tqdfToJson(readRes.sections, indent);
    return writeTextFile(jsonPath, jsonText, outError);
}

bool convertTQDtoJSON(
    std::string_view tqdPath,
    std::string_view jsonPath,
    int indent,
    std::string* outError
) {
    return convertTQDtoJSON(tqdPath, jsonPath, sharedGc(), sharedParser(), indent, outError);
}

bool convertJSONtoTQD(
    std::string_view jsonPath,
    std::string_view tqdPath,
    Guard::GarbageCollector& gc,
    std::string* outError,
    bool pretty
) {
    std::string jsonContent;
    if (!readTextFile(jsonPath, jsonContent, outError)) {
        return false;
    }

    const auto convRes = IO::jsonToTqdf(jsonContent, gc);
    if (!convRes.ok) {
        setError(outError, convRes.error);
        return false;
    }

    return IO::writeTqdfFile(tqdPath, convRes.sections, outError, pretty);
}

bool convertJSONtoTQD(
    std::string_view jsonPath,
    std::string_view tqdPath,
    std::string* outError,
    bool pretty
) {
    return convertJSONtoTQD(jsonPath, tqdPath, sharedGc(), outError, pretty);
}

} // namespace TQDF