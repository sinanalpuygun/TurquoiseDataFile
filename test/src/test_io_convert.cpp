#include "test_io_convert.hpp"
#include "io_bin_to_tqd.hpp"
#include "io_tqd_to_bin.hpp"
#include "io_json_to_tqd.hpp"
#include "io_tqd_to_json.hpp"
#include "io_reader.hpp"
#include "io_writer.hpp"
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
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

std::string buildLargeSampleJson(std::size_t chunkCount = 12, std::size_t listLen = 32) {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"meta\": {\n";
    oss << "    \"title\": \"TQDF Large Convert & Benchmark\",\n";
    oss << "    \"version\": 3,\n";
    oss << "    \"enabled\": true,\n";
    oss << "    \"tags\": [\"engine\", \"benchmark\", \"tokat\", \"tqdf\", \"binary\"]\n";
    oss << "  },\n";

    for (std::size_t i = 0; i < chunkCount; ++i) {
        oss << "  \"chunk_" << i << "\": {\n";
        oss << "    \"id\": " << static_cast<long long>(i * 100 + 1) << ",\n";
        oss << "    \"scale\": " << (1.25 + static_cast<double>(i) * 0.15) << ",\n";
        oss << "    \"active\": " << ((i % 2 == 0) ? "true" : "false") << ",\n";
        oss << "    \"label\": \"sector_" << i << "\",\n";
        oss << "    \"positions\": [";
        for (std::size_t j = 0; j < listLen; ++j) {
            if (j > 0) {
                oss << ", ";
            }
            oss << (static_cast<double>(j) * 0.5 + static_cast<double>(i));
        }
        oss << "],\n";
        oss << "    \"flags\": [";
        for (std::size_t j = 0; j < listLen; ++j) {
            if (j > 0) {
                oss << ", ";
            }
            oss << (((i + j) % 3 == 0) ? "true" : "false");
        }
        oss << "],\n";
        oss << "    \"sub\": {\n";
        oss << "      \"mass\": " << (10.0 + static_cast<double>(i) * 2.5) << ",\n";
        oss << "      \"count\": " << static_cast<long long>(listLen * (i + 1)) << ",\n";
        oss << "      \"names\": [";
        for (std::size_t j = 0; j < 8; ++j) {
            if (j > 0) {
                oss << ", ";
            }
            oss << "\"node_" << i << "_" << j << "\"";
        }
        oss << "]\n";
        oss << "    }\n";
        oss << "  }";
        if (i + 1 < chunkCount) {
            oss << ',';
        }
        oss << '\n';
    }

    oss << "}\n";
    return oss.str();
}

bool writeTextFile(const fs::path& filePath, std::string_view content, std::string* outError) {
    std::ofstream ofs{filePath, std::ios::out | std::ios::trunc};
    if (!ofs.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open file for writing: " + filePath.string();
        }
        return false;
    }

    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!ofs.good()) {
        if (outError != nullptr) {
            *outError = "Failed while writing file: " + filePath.string();
        }
        return false;
    }

    return true;
}

bool runReadSpeedComparison(
    std::string_view tqdfBase,
    std::string_view binBase,
    TQDF::Guard::GarbageCollector& gc,
    TQDF::Parse::Parser& parser,
    std::size_t iterations = 250
) {
    using Clock = std::chrono::steady_clock;

    std::cout << "[CONVERT_TEST_4] readTqdfFile vs readTqdfBinFile (" << iterations << " iterations) ->\n";
    std::cout << "Start Time: " << getCurrentTimestamp() << '\n';

    const auto textStart = Clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        const auto res = TQDF::IO::readTqdfFile(tqdfBase, gc, parser);
        if (!res.ok) {
            std::cerr << "[CONVERT_TEST] readTqdfFile speed error: "
                      << (res.error.has_value() ? res.error->message : "unknown error") << '\n';
            return false;
        }
    }
    const auto textEnd = Clock::now();

    const auto binStart = Clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        const auto res = TQDF::IO::readTqdfBinFile(binBase, gc);
        if (!res.ok) {
            std::cerr << "[CONVERT_TEST] readTqdfBinFile speed error: " << res.error << '\n';
            return false;
        }
    }
    const auto binEnd = Clock::now();

    const double textTotalUs = static_cast<double>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(textEnd - textStart).count()
    ) / 1000.0;
    const double binTotalUs = static_cast<double>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(binEnd - binStart).count()
    ) / 1000.0;

    const double textAvgUs = textTotalUs / static_cast<double>(iterations);
    const double binAvgUs = binTotalUs / static_cast<double>(iterations);
    const double ratio = (binTotalUs > 0.0) ? (textTotalUs / binTotalUs) : 0.0;

    std::cout << std::fixed << std::setprecision(2)
              << "  readTqdfFile    total: " << textTotalUs << " us (" << (textTotalUs / 1000.0)
              << " ms) | avg: " << textAvgUs << " us\n"
              << "  readTqdfBinFile total: " << binTotalUs << " us (" << (binTotalUs / 1000.0)
              << " ms) | avg: " << binAvgUs << " us\n"
              << "  Speedup factor       : " << ratio << "x\n";
    std::cout << "Finish Time: " << getCurrentTimestamp() << '\n';
    return true;
}

} // namespace

