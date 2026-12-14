<p align="center">
  <img src="./assets/tqd_icon.png" alt="TQDF Logo" width="128" />
</p>

> Alternative logo formats are available at `./assets/tqd_icon.svg` and `./assets/tqd_icon.bmp`.

# TQDF (Turquoise Data File)

**TQDF** is a modular C++17 data format and library featuring a human-readable text format (`.tqd`), a compact binary format (`.tqb` / `TQDFBIN1` v2), JSON conversion tools, and a single-entry header (`tqd.hpp`) built for game engines and external C++ applications.

---

## Description

**TQDF** represents structured configuration and scene data—section paths, typed key-value fields, scalar values, and lists—in both editable text files (`.tqd`) and fast-loading binary files (`.tqb`).

- **Bidirectional format support:** Read and write `.tqd` documents and convert seamlessly between `.tqd`, `.tqb`, and `JSON`.
- **Single-header facade (`tqd.hpp`):** Expose read, write, and conversion APIs through a single header so external projects or game engines do not need to include internal module headers directly.
- **Compile-time execution modes (`TEST` / `DEV` / `RUN`):** Control test runs, development conversions, and runtime execution cleanly in `main.cpp`.
- **Packaged static library:** Install `libtqdf.a` and public headers (`include/tqdf`) via `CMake` into `dist/tqdf-package` for reuse across projects.

---

## Installation

Follow these steps in order to build the project and generate the reusable package:

1. **Create local compiler/tool path override (`secret/local_paths.cmake`):** Create a `secret` directory at the project root and add `local_paths.cmake` with your local paths (remember to keep `secret/` out of Git tracking):

       mkdir -p secret

   Example `secret/local_paths.cmake`:

       set(CMAKE_C_COMPILER "/clang" CACHE FILEPATH "C compiler" FORCE)
       set(CMAKE_CXX_COMPILER "/clang++" CACHE FILEPATH "C++ compiler" FORCE)
       set(CMAKE_MAKE_PROGRAM "/ninja" CACHE FILEPATH "Ninja program" FORCE)

2. **Check prerequisites:** Make sure a **C++17** compiler (`clang++`, `g++`, or `MSVC`), **CMake** (`3.12+`), and optionally **Ninja** are installed.
3. **Run the build script:**
   - **Linux / macOS (`build.sh`):**

         chmod +x build.sh
         ./build.sh TEST

   - **Windows (`build.bat`):**

         build.bat TEST

4. **Or build and install manually with CMake:**

       cmake -B build -G Ninja -DTQDF_MODE=TEST
       cmake --build build
       cmake --install build --prefix dist/tqdf-package

5. **Verify generated package outputs** inside `dist/tqdf-package`:
   - `dist/tqdf-package/lib/libtqdf.a`
   - `dist/tqdf-package/include/tqdf/tqd.hpp` (plus supporting headers)
   
---

## Syntax

`.tqd` files group typed fields and lists inside `[section]` blocks closed with `[end]`:

    [meta]
        bool enabled: true
        list tags: ["engine", "benchmark", "tokat", "tqdf", "binary"]
        string title: "TQDF Large Convert & Benchmark"
        int version: 3
    [end]

    [chunk_0]
        bool active: true
        int id: 1
        string label: "sector_0"
        float scale: 1.25
        list flags: [true, false, false, true]
        list positions: [0, 0.5, 1, 1.5]
    [end]

    [chunk_0.sub]
        int count: 32
        int mass: 10
        list names: ["node_0_0", "node_0_1", "node_0_2"]
    [end]

Step-by-step syntax rules:

1. **Open and close blocks:** Start a block with `[section_name]` (or dotted paths like `[chunk_0.sub]`) and terminate it with `[end]`.
2. **Declare typed fields:** Write `<type> <key>: <value>` inside a block using types such as `bool`, `int`, `float`, `string`, and `list`.
3. **Write lists:** Enclose comma-separated values inside `[...]`, including mixed numeric/string/bool lists or long arrays.

---

## Types (TQDF Value Model)

Supported value kinds in `Data::ValueKind` and `Data::Node`:

