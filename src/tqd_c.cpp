#include "tqd_c.h"
#include "tqd.hpp"

#include <atomic>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

struct TqdContext {
    TQDF::Guard::GarbageCollector gc{};
    TQDF::Parse::Parser parser;
    std::string last_error{};

    TqdContext() : parser(gc) {}
};

namespace {

void set_ctx_error(TqdContext* ctx, const std::string& msg) {
    if (ctx != nullptr) {
        ctx->last_error = msg;
    }
}

void clear_ctx_error(TqdContext* ctx) {
    if (ctx != nullptr) {
        ctx->last_error.clear();
    }
}

bool valid_paths(TqdContext* ctx, const char* a, const char* b) {
    if (ctx == nullptr || a == nullptr || b == nullptr || a[0] == '\0' || b[0] == '\0') {
        set_ctx_error(ctx, "Invalid context or file path argument.");
        return false;
    }
    return true;
}

bool valid_input_buffer(TqdContext* ctx, const uint8_t* data, size_t size) {
    if (ctx == nullptr || data == nullptr || size == 0) {
        set_ctx_error(ctx, "Invalid context or input buffer.");
        return false;
    }
    return true;
}

bool valid_output_buffer(TqdContext* ctx, TqdBuffer* out_buf) {
    if (ctx == nullptr || out_buf == nullptr) {
        set_ctx_error(ctx, "Invalid context or output TqdBuffer pointer.");
        return false;
    }
    out_buf->data = nullptr;
    out_buf->size = 0;
    return true;
}

struct TempFileGuard {
    std::filesystem::path path;

    explicit TempFileGuard(const char* suffix) {
        static std::atomic<uint64_t> counter{0};
        const uint64_t id = counter.fetch_add(1, std::memory_order_relaxed);
        const std::filesystem::path dir = std::filesystem::temp_directory_path();
        path = dir / ("tqdf_c_" + std::to_string(id) + suffix);
    }

    ~TempFileGuard() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }

    TempFileGuard(const TempFileGuard&) = delete;
    TempFileGuard& operator=(const TempFileGuard&) = delete;
};

bool write_bytes_to_file(const std::filesystem::path& path, const uint8_t* data, size_t size, std::string& err) {
    std::ofstream ofs(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        err = "Failed to open temporary file for writing: " + path.string();
        return false;
    }
    ofs.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!ofs.good()) {
        err = "Failed to write temporary file: " + path.string();
        return false;
    }
    return true;
}

bool read_file_to_buffer(const std::filesystem::path& path, TqdBuffer* out_buf, std::string& err) {
    std::ifstream ifs(path, std::ios::in | std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        err = "Failed to open temporary file for reading: " + path.string();
        return false;
    }

    const std::streamsize end_pos = ifs.tellg();
    if (end_pos < 0) {
        err = "Failed to determine temporary file size: " + path.string();
        return false;
    }

    const size_t size = static_cast<size_t>(end_pos);
    ifs.seekg(0, std::ios::beg);

    uint8_t* buf = nullptr;
    if (size > 0) {
        buf = new uint8_t[size];
        ifs.read(reinterpret_cast<char*>(buf), static_cast<std::streamsize>(size));
        if (!ifs.good() && !ifs.eof()) {
            delete[] buf;
            err = "Failed to read temporary file: " + path.string();
            return false;
        }
    }

    out_buf->data = buf;
    out_buf->size = size;
    return true;
}

} // namespace

