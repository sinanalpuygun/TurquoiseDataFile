#include "tqd.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

#if !defined(TQDF_MODE_TEST) && !defined(TQDF_MODE_DEV) && !defined(TQDF_MODE_RUN)
#define TQDF_MODE_RUN
#endif

#if defined(TQDF_MODE_TEST)
#include "test_io.hpp"
#include "test_io_convert.hpp"
#include "test_parser.hpp"
#include "test_type.hpp"
#endif

namespace {

#if defined(TQDF_MODE_TEST)
int runTestMode(std::string_view assetDir) {
    auto& gc = TQDF::sharedGc();
    auto& parser = TQDF::sharedParser();

    if (!TQDF::Test::runIoTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN][TEST] runIoTests failed.\n";
        return 1;
    }

    if (!TQDF::Test::runConvertTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN][TEST] runConvertTests failed.\n";
        return 1;
    }

    if (!TQDF::Test::runTypeTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN][TEST] runTypeTests failed.\n";
        return 1;
    }

    if (!TQDF::Test::runParserTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN][TEST] runParserTests failed.\n";
        return 1;
    }

    std::cout << "[MAIN][TEST] All tests were successfully completed.\n";
    return 0;
}
#endif

#if defined(TQDF_MODE_DEV)
int runDevMode(std::string_view assetDir) {
    const std::string basePath = std::string(assetDir) + "/dev_sample";
    const std::string binPath = std::string(assetDir) + "/dev_sample.tqb";
    const std::string jsonPath = std::string(assetDir) + "/dev_sample.json";

    std::string err;
    if (!TQDF::convertTQDtoTQB(basePath, binPath, &err)) {
        std::cerr << "[MAIN][DEV] convertTQDtoTQB hatasi: " << err << '\n';
        return 1;
    }

    if (!TQDF::convertTQDtoJSON(basePath, jsonPath, 2, &err)) {
        std::cerr << "[MAIN][DEV] convertTQDtoJSON hatasi: " << err << '\n';
        return 1;
    }

    std::cout << "[MAIN][DEV] Gelistirme donusumleri tamamlandi.\n";
    return 0;
}
#endif

#if defined(TQDF_MODE_RUN)
int runProductionMode(std::string_view assetDir) {
    const auto loaded = TQDF::readTQD(std::string(assetDir) + "/io_sample");
    if (!loaded.ok) {
        std::cerr << "[MAIN][RUN] Baslangic verisi okunamadi: " << loaded.error << '\n';
        return 1;
    }

    std::cout << "[MAIN][RUN] The app is ready. Number of episodes downloaded: "
              << loaded.sections.size() << '\n';
    return 0;
}
#endif

} // namespace

int main() {
    const std::string assetDirStr = (std::filesystem::path(PROJECT_DIR) / "test/asset").string();
    const std::string_view assetDir = assetDirStr;
#if defined(TQDF_MODE_TEST)
    return runTestMode(assetDir);
#elif defined(TQDF_MODE_DEV)
    return runDevMode(assetDir);
#elif defined(TQDF_MODE_RUN)
    return runProductionMode(assetDir);
#else
#error "Configuration of the invalid mode."
#endif
}