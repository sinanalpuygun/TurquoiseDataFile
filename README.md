<p align="center">
  <img src="./assets/tqd_icon.png" alt="TQDF Logo" width="128" />
</p>

> Alternative logo formats are available at `./assets/tqd_icon.svg` and `./assets/tqd_icon.bmp`.

# TQDF (Turquoise Data File)

**TQDF** is a modular C++17 data format and library featuring a human-readable text format (`.tqd`), a compact binary format (`.tqb` / `TQDFBIN1` v2), JSON conversion tools, a chained section/value query layer (`SectionQuery` & `ValueRef`), and a single-entry header (`tqd.hpp`) built for game engines and external C++ applications.

---

## Description

**TQDF** represents structured configuration and scene data—section paths, typed or default-string key-value fields, scalar values, and lists—in both editable text files (`.tqd`) and fast-loading binary files (`.tqb`).

- **Bidirectional format support:** Read and write `.tqd` documents and convert between `.tqd`, `.tqb`, and `JSON`.
- **Chained section & value queries:** Navigate headers (`header`), subheaders (`subheader`), and fields (`child`) over `IO::DocumentMap` (directly via `loaded.query()` or `TQDF::Query::SectionQuery(loaded.sections)`), then inspect values safely through `ValueRef`.
- **Single-header facade (`tqd.hpp`):** Expose read, write, conversion, and query APIs through a single header for external projects and game engines.
- **Clean build vs. test separation:** `build.sh` / `build.bat` builds the clean package (`TQDF_BUILD_TESTS=OFF`, `TQDF_MODE=RUN`) into `dist/tqdf-package` without test sources, while `run.sh` / `run.bat` handles test execution (`TQDF_BUILD_TESTS=ON`) and mode flows (`TEST` / `DEV` / `RUN`).
- **Packaged static library:** Install `libtqdf.a` and public headers (`include/tqdf`) via `CMake` into `dist/tqdf-package`.

---

## Installation

1. **Create local compiler/tool path override (`secret/local_paths.cmake`):**

   ```bash
   mkdir -p secret
   ```

   ```cmake
   set(CMAKE_C_COMPILER "/clang" CACHE FILEPATH "C compiler" FORCE)
   set(CMAKE_CXX_COMPILER "/clang++" CACHE FILEPATH "C++ compiler" FORCE)
   set(CMAKE_MAKE_PROGRAM "/ninja" CACHE FILEPATH "Ninja program" FORCE)
   ```

2. **Check prerequisites:** A **C++17** compiler (`clang++`, `g++`, or `MSVC`), **CMake** (`3.12+`), and optionally **Ninja**.

3. **Build the clean package (`build.sh` / `build.bat` — no test sources included):**
   - **Linux / macOS (`build.sh`):**
     ```bash
     chmod +x build.sh
     ./build.sh
     ```
   - **Windows (`build.bat`):**
     ```bat
     build.bat
     ```

4. **Run tests and dev/run flows (`run.sh` / `run.bat`):**
   - **Linux / macOS (`run.sh`):**
     ```bash
     chmod +x run.sh
     ./run.sh TEST
     ```
   - **Windows (`run.bat`):**
     ```bat
     run.bat TEST
     ```

5. **Or build and install manually with CMake:**

   ```bash
   cmake -B build -G Ninja -DTQDF_BUILD_TESTS=OFF -DTQDF_MODE=RUN
   cmake --build build
   cmake --install build --prefix dist/tqdf-package
   ```

6. **Verify generated package outputs in `dist/tqdf-package`:**
   - `dist/tqdf-package/lib/libtqdf.a`
   - `dist/tqdf-package/include/tqdf/tqd.hpp` (plus supporting headers)

---

## Syntax

`.tqd` files group fields and lists inside `[section]` blocks closed with `[end]`. When a type prefix is omitted next to a variable name, `.tqd` treats it as a string by default:

```tqd
[meta]
    bool enabled: true,
    list tags: ["engine", "benchmark", "tokat", "tqdf", "binary"],
    title: "TQDF Large Convert & Benchmark",
    int version: 3
[end]

[chunk_0]
    @t str title,
    @t float scale:1.25,
    bool active: true,
    int id: 1,
    label: "sector_0",
    list flags: [true, false, false, true],
    list positions: [0, 0.5, 1, 1.5]
[end]

[chunk_0.sub]
    title: "sub chunk0",
    float scale:1.25,
    int count: 32,
    int mass: 10,
    list names: ["node_0_0", "node_0_1", "node_0_2"]
[end]
```

