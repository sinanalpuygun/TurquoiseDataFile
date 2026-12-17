#pragma once

#include "io_writer.hpp"

#include "value_ref.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace TQDF::Query {

class SectionQuery {
public:
    explicit SectionQuery(const IO::DocumentMap& sections) noexcept;

    [[nodiscard]] bool exists() const noexcept;
    [[nodiscard]] SectionQuery header(std::string_view name) const;
    [[nodiscard]] SectionQuery subheader(std::string_view name) const;
    [[nodiscard]] ValueRef child(std::string_view key) const;

private:
    SectionQuery(const IO::DocumentMap* sections, std::vector<std::string> path) noexcept;

    const IO::DocumentMap* sections_{nullptr};
    std::vector<std::string> path_{};
};

} // namespace TQDF::Query