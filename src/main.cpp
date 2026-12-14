#include "garbage_collector.hpp"
#include "parser.hpp"
#include "test_io.hpp"
#include "test_io_convert.hpp"

#include <iostream>
#include <string_view>

int main() {
    constexpr std::string_view assetDir = "test/asset";

    TQDF::Guard::GarbageCollector gc;
    TQDF::Parse::Parser parser{gc};

    if (!TQDF::Test::runIoTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN] runIoTests basarisiz oldu.\n";
        return 1;
    }

    if (!TQDF::Test::runConvertTests(gc, parser, assetDir)) {
        std::cerr << "[MAIN] runConvertTests basarisiz oldu.\n";
        return 1;
    }

    std::cout << "[MAIN] Tum testler basariyla tamamlandi.\n";
    return 0;
}