Rules:

1. **Blocks:** Start a block with `[section_name]` or dotted path `[chunk_0.sub]` and terminate it with `[end]`.
2. **Fields:** Write `key: value` or `<type> key: value` inside a block; omitting `<type>` defaults to string.
3. **Lists:** Enclose comma-separated values inside `[...]`.

---

## Types (TQDF Value Model)

Supported value kinds in `Data::ValueKind` and `Data::Node`:

| Type (`ValueKind`) | Description | Example |
| :--- | :--- | :--- |
| `Null` | Null / empty value | `null` |
| `Bool` | Boolean value | `bool active: true` |
| `Int` | 64-bit signed integer (`std::int64_t`) | `int id: 1`, `int scale: 2` |
| `Float` | Double-precision floating-point (`double`) | `float scale: 1.25` |
| `String` | Text string (`std::string` / `std::string_view`), also the default when no type prefix is given | `label: "sector_0"` |
| `List` | Ordered node list (`std::vector<const Data::Node*>`) | `list tags: ["engine", "tqdf"]` |
| `Section` | Section / subsection node | `[chunk_0]` ... `[end]` |

---

## Templates (`@t`)

`@t` directives define section-scoped field templates inside a `[section]` block. They let you declare expected field names, optional type hints, and optional default values for entries in that block or child sections.

### Syntax

```tqd
[chunk_0]
    @t name,
    @t str title,
    @t int count: 32,
    @t float scale: 1.25,
    bool active: true
[end]
```

- **Untyped directive (`@t name`):** Declares a template rule for `name` without forcing an explicit type prefix.
- **Typed directive (`@t <type> name`):** Declares the expected type (`str`, `int`, `float`, `bool`, `list`) for `name`.
- **Default value (`@t <type> name: <value>`):** Supplies a raw default value alongside the template rule.
- **Comma delimiter:** Follow the same block delimiter rule as fields: append `,` on every line except the last entry before `[end]`.

### Rules & Round-Trip Behavior

- **Section scoping:** Template rules are stored per section (`entry.templates` / `templateRulesBySection()`), so `[meta]` rules do not automatically leak into unrelated sections unless parsed into that section's rules.
- **Control & NUL hygiene:** Raw template values are sanitized (`cleanRawValue`) to strip `\0`, ASCII control characters, and outer whitespace before serialization so no NUL leakage appears in `.tqd` output.
- **Null / missing fields:** A field present in `entry.fields` with `Null` kind is still preserved during serialization so type/presence checks (such as `meta -> data`) do not lose keys on round-trip.
- **Float `.0` retention:** Numeric defaults and serialized `float` values retain `.0` / decimal formatting where required so integer-valued floats do not collapse into plain integers during round-trip.

### Example: Templates with Child Sections

```tqd
[meta]
    @t str data,
    @t float x,
    @t int y: 0,
    string title: "TQDF IO Test",
    int version: 2,
    bool enabled: true,
    float z: 0.0
[end]

[meta.physics]
    str data: "01",
    float x: 1.0,
    int y: 2,
    float gravity: 9.81,
    list samples: [1, 2.5, "tokat", true]
[end]
```

---


## Usage

### 1. Quick File Selection & Querying (`header` -> `subheader` -> `child` -> Type)

```cpp
#include "tqd.hpp"
#include <cstddef>
#include <iostream>
#include <string_view>

namespace {

constexpr std::string_view kConfigFile = "config/app.tqd";

} // namespace

int main() {
    const auto doc = TQDF::readTQD(kConfigFile);
    if (!doc.ok) {
        std::cerr << "Read error: " << doc.error << '\n';
        return 1;
    }

    // String: header -> subheader -> child -> asString()
    const auto host = doc.query()
        .header("network")
        .subheader("endpoint")
        .child("host")
        .asString();
    if (host.has_value()) {
        std::cout << "Host: " << *host << '\n';
    }

    // Int: header -> subheader -> child -> asInt()
    const auto port = doc.query()
        .header("network")
        .subheader("endpoint")
        .child("port")
        .asInt();
    if (port.has_value()) {
        std::cout << "Port: " << *port << '\n';
    }

    // Bool: header -> child -> asBool()
    const auto enabled = doc.query()
        .header("app")
        .child("enabled")
        .asBool();
    if (enabled.has_value()) {
        std::cout << "Enabled: " << (*enabled ? "true" : "false") << '\n';
    }

    // Float: header -> child -> asFloat()
    const auto scale = doc.query()
        .header("app")
        .child("scale")
        .asFloat();
    if (scale.has_value()) {
        std::cout << "Scale: " << *scale << '\n';
    }

    // List: header -> subheader -> child -> items() / item(index)
    const auto tagsRef = doc.query()
        .header("app")
        .subheader("meta")
        .child("tags");
    if (tagsRef.exists()) {
        std::cout << "Tag count: " << tagsRef.items().size() << '\n';
        const auto firstTag = tagsRef.item(std::size_t{0}).asString();
        if (firstTag.has_value()) {
            std::cout << "First tag: " << *firstTag << '\n';
        }
    }

    return 0;
}
```