bool runConvertTests(
    TQDF::Guard::GarbageCollector& gc,
    TQDF::Parse::Parser& parser,
    std::string_view assetDir
) {
    std::error_code ec;
    fs::create_directories(assetDir, ec);
    if (ec) {
        std::cerr << "[CONVERT_TEST] Failed to create asset directory: " << ec.message() << '\n';
        return false;
    }

    const std::string sampleJson = buildLargeSampleJson(12, 32);

    // 1. json_to_tqdf (JSON -> TQDF sections & write)
    std::cout << "[CONVERT_TEST_1] json_to_tqdf ->\n";
    std::cout << "Start Time: " << getCurrentTimestamp() << '\n';

    const auto convRes = TQDF::IO::jsonToTqdf(sampleJson, gc);
    if (!convRes.ok) {
        std::cerr << "[CONVERT_TEST] jsonToTqdf error: " << convRes.error << '\n';
        return false;
    }

    const fs::path fromJsonBase = fs::path(assetDir) / "from_json_large";
    std::string ioError;
    if (!TQDF::IO::writeTqdfFile(fromJsonBase.string(), convRes.sections, &ioError, true)) {
        std::cerr << "[CONVERT_TEST] writeTqdfFile error: " << ioError << '\n';
        return false;
    }

    std::cout << "JSON bytes: " << sampleJson.size()
              << " | Sections count: " << convRes.sections.size()
              << " | Output: " << TQDF::IO::normalizeTqdfPath(fromJsonBase.string()) << '\n';
    std::cout << "Finish Time: " << getCurrentTimestamp() << '\n';

    // 2. Read back converted TQDF and run tqdf_to_json
    std::cout << "[CONVERT_TEST_2] tqdf_to_json ->\n";
    std::cout << "Start Time: " << getCurrentTimestamp() << '\n';

    const auto readBack = TQDF::IO::readTqdfFile(fromJsonBase.string(), gc, parser);
    if (!readBack.ok) {
        std::cerr << "[CONVERT_TEST] readTqdfFile error: "
                  << (readBack.error.has_value() ? readBack.error->message : "unknown error") << '\n';
        return false;
    }

    const std::string exportedJson = TQDF::IO::tqdfToJson(readBack.sections, 2);
    const fs::path jsonOutPath = fs::path(assetDir) / "convert_large_roundtrip.json";
    if (!writeTextFile(jsonOutPath, exportedJson, &ioError)) {
        std::cerr << "[CONVERT_TEST] JSON write error: " << ioError << '\n';
        return false;
    }

    std::cout << "Exported JSON bytes: " << exportedJson.size()
              << " | Saved JSON: " << jsonOutPath.string() << '\n';
    std::cout << "Finish Time: " << getCurrentTimestamp() << '\n';

    // 3. tqdf_to_bin & bin_to_tqdf round-trip
    std::cout << "[CONVERT_TEST_3] tqdf_to_bin / bin_to_tqdf ->\n";
    std::cout << "Start Time: " << getCurrentTimestamp() << '\n';

    const auto binBuffer = TQDF::IO::tqdfToBin(readBack.sections);
    const fs::path binBase = fs::path(assetDir) / "from_json_large_bin";
    if (!TQDF::IO::writeTqdfBinFile(binBase.string(), readBack.sections, &ioError)) {
        std::cerr << "[CONVERT_TEST] writeTqdfBinFile error: " << ioError << '\n';
        return false;
    }

    const auto binReadRes = TQDF::IO::readTqdfBinFile(binBase.string(), gc);
    if (!binReadRes.ok) {
        std::cerr << "[CONVERT_TEST] readTqdfBinFile error: " << binReadRes.error << '\n';
        return false;
    }

    const std::string jsonFromBin = TQDF::IO::tqdfToJson(binReadRes.sections, 2);
    if (jsonFromBin != exportedJson) {
        std::cerr << "[CONVERT_TEST] Binary round-trip JSON mismatch!\n";
        return false;
    }

    std::cout << "Binary bytes: " << binBuffer.size()
              << " | Restored sections: " << binReadRes.sections.size()
              << " | Round-trip match: OK\n";
    std::cout << "Finish Time: " << getCurrentTimestamp() << '\n';

    // 4. Read speed comparison on larger payload
    if (!runReadSpeedComparison(fromJsonBase.string(), binBase.string(), gc, parser, 250)) {
        return false;
    }

    return true;
}

} // namespace TQDF::Test