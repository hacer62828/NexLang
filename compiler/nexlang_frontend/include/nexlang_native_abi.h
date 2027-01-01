#ifndef NEXLANG_NATIVE_ABI_H
#define NEXLANG_NATIVE_ABI_H

#include <stdint.h>

#if defined(_WIN32)
#define NEXLANG_API __declspec(dllimport)
#else
#define NEXLANG_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Borrowed byte span used by exported NexLang functions.
 * The caller owns the memory and must keep it alive for the duration of a call.
 * Typed reads/writes validate every byte range against byte_length.
 */
typedef struct nexlang_buffer {
    void *data;
    uint64_t byte_length;
} nexlang_buffer;

/* Example symbols emitted by tests/valid/native_abi.nexl. */
NEXLANG_API int64_t dme_abi_version(void);
NEXLANG_API int64_t dme_buffer_roundtrip(nexlang_buffer *buffer);

#ifdef __cplusplus
}
#endif

#endif