### 2. Convert Between `.tqd`, `.tqb`, and `.json`

```cpp
#include "tqd.hpp"
#include <iostream>
#include <string>

int main() {
    std::string err;

    // .tqd -> .tqb
    if (!TQDF::convertTQDtoTQB("config/app.tqd", "config/app.tqb", &err)) {
        std::cerr << "TQB conversion error: " << err << '\n';
        return 1;
    }

    // .tqb -> .tqd
    if (!TQDF::convertTQBtoTQD("config/app.tqb", "config/app_restored.tqd", &err, true)) {
        std::cerr << "TQD restore error: " << err << '\n';
        return 1;
    }

    // .tqd -> .json
    if (!TQDF::convertTQDtoJSON("config/app.tqd", "config/app.json", 2, &err)) {
        std::cerr << "JSON conversion error: " << err << '\n';
        return 1;
    }

    // .json -> .tqd
    if (!TQDF::convertJSONtoTQD("config/app.json", "config/app_from_json.tqd", &err, true)) {
        std::cerr << "JSON to TQD conversion error: " << err << '\n';
        return 1;
    }

    return 0;
}
```

### 3. Link Against `libtqdf.a` in an External Project

```bash
g++ -std=c++17 app.cpp \
  -Idist/tqdf-package/include/tqdf \
  -Ldist/tqdf-package/lib \
  -ltqdf \
  -o app
```

### 4. Build Script (`build.sh` / `build.bat`) vs. Run Script (`run.sh` / `run.bat`)

- `build.sh` / `build.bat`: Builds the clean package (`TQDF_BUILD_TESTS=OFF`, `TQDF_MODE=RUN`) and installs `libtqdf.a` and headers into `dist/tqdf-package` without compiling `test/*.cpp`.
- `run.sh` / `run.bat`: Runs `TEST`, `DEV`, and `RUN` flows (with `TQDF_BUILD_TESTS=ON` for tests).

---

## Query & Value API Reference

### `TQDF::ReadTqdResult` & `TQDF::readTQD`

- `ReadTqdResult readTQD(std::string_view filePath)`: **Takes** `std::string_view filePath`; **returns** `ReadTqdResult` (`ok`, `sections`, `error`) using `sharedGc()` and `sharedParser()`.
- `Query::SectionQuery ReadTqdResult::query() const noexcept`: **Takes** nothing; **returns** `Query::SectionQuery{sections}` over the loaded `IO::DocumentMap`.

### `TQDF::Query::SectionQuery`

- **Purpose:** Traverses `IO::DocumentMap` paths across top-level headers, subheaders, and child fields (ASCII case-insensitive matching).
- `explicit SectionQuery(const IO::DocumentMap& sections) noexcept`: **Takes** `const IO::DocumentMap& sections`; **returns** a `SectionQuery` rooted at that map.
- `bool exists() const noexcept`: **Takes** nothing; **returns** `true` if `sections_` is non-null, `path_` is non-empty, and the joined dotted path exists in `sections_`.
- `SectionQuery header(std::string_view name) const`: **Takes** a top-level section name (`std::string_view`); **returns** a new `SectionQuery` with path reset to `[lowercase(name)]` (or empty/null if `sections_` is null).
- `SectionQuery subheader(std::string_view name) const`: **Takes** a subheader name (`std::string_view`); **returns** a new `SectionQuery` with `lowercase(name)` appended to the current path (or empty/null if `sections_` is null or `path_` is empty).
- `ValueRef child(std::string_view key) const`: **Takes** a field key (`std::string_view`) within the current section path; **returns** a `ValueRef` wrapping the matching `const Data::Node*` (or `ValueRef{nullptr}` if not found).