extern "C" {

TqdContext* tqd_ctx_create(void) {
    try {
        return new TqdContext();
    } catch (...) {
        return nullptr;
    }
}

void tqd_ctx_destroy(TqdContext* ctx) {
    delete ctx;
}

const char* tqd_last_error(const TqdContext* ctx) {
    if (ctx == nullptr) {
        return "Invalid TqdContext pointer.";
    }
    return ctx->last_error.c_str();
}

void tqd_buffer_free(TqdBuffer* buf) {
    if (buf == nullptr) {
        return;
    }
    delete[] buf->data;
    buf->data = nullptr;
    buf->size = 0;
}

TqdStatus tqd_validate_tqd(TqdContext* ctx, const char* tqd_path) {
    if (ctx == nullptr || tqd_path == nullptr || tqd_path[0] == '\0') {
        set_ctx_error(ctx, "Invalid context or tqd_path.");
        return TQD_ERR_INVALID_ARG;
    }

    try {
        const auto res = TQDF::readTQD(tqd_path, ctx->gc, ctx->parser);
        if (!res.ok) {
            set_ctx_error(ctx, res.error.empty() ? "Failed to read TQD file." : res.error);
            return TQD_ERR_PARSE;
        }
        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_validate_tqd.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_validate_tqd_buffer(TqdContext* ctx, const uint8_t* data, size_t size) {
    if (!valid_input_buffer(ctx, data, size)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        TempFileGuard tmp(".tqd");
        std::string io_err;
        if (!write_bytes_to_file(tmp.path, data, size, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }
        return tqd_validate_tqd(ctx, tmp.path.string().c_str());
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_validate_tqd_buffer.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_tqb_to_tqd(
    TqdContext* ctx,
    const char* bin_path,
    const char* tqd_path,
    int pretty
) {
    if (!valid_paths(ctx, bin_path, tqd_path)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        std::string err;
        const bool ok = TQDF::convertTQBtoTQD(
            bin_path, tqd_path, ctx->gc, ctx->parser, &err, pretty != 0
        );
        if (!ok) {
            set_ctx_error(ctx, err.empty() ? "TQB to TQD conversion failed." : err);
            return TQD_ERR_CONVERT;
        }
        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_tqb_to_tqd.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_tqd_to_tqb(
    TqdContext* ctx,
    const char* tqd_path,
    const char* bin_path
) {
    if (!valid_paths(ctx, tqd_path, bin_path)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        std::string err;
        const bool ok = TQDF::convertTQDtoTQB(
            tqd_path, bin_path, ctx->gc, ctx->parser, &err
        );
        if (!ok) {
            set_ctx_error(ctx, err.empty() ? "TQD to TQB conversion failed." : err);
            return TQD_ERR_CONVERT;
        }
        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_tqd_to_tqb.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_tqd_to_json(
    TqdContext* ctx,
    const char* tqd_path,
    const char* json_path,
    int indent
) {
    if (!valid_paths(ctx, tqd_path, json_path)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        std::string err;
        const bool ok = TQDF::convertTQDtoJSON(
            tqd_path, json_path, ctx->gc, ctx->parser, indent, &err
        );
        if (!ok) {
            set_ctx_error(ctx, err.empty() ? "TQD to JSON conversion failed." : err);
            return TQD_ERR_CONVERT;
        }
        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_tqd_to_json.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_json_to_tqd(
    TqdContext* ctx,
    const char* json_path,
    const char* tqd_path,
    int pretty
) {
    if (!valid_paths(ctx, json_path, tqd_path)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        std::string err;
        const bool ok = TQDF::convertJSONtoTQD(
            json_path, tqd_path, ctx->gc, &err, pretty != 0
        );
        if (!ok) {
            set_ctx_error(ctx, err.empty() ? "JSON to TQD conversion failed." : err);
            return TQD_ERR_CONVERT;
        }
        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_json_to_tqd.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_tqb_buffer_to_tqd_buffer(
    TqdContext* ctx,
    const uint8_t* bin_data,
    size_t bin_size,
    int pretty,
    TqdBuffer* out_tqd
) {
    if (!valid_input_buffer(ctx, bin_data, bin_size) || !valid_output_buffer(ctx, out_tqd)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        TempFileGuard in_tmp(".tqb");
        TempFileGuard out_tmp(".tqd");
        std::string io_err;
        if (!write_bytes_to_file(in_tmp.path, bin_data, bin_size, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        const TqdStatus st = tqd_convert_tqb_to_tqd(
            ctx, in_tmp.path.string().c_str(), out_tmp.path.string().c_str(), pretty
        );
        if (st != TQD_OK) {
            return st;
        }

        if (!read_file_to_buffer(out_tmp.path, out_tqd, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_tqb_buffer_to_tqd_buffer.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_tqd_buffer_to_tqb_buffer(
    TqdContext* ctx,
    const uint8_t* tqd_data,
    size_t tqd_size,
    TqdBuffer* out_bin
) {
    if (!valid_input_buffer(ctx, tqd_data, tqd_size) || !valid_output_buffer(ctx, out_bin)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        TempFileGuard in_tmp(".tqd");
        TempFileGuard out_tmp(".tqb");
        std::string io_err;
        if (!write_bytes_to_file(in_tmp.path, tqd_data, tqd_size, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        const TqdStatus st = tqd_convert_tqd_to_tqb(
            ctx, in_tmp.path.string().c_str(), out_tmp.path.string().c_str()
        );
        if (st != TQD_OK) {
            return st;
        }

        if (!read_file_to_buffer(out_tmp.path, out_bin, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_tqd_buffer_to_tqb_buffer.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_tqd_buffer_to_json_buffer(
    TqdContext* ctx,
    const uint8_t* tqd_data,
    size_t tqd_size,
    int indent,
    TqdBuffer* out_json
) {
    if (!valid_input_buffer(ctx, tqd_data, tqd_size) || !valid_output_buffer(ctx, out_json)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        TempFileGuard in_tmp(".tqd");
        TempFileGuard out_tmp(".json");
        std::string io_err;
        if (!write_bytes_to_file(in_tmp.path, tqd_data, tqd_size, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        const TqdStatus st = tqd_convert_tqd_to_json(
            ctx, in_tmp.path.string().c_str(), out_tmp.path.string().c_str(), indent
        );
        if (st != TQD_OK) {
            return st;
        }

        if (!read_file_to_buffer(out_tmp.path, out_json, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_tqd_buffer_to_json_buffer.");
        return TQD_ERR_INTERNAL;
    }
}

TqdStatus tqd_convert_json_buffer_to_tqd_buffer(
    TqdContext* ctx,
    const uint8_t* json_data,
    size_t json_size,
    int pretty,
    TqdBuffer* out_tqd
) {
    if (!valid_input_buffer(ctx, json_data, json_size) || !valid_output_buffer(ctx, out_tqd)) {
        return TQD_ERR_INVALID_ARG;
    }

    try {
        TempFileGuard in_tmp(".json");
        TempFileGuard out_tmp(".tqd");
        std::string io_err;
        if (!write_bytes_to_file(in_tmp.path, json_data, json_size, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        const TqdStatus st = tqd_convert_json_to_tqd(
            ctx, in_tmp.path.string().c_str(), out_tmp.path.string().c_str(), pretty
        );
        if (st != TQD_OK) {
            return st;
        }

        if (!read_file_to_buffer(out_tmp.path, out_tqd, io_err)) {
            set_ctx_error(ctx, io_err);
            return TQD_ERR_IO;
        }

        clear_ctx_error(ctx);
        return TQD_OK;
    } catch (const std::exception& ex) {
        set_ctx_error(ctx, ex.what());
        return TQD_ERR_INTERNAL;
    } catch (...) {
        set_ctx_error(ctx, "Unknown C++ exception in tqd_convert_json_buffer_to_tqd_buffer.");
        return TQD_ERR_INTERNAL;
    }
}

uint32_t tqd_abi_version(void) {
    return 2u;
}

} 