| Type (`ValueKind`) | Description | Example |
| :--- | :--- | :--- |
| `Null` | Null / empty value | `null` |
| `Bool` | Boolean value | `bool active: true` |
| `Int` | 64-bit signed integer (`std::int64_t`) | `int id: 1`, `int scale: 2` |
| `Float` | Double-precision floating-point (`double`) | `float scale: 1.25` |
| `String` | Text string (`std::string`) | `string label: "sector_0"` |
| `List` | Ordered node list (`std::vector<Node*>`) | `list tags: ["engine", "tqdf"]` |
| `Section` | Section / subsection node | `[chunk_0]` ... `[end]` |

---

## Usage

### 1. Include and Call via Single-Header API (`tqd.hpp`)

    #include "tqd.hpp"
    #include <iostream>
    #include <string>

    int main() {
        std::string err;

        const auto loaded = TQDF::readTQD("assets/io_sample");
        if (!loaded.ok) {
            std::cerr << "Read error: " << loaded.error << '\n';
            return 1;
        }

        if (!TQDF::convertTQDtoTQB("assets/io_sample", "assets/io_sample.tqb", &err)) {
            std::cerr << "TQB conversion error: " << err << '\n';
            return 1;
        }

        if (!TQDF::convertTQDtoJSON("assets/io_sample", "assets/io_sample.json", 2, &err)) {
            std::cerr << "JSON conversion error: " << err << '\n';
            return 1;
        }

        return 0;
    }

### 2. Link Against `libtqdf.a` in an External Project

    g++ -std=c++17 app.cpp \
      -Idist/tqdf-package/include/tqdf \
      -Ldist/tqdf-package/lib \
      -ltqdf \
      -o app

### 3. Select a Build Mode (`TQDF_MODE`)

- `TQDF_MODE=TEST`: Runs I/O tests, round-trip conversions, and `250`-iteration read benchmarks.
- `TQDF_MODE=DEV`: Runs development conversion flows.
- `TQDF_MODE=RUN`: Runs the default application/runtime flow.

---

## Conversion Tools

Core I/O and format conversion functions:

- **`writeTQD` / `readTQD` (`writeTqdfFile` / `readTqdfFile`):** Writes `DocumentMap` data to `.tqd` and parses it back.
- **`convertJSONtoTQD` (`jsonToTqdf`):** Converts JSON text/files into `TQDF` sections and writes `.tqd`.
- **`convertTQDtoJSON` (`tqdfToJson`):** Exports `TQDF` sections to formatted (`indent`) JSON.
- **`convertTQDtoTQB` (`tqdfToBin` / `writeTqdfBinFile`):** Encodes `TQDF` sections into `.tqb` using `TQDFBIN1` (`v2`), `uint32_t` lengths, and a deduplicated **string table**.
- **`convertTQBtoTQD` (`binToTqdf` / `readTqdfBinFile`):** Validates `.tqb` payloads, resolves string table entries, and reconstructs `TQDF` sections (`DocumentMap`).

---

## Test Results

Benchmark and round-trip results on a `25`-section (`8190`-byte JSON) dataset over `250` read iterations:

- **JSON -> TQDF -> JSON Round-Trip:** `8190` bytes JSON input/output across `25` sections.
- **TQDF <-> TQB (`v2`) Round-Trip:** `7957` bytes binary payload, `25` restored sections, exact match (`Round-trip match: OK`).
- **Read Performance (`250` iterations):**
  - `readTqdfFile` total: `559681.07 us` (`559.68 ms`) | avg: `2238.72 us`
  - `readTqdfBinFile` total: `86982.31 us` (`86.98 ms`) | avg: `347.93 us`
  - Speedup factor: **`6.43x`**

---

## Performance & Efficiency Status

- **Payload size:** Using `uint32_t` lengths and a deduplicated **string table** in `v2` cut binary size from `9107` bytes to `7957` bytes (**~12.6%** smaller), below the `8190`-byte JSON payload.
- **Read speed:** `readTqdfBinFile` is **~6.43x** faster than `readTqdfFile`, reducing load time on multi-section and list-heavy data.
- **Status & next steps:** `v2` binary conversion, `tqd.hpp` single-header access, `CMake` install rules, and `build.sh` / `build.bat` scripts are in place; end-to-end external project verification of `dist/tqdf-package` is ongoing.