### `TQDF::Query::ValueRef`

- **Purpose:** Provides safe, non-owning read access to a `const Data::Node*` field or list element.
- `explicit ValueRef(const Data::Node* node) noexcept`: **Takes** `const Data::Node* node`; **returns** a `ValueRef` wrapping `node`.
- `bool exists() const noexcept`: **Takes** nothing; **returns** `true` if `node_ != nullptr` and `node_->kind() != Data::ValueKind::Null`.
- `const Data::Node* node() const noexcept`: **Takes** nothing; **returns** the underlying `const Data::Node*` pointer (`nullptr` if none).
- `Data::ValueKind kind() const noexcept`: **Takes** nothing; **returns** `node_->kind()` if `node_` is non-null, otherwise `Data::ValueKind::Null`.
- `std::optional<bool> asBool() const noexcept`: **Takes** nothing; **returns** `std::optional<bool>` containing `node_->as_bool()` when `kind() == Data::ValueKind::Bool`, else `std::nullopt`.
- `std::optional<std::int64_t> asInt() const noexcept`: **Takes** nothing; **returns** `std::optional<std::int64_t>` containing `node_->as_int()` when `kind() == Data::ValueKind::Int`, else `std::nullopt`.
- `std::optional<double> asFloat() const noexcept`: **Takes** nothing; **returns** `std::optional<double>` containing `node_->as_float()` when `kind() == Data::ValueKind::Float`, else `std::nullopt`.
- `std::optional<std::string_view> asString() const noexcept`: **Takes** nothing; **returns** `std::optional<std::string_view>` wrapping `node_->as_string()` when `kind() == Data::ValueKind::String`, else `std::nullopt`.
- `std::vector<ValueRef> items() const`: **Takes** nothing; **returns** `std::vector<ValueRef>` of all elements when `kind() == Data::ValueKind::List`, or an empty vector otherwise.
- `ValueRef item(std::size_t index) const`: **Takes** `std::size_t index`; **returns** the `ValueRef` at `index` when `kind() == Data::ValueKind::List` and `index < size()`, else `ValueRef{nullptr}`.

---

## Conversion Tools

- **`writeTQD` / `readTQD` (`writeTqdfFile` / `readTqdfFile`):** Writes `IO::DocumentMap` data to `.tqd` and parses it back.
- **`convertJSONtoTQD` (`jsonToTqdf`):** Converts JSON text/files into `TQDF` sections and writes `.tqd`.
- **`convertTQDtoJSON` (`tqdfToJson`):** Exports `TQDF` sections to formatted (`indent`) JSON.
- **`convertTQDtoTQB` (`tqdfToBin` / `writeTqdfBinFile`):** Encodes `TQDF` sections into `.tqb` using `TQDFBIN1` (`v2`), `uint32_t` lengths, and a deduplicated **string table**.
- **`convertTQBtoTQD` (`binToTqdf` / `readTqdfBinFile`):** Validates `.tqb` payloads, resolves string table entries, and reconstructs `TQDF` sections (`IO::DocumentMap`).

---

## Test Results

Benchmark and round-trip results on a `25`-section (`8190`-byte JSON) dataset over `250` read iterations:

- **JSON -> TQDF -> JSON Round-Trip:** `8190` bytes JSON input/output across `25` sections.
- **TQDF <-> TQB (`v2`) Round-Trip:** `7957` bytes binary payload, `25` restored sections, exact match (`Round-trip match: OK`).
- **Read Performance (`250` iterations):**
  - `readTqdfFile` total: `982.81 ms` | avg: `3.93 ms`
  - `readTqdfBinFile` total: `150.19 ms` | avg: `600.75 us`
  - Speedup factor: **`6.54x`**

---

## Performance & Efficiency Status

- **Payload size:** Using `uint32_t` lengths and a deduplicated **string table** in `v2` cut binary size from `9107` bytes to `7957` bytes (**~12.6%** smaller), below the `8190`-byte JSON payload.
- **Read speed:** `readTqdfBinFile` is **~6.54x** faster than `readTqdfFile`, reducing load time on multi-section and list-heavy data.
- **Status & next steps:** `v2` binary conversion, `tqd.hpp` single-header access, `ReadTqdResult::query()` / `SectionQuery` / `ValueRef` lookup APIs, `CMake` install rules, and `build.sh` / `build.bat` scripts are in place; end-to-end external project verification of `dist/tqdf-package` is ongoing.