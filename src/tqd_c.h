#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(TQDF_C_BUILD_SHARED)
    #define TQD_C_API __declspec(dllexport)
  #elif defined(TQDF_C_USE_SHARED)
    #define TQD_C_API __declspec(dllimport)
  #else
    #define TQD_C_API
  #endif
#elif defined(__GNUC__) || defined(__clang__)
  #define TQD_C_API __attribute__((visibility("default")))
#else
  #define TQD_C_API
#endif

typedef struct TqdContext TqdContext;

typedef struct TqdBuffer {
    uint8_t* data;
    size_t size;
} TqdBuffer;

typedef enum TqdStatus {
    TQD_OK = 0,
    TQD_ERR_INVALID_ARG = 1,
    TQD_ERR_IO = 2,
    TQD_ERR_PARSE = 3,
    TQD_ERR_CONVERT = 4,
    TQD_ERR_INTERNAL = 5
} TqdStatus;

TQD_C_API TqdContext* tqd_ctx_create(void);
TQD_C_API void tqd_ctx_destroy(TqdContext* ctx);

TQD_C_API const char* tqd_last_error(const TqdContext* ctx);

TQD_C_API void tqd_buffer_free(TqdBuffer* buf);
TQD_C_API TqdStatus tqd_validate_tqd(TqdContext* ctx, const char* tqd_path);
TQD_C_API TqdStatus tqd_validate_tqd_buffer(TqdContext* ctx, const uint8_t* data, size_t size);

TQD_C_API TqdStatus tqd_convert_tqb_to_tqd(
    TqdContext* ctx,
    const char* bin_path,
    const char* tqd_path,
    int pretty
);

TQD_C_API TqdStatus tqd_convert_tqd_to_tqb(
    TqdContext* ctx,
    const char* tqd_path,
    const char* bin_path
);

TQD_C_API TqdStatus tqd_convert_tqd_to_json(
    TqdContext* ctx,
    const char* tqd_path,
    const char* json_path,
    int indent
);

TQD_C_API TqdStatus tqd_convert_json_to_tqd(
    TqdContext* ctx,
    const char* json_path,
    const char* tqd_path,
    int pretty
);

TQD_C_API TqdStatus tqd_convert_tqb_buffer_to_tqd_buffer(
    TqdContext* ctx,
    const uint8_t* bin_data,
    size_t bin_size,
    int pretty,
    TqdBuffer* out_tqd
);

TQD_C_API TqdStatus tqd_convert_tqd_buffer_to_tqb_buffer(
    TqdContext* ctx,
    const uint8_t* tqd_data,
    size_t tqd_size,
    TqdBuffer* out_bin
);

TQD_C_API TqdStatus tqd_convert_tqd_buffer_to_json_buffer(
    TqdContext* ctx,
    const uint8_t* tqd_data,
    size_t tqd_size,
    int indent,
    TqdBuffer* out_json
);

TQD_C_API TqdStatus tqd_convert_json_buffer_to_tqd_buffer(
    TqdContext* ctx,
    const uint8_t* json_data,
    size_t json_size,
    int pretty,
    TqdBuffer* out_tqd
);


TQD_C_API uint32_t tqd_abi_version(void);

#ifdef __cplusplus
} 
#endif