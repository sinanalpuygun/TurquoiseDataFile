#include "garbage_collector.hpp"
#include "parser.hpp"
#include "value_node.hpp"


#include <iostream>
#include <string>
#include <string_view>

namespace {
void printNodeValue(const TQDF::Data::Node* node) {
    if (node == nullptr) {
        std::cout << "<null>";
        return;
    }

    switch (node->kind()) {
        case TQDF::Data::ValueKind::Null:
            std::cout << "null";
            break;
        case TQDF::Data::ValueKind::Bool:
            std::cout << (node->as_bool() ? "true" : "false") << " [bool]";
            break;
        case TQDF::Data::ValueKind::Int:
            std::cout << node->as_int() << " [int]";
            break;
        case TQDF::Data::ValueKind::Float:
            std::cout << node->as_float() << " [float]";
            break;
        case TQDF::Data::ValueKind::String:
            std::cout << '"' << node->as_string() << '"' << " [string]";
            break;
        case TQDF::Data::ValueKind::List: {
            std::cout << '[';
            const auto& items = node->items();
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (i > 0) {
                    std::cout << ", ";
                }
                const auto* elemNode = static_cast<const TQDF::Data::Node*>(items[i]);
                printNodeValue(elemNode);
            }
            std::cout << "] [list]";
            break;
        }
        case TQDF::Data::ValueKind::Section:
            std::cout << "<section>";
            break;
    }
}

void dumpSectionTree(const TQDF::Data::Node* section, std::string_view path, int depth) {
    if (section == nullptr) {
        return;
    }

    const std::string indent(static_cast<std::size_t>(depth) * 2, ' ');
    if (!path.empty()) {
        std::cout << indent << "[" << path << "]\n";
    }

    for (const auto& [key, valNode] : section->fields()) {
        std::cout << indent << "  " << key << ": ";
        printNodeValue(static_cast<const TQDF::Data::Node*>(valNode));
        std::cout << '\n';
    }

    std::size_t childIndex = 0;
    for (const TQDF::Data::Node* childSec : section->children()) {
        if (childSec == nullptr) {
            continue;
        }
        // childSec'in kendi isim/anahtar metodu varsa onu kullan; yoksa indeks/etiket ver
        const std::string subName = "section_" + std::to_string(childIndex++);
        const std::string childPath = path.empty()
            ? subName
            : (std::string(path) + "." + subName);
        dumpSectionTree(childSec, childPath, depth + 1);
    }
}}


int main() {
    TQDF::Guard::GarbageCollector gc;
    TQDF::Parse::Parser parser(gc);

    constexpr std::string_view sampleDocument = R"(
[meta]
    # Tek satirli yorum
    string title: "TQDF Demo"
    int version: 1
    bool enabled: true

    #*
        Cok satirli blok yorum
        int ignored: 999
    *#
[end]

[meta.physics]
    float gravity: 9.81
    list samples: [1, 2.5, "tokat", true]
[end]
)";

    const auto result = parser.parseText(sampleDocument);
    if (!result.ok) {
        if (result.error.has_value()) {
            std::cerr << "Ayristirma hatasi (satir " << result.error->lineNumber << "): "
                      << result.error->message << '\n';
        } else {
            std::cerr << "Bilinmeyen ayristirma hatasi.\n";
        }
        gc.shutdown();
        return 1;
    }

    std::cout << "Ayristirma basarili. Agac icerigi:\n";
    dumpSectionTree(result.rootSection, "", 0);

    // GC bellek toplama adimi ve temiz kapanis
    gc.step();
    gc.shutdown();
    return 0;
}