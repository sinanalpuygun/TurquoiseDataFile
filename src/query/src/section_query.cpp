#include "section_query.hpp"
#include "value_node.hpp"
#include <cctype>
#include <utility>

namespace TQDF::Query {

namespace {

std::string toLowerAscii(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (char ch : input) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return out;
}

std::string joinPath(const std::vector<std::string>& parts) {
    std::string joined;
    for (const std::string& p : parts) {
        if (!joined.empty()) {
            joined.push_back('.');
        }
        joined += p;
    }
    return joined;
}

} // namespace

SectionQuery::SectionQuery(const IO::DocumentMap& sections) noexcept
    : sections_(&sections), path_{} {}

SectionQuery::SectionQuery(const IO::DocumentMap* sections, std::vector<std::string> path) noexcept
    : sections_(sections), path_(std::move(path)) {}

bool SectionQuery::exists() const noexcept {
    if (sections_ == nullptr || path_.empty()) {
        return false;
    }
    return sections_->find(joinPath(path_)) != sections_->end();
}

SectionQuery SectionQuery::header(std::string_view name) const {
    if (sections_ == nullptr) {
        return SectionQuery{nullptr, {}};
    }
    std::vector<std::string> nextPath{toLowerAscii(name)};
    return SectionQuery{sections_, std::move(nextPath)};
}

SectionQuery SectionQuery::subheader(std::string_view name) const {
    if (sections_ == nullptr || path_.empty()) {
        return SectionQuery{nullptr, {}};
    }
    std::vector<std::string> nextPath = path_;
    nextPath.push_back(toLowerAscii(name));
    return SectionQuery{sections_, std::move(nextPath)};
}

ValueRef SectionQuery::child(std::string_view key) const {
    if (sections_ == nullptr || path_.empty()) {
        return ValueRef{nullptr};
    }

    const auto secIt = sections_->find(joinPath(path_));
    if (secIt == sections_->end()) {
        return ValueRef{nullptr};
    }

    const std::string targetKey = toLowerAscii(key);
    for (const auto& [fieldKey, fieldVal] : secIt->second.fields) {
        if (toLowerAscii(fieldKey) == targetKey) {
            return ValueRef{static_cast<const Data::Node*>(fieldVal)};
        }
    }

    return ValueRef{nullptr};
}

} // namespace TQDF::Query