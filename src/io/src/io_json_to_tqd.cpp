#include "io_json_to_tqd.hpp"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace TQDF::IO {

namespace {

class JsonParser {
public:
    explicit JsonParser(std::string_view src) : src_(src), pos_(0) {}

    void skipWs() noexcept {
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_])) != 0) {
            ++pos_;
        }
    }

    [[nodiscard]] bool eof() const noexcept {
        return pos_ >= src_.size();
    }

    [[nodiscard]] char peek() const noexcept {
        return eof() ? '\0' : src_[pos_];
    }

    bool match(char c) noexcept {
        skipWs();
        if (!eof() && src_[pos_] == c) {
            ++pos_;
            return true;
        }
        return false;
    }

    bool parseString(std::string& out, std::string& err) {
        skipWs();
        if (peek() != '"') {
            err = "Beklenen '\"' karakteri bulunamadi.";
            return false;
        }
        ++pos_;
        out.clear();

        while (!eof()) {
            const char ch = src_[pos_++];
            if (ch == '"') {
                return true;
            }
            if (ch == '\\') {
                if (eof()) {
                    err = "Kacis dizisi sonunda beklenmeyen dosya sonu.";
                    return false;
                }
                const char esc = src_[pos_++];
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default:
                        err = std::string("Desteklenmeyen kacis karakteri: \\") + esc;
                        return false;
                }
            } else {
                out.push_back(ch);
            }
        }

        err = "Kapanmamis JSON metni.";
        return false;
    }

    Data::Node* parseValue(Guard::GarbageCollector& gc, std::string& err) {
        skipWs();
        if (eof()) {
            err = "Beklenmeyen JSON sonu.";
            return nullptr;
        }

        const char ch = peek();
        if (ch == '"') {
            std::string strVal;
            if (!parseString(strVal, err)) {
                return nullptr;
            }
            return gc.create<Data::Node>(std::move(strVal));
        }

        if (ch == '[') {
            return parseList(gc, err);
        }

        if (src_.substr(pos_, 4) == "true") {
            pos_ += 4;
            return gc.create<Data::Node>(true);
        }

        if (src_.substr(pos_, 5) == "false") {
            pos_ += 5;
            return gc.create<Data::Node>(false);
        }

        if (src_.substr(pos_, 4) == "null") {
            pos_ += 4;
            return gc.create<Data::Node>(Data::ValueKind::Null);
        }

        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch)) != 0) {
            return parseNumber(gc, err);
        }

        err = std::string("Gecersiz JSON degeri: ") + ch;
        return nullptr;
    }

    Data::Node* parseList(Guard::GarbageCollector& gc, std::string& err) {
        if (!match('[')) {
            err = "'[' bekleniyordu.";
            return nullptr;
        }

        Data::Node* listNode = gc.create<Data::Node>(Data::ValueKind::List);
        if (match(']')) {
            return listNode;
        }

        while (true) {
            Data::Node* item = parseValue(gc, err);
            if (item == nullptr) {
                return nullptr;
            }
            listNode->push_item(gc, item);

            if (match(']')) {
                return listNode;
            }
            if (!match(',')) {
                err = "Liste elemanlari arasinda ',' veya ']' bekleniyordu.";
                return nullptr;
            }
        }
    }

    Data::Node* parseNumber(Guard::GarbageCollector& gc, std::string& err) {
        const std::size_t start = pos_;
        bool isFloat = false;

        if (peek() == '-') {
            ++pos_;
        }
        while (!eof() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
            ++pos_;
        }
        if (!eof() && peek() == '.') {
            isFloat = true;
            ++pos_;
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
                ++pos_;
            }
        }
        if (!eof() && (peek() == 'e' || peek() == 'E')) {
            isFloat = true;
            ++pos_;
            if (!eof() && (peek() == '+' || peek() == '-')) {
                ++pos_;
            }
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
                ++pos_;
            }
        }

        const std::string numStr(src_.substr(start, pos_ - start));
        char* endPtr = nullptr;

        if (isFloat) {
            const double val = std::strtod(numStr.c_str(), &endPtr);
            if (endPtr == numStr.c_str()) {
                err = "Gecersiz ondalikli sayi: " + numStr;
                return nullptr;
            }
            return gc.create<Data::Node>(val);
        }

        const std::int64_t val = static_cast<std::int64_t>(std::strtoll(numStr.c_str(), &endPtr, 10));
        if (endPtr == numStr.c_str()) {
            err = "Gecersiz tam sayi: " + numStr;
            return nullptr;
        }
        return gc.create<Data::Node>(val);
    }

    bool collectObjectSections(
        const std::string& currentPath,
        DocumentMap& outSections,
        Guard::GarbageCollector& gc,
        std::string& err
    ) {
        if (!match('{')) {
            err = "'{' bekleniyordu.";
            return false;
        }

        if (!currentPath.empty()) {
            (void)outSections[currentPath];
        }

        if (match('}')) {
            return true;
        }

        while (true) {
            std::string key;
            if (!parseString(key, err)) {
                return false;
            }
            if (!match(':')) {
                err = "'" + key + "' anahtarindan sonra ':' bekleniyordu.";
                return false;
            }

            skipWs();
            const std::string childPath = currentPath.empty()
                ? key
                : (currentPath + "." + key);

            if (peek() == '{') {
                if (!collectObjectSections(childPath, outSections, gc, err)) {
                    return false;
                }
            } else {
                Data::Node* valNode = parseValue(gc, err);
                if (valNode == nullptr) {
                    return false;
                }
                const std::string targetSection = currentPath.empty() ? key : currentPath;
                outSections[targetSection].fields[key] = valNode;
            }

            if (match('}')) {
                return true;
            }
            if (!match(',')) {
                err = "Nesne alanlari arasinda ',' veya '}' bekleniyordu.";
                return false;
            }
        }
    }

private:
    std::string_view src_;
    std::size_t pos_;
};

} // namespace

JsonToTqdfResult jsonToTqdf(
    std::string_view jsonText,
    Guard::GarbageCollector& gc
) {
    JsonParser parser(jsonText);
    DocumentMap sections;
    std::string err;

    if (!parser.collectObjectSections("", sections, gc, err)) {
        return JsonToTqdfResult{false, {}, err};
    }

    parser.skipWs();
    if (!parser.eof()) {
        return JsonToTqdfResult{false, {}, "JSON sonunda beklenmeyen karakterler var."};
    }

    return JsonToTqdfResult{true, std::move(sections), {}};
}

bool jsonFileToTqdfFile(
    std::string_view jsonPath,
    std::string_view tqdfOutPath,
    Guard::GarbageCollector& gc,
    std::string* outError,
    bool includeExplicitTypes
) {
    std::ifstream ifs{std::string(jsonPath)};
    if (!ifs.is_open()) {
        if (outError != nullptr) {
            *outError = "JSON dosyasi acilamadi: " + std::string(jsonPath);
        }
        return false;
    }

    std::ostringstream oss;
    oss << ifs.rdbuf();

    const auto conv = jsonToTqdf(oss.str(), gc);
    if (!conv.ok) {
        if (outError != nullptr) {
            *outError = conv.error;
        }
        return false;
    }

    return writeTqdfFile(tqdfOutPath, conv.sections, outError, includeExplicitTypes);
}

} 