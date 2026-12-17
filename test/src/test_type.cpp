#include "test_type.hpp"
#include "io_reader.hpp"
#include "section_query.hpp"
#include "value_ref.hpp"

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <string_view>

namespace fs = std::filesystem;

namespace TQDF::Test {

namespace {

bool checkScalarTypes(const Query::SectionQuery& rootQuery, const IO::DocumentMap& sections) {
    bool seenInt = false;
    bool seenFloat = false;
    bool seenBool = false;
    bool seenString = false;

    for (const auto& [secPath, secData] : sections) {
        const auto dotPos = secPath.find('.');
        const std::string_view hName = (dotPos == std::string::npos)
            ? std::string_view(secPath)
            : std::string_view(secPath).substr(0, dotPos);

        Query::SectionQuery secQuery = rootQuery.header(hName);
        if (dotPos != std::string::npos) {
            secQuery = secQuery.subheader(std::string_view(secPath).substr(dotPos + 1));
        }

        if (!secQuery.exists()) {
            std::cerr << "[TYPE_TEST] Section not found: " << secPath << '\n';
            return false;
        }

        for (const auto& [key, _] : secData.fields) {
            const Query::ValueRef ref = secQuery.child(key);
            if (!ref.exists()) {
                std::cerr << "[TYPE_TEST] Key missing: " << secPath << " -> " << key << '\n';
                return false;
            }

            if (!seenInt && ref.asInt().has_value()) {
                seenInt = true;
            }
            if (!seenFloat) {
                if (const auto fv = ref.asFloat()) {
                    if (std::isnan(*fv)) {
                        std::cerr << "[TYPE_TEST] NaN float in key: " << key << '\n';
                        return false;
                    }
                    seenFloat = true;
                }
            }
            if (!seenBool && ref.asBool().has_value()) {
                seenBool = true;
            }
            if (!seenString && ref.asString().has_value()) {
                seenString = true;
            }
        }
    }

    if (!seenInt || !seenFloat || !seenBool || !seenString) {
        std::cout << "[TYPE_TEST] Observed types -> "
                  << "int:" << seenInt
                  << " float:" << seenFloat
                  << " bool:" << seenBool
                  << " string:" << seenString << '\n';
    }

    return true;
}

bool checkItemsAndBoundaries(const Query::SectionQuery& rootQuery, const IO::DocumentMap& sections) {
    for (const auto& [secPath, secData] : sections) {
        const auto dotPos = secPath.find('.');
        const std::string_view hName = (dotPos == std::string::npos)
            ? std::string_view(secPath)
            : std::string_view(secPath).substr(0, dotPos);

        Query::SectionQuery secQuery = rootQuery.header(hName);
        if (dotPos != std::string::npos) {
            secQuery = secQuery.subheader(std::string_view(secPath).substr(dotPos + 1));
        }

        for (const auto& [key, _] : secData.fields) {
            const Query::ValueRef ref = secQuery.child(key);
            if (!ref.exists()) {
                continue;
            }

            const auto list = ref.items();
            if (list.empty()) {
                continue;
            }

            const std::size_t count = list.size();
            for (std::size_t i = 0; i < count; ++i) {
                if (!ref.item(i).exists()) {
                    std::cerr << "[TYPE_TEST] Missing item at index " << i << " for " << key << '\n';
                    return false;
                }
            }

            if (ref.item(count).exists() || ref.item(count + 100).exists()) {
                std::cerr << "[TYPE_TEST] Out-of-range item unexpectedly existed for " << key << '\n';
                return false;
            }
        }
    }

    const Query::ValueRef missing = rootQuery
        .header("__missing_h__")
        .subheader("__missing_sub__")
        .child("__missing_k__");
    if (missing.exists() || missing.node() != nullptr || !missing.items().empty() ||
        missing.item(0).exists() || missing.asInt().has_value() ||
        missing.asFloat().has_value() || missing.asBool().has_value() ||
        missing.asString().has_value()) {
        std::cerr << "[TYPE_TEST] Missing path boundary check failed\n";
        return false;
    }

    return true;
}

} // namespace

bool runTypeTests(
    Guard::GarbageCollector& gc,
    Parse::Parser& parser,
    std::string_view assetDir
) {
    const fs::path baseNoExt = fs::path(assetDir) / "io_sample";
    const auto readRes = IO::readTqdfFile(baseNoExt.string(), gc, parser);
    if (!readRes.ok) {
        std::cerr << "[TYPE_TEST] Failed to read sample file: "
                  << (readRes.error.has_value() ? readRes.error->message : "unknown error") << '\n';
        return false;
    }

    const Query::SectionQuery rootQuery{readRes.sections};
    if (!checkScalarTypes(rootQuery, readRes.sections)) {
        return false;
    }
    if (!checkItemsAndBoundaries(rootQuery, readRes.sections)) {
        return false;
    }

    std::cout << "[TYPE_TEST] ValueRef type & items boundary checks passed.\n";
    return true;
}

} 