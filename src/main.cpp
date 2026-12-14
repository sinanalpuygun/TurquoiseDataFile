#include "tqd.hpp"
#include "test_io.hpp"
#include "test_io_convert.hpp"

#include <iostream>
#include <string>
#include <string_view>

#if !defined(TQDF_MODE_TEST) && !defined(TQDF_MODE_DEV) && !defined(TQDF_MODE_RUN)
#define TQDF_MODE_RUN
#endif

namespace {

int runTestMode(std::string_view assetDir) {
    auto& gc = TQDF::sharedGc();
    auto& parser = TQDF::sharedParser();

    if (!TQDF::Test::runIoTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN][TEST] runIoTests basarisiz oldu.\n";
        return 1;
    }

    if (!TQDF::Test::runConvertTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN][TEST] runConvertTests basarisiz oldu.\n";
        return 1;
    }

    std::cout << "[MAIN][TEST] Tum testler basariyla tamamlandi.\n";
    return 0;
}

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

int runProductionMode(std::string_view assetDir) {
    const auto loaded = TQDF::readTQD(std::string(assetDir) + "/io_sample");
    if (!loaded.ok) {
        std::cerr << "[MAIN][RUN] Baslangic verisi okunamadi: " << loaded.error << '\n';
        return 1;
    }

    std::cout << "[MAIN][RUN] Uygulama hazir. Yuklenen bolum sayisi: "
              << loaded.sections.size() << '\n';
    return 0;
}

} // namespace

int main() {
    constexpr std::string_view assetDir = "test/asset";

#if defined(TQDF_MODE_TEST)
    return runTestMode(assetDir);
#elif defined(TQDF_MODE_DEV)
    return runDevMode(assetDir);
#elif defined(TQDF_MODE_RUN)
    return runProductionMode(assetDir);
#else
    #error "Gecersiz mod yapilandirmasi."
#endif
}