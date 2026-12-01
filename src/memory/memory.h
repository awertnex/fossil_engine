/**
 *  Copyright 2026 Lily Awertnex
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 */

/**
 *  @file memory.h
 *
 *  @brief main memory module header; memory management.
 */

#ifndef FSL_MEMORY_H
#define FSL_MEMORY_H

#include "../common/api.h"
#include "../common/limits.h"

#include "memory_types.h"

/* ---- section: tools ------------------------------------------------------ */

#define fsl_arr_len(x) \
    ((u64)sizeof(x) / sizeof(x[0]))

/* ---- section: definitions ------------------------------------------------ */

#define FSL_OFFSET_INVALID FSL_U64_MAX

#define fsl_mem_array_init(x) \
    fsl_mem_array_init_func(x)

#define fsl_mem_array_push(x, data, size) \
    fsl_mem_array_push_func(x, data, size)

#define fsl_mem_array_free(x) \
    fsl_mem_array_free_func(x)

#define fsl_mem_alloc(x, size, name) \
    fsl_mem_alloc_func(x, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_alloc_memb(x, memb, size, name) \
    fsl_mem_alloc_memb_func(x, memb, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_alloc_buf(x, memb, size, name) \
    fsl_mem_alloc_buf_func(x, memb, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_alloc_key_val(x, memb, size_key, size_val, name) \
    fsl_mem_alloc_key_val_func(x, memb, size_key, size_val, name, __BASE_FILE__, __LINE__)

#define fsl_mem_realloc(x, size, name) \
    fsl_mem_realloc_func(x, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_realloc_memb(x, memb, size, name) \
    fsl_mem_realloc_memb_func(x, memb, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_free(x, size, name) \
    fsl_mem_free_func(x, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_free_buf(x, name) \
    fsl_mem_free_buf_func(x, name, __BASE_FILE__, __LINE__)

#define fsl_mem_free_key_val(x, name) \
    fsl_mem_free_key_val_func(x, name, __BASE_FILE__, __LINE__)

#define fsl_mem_clear(x, size, name) \
    fsl_mem_clear_func(x, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_map(x, size, name) \
    fsl_mem_map_func(x, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_commit(x, offset, size, name) \
    fsl_mem_commit_func(x, offset, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_remap(x, size_old, size_new, name) \
    fsl_mem_remap_func(x, size_old, size_new, name, __BASE_FILE__, __LINE__)

#define fsl_mem_unmap(x, size, name) \
    fsl_mem_unmap_func(x, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_arena_init(x, name) \
    fsl_mem_arena_init_func(x, name, __BASE_FILE__, __LINE__)

#define fsl_mem_arena_callback_remap_set(x, func, data, name) \
    fsl_mem_arena_callback_remap_set_func(x, func, data, name, __BASE_FILE__, __LINE__)

#define fsl_mem_arena_push(arena, handle, size, name) \
    fsl_mem_arena_push_func(arena, handle, size, name, __BASE_FILE__, __LINE__)

#define fsl_mem_arena_pop(handle, name) \
    fsl_mem_arena_pop_func(handle, name, __BASE_FILE__, __LINE__)

#define fsl_mem_arena_free(x, name) \
    fsl_mem_arena_free_func(x, name, __BASE_FILE__, __LINE__)

#define fsl_mem_handle_get(handle) \
    fsl_mem_handle_get_func(handle)

#define fsl_mem_handle_cache(handle) \
    fsl_mem_handle_cache_func(handle)

/* ---- section: declarations ----------------------------------------------- */

/**
 *  @brief engine's global memory arena, used to manage all heap memory inside
 *  the engine.
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_internal;

/**
 *  @brief engine's sub-data memory arena, for any data that belongs to an asset
 *  (e.g., a vertex buffer).
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_sub_data_internal;

/**
 *  @brief engine's global @ref fsl_asset.name memory arena, for storing runtime
 *  asset names.
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_name_internal;

/**
 *  @brief engine's global @ref fsl_asset.name_id memory arena, for storing
 *  runtime asset internal names.
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_name_id_internal;

/**
 *  @brief engine's global @ref fsl_asset.file memory arena, for storing runtime
 *  asset file names.
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_file_internal;

/**
 *  @brief engine's global @ref fsl_asset.path memory arena, for storing runtime
 *  asset parent directories.
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_path_internal;

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @brief initialize (allocate) an array using @ref fsl_mem_alloc().
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_array_init_func(fsl_array *array);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param array array to push data to.
 *  @param data data to push to array (if `NULL`, array will just expand).
 *  @param size size of data, in bytes.
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_array_push_func(fsl_array *array, void *data, u64 size);

/**
 *  @brief free an array using @ref fsl_mem_free().
 *
 *  @note called indirectly via a macro-wrapper.
 */
FSLAPI void fsl_mem_array_free_func(fsl_array *array);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_alloc_func(void **x, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param memb number of members.
 *  @param size member size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_alloc_memb_func(void **x, u64 memb, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param memb number of members.
 *  @param size member size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_alloc_buf_func(fsl_buf *x, u64 memb, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param memb number of members per buffer.
 *  @param size_key `x->key` member size, in bytes.
 *  @param size_val `x->val` member size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_alloc_key_val_func(fsl_key_value *x, u64 memb,
        u64 size_key, u64 size_val,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_realloc_func(void **x, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param memb number of members.
 *  @param size member size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_realloc_memb_func(void **x, u64 memb, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 */
FSLAPI void fsl_mem_free_func(void **x, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param name symbol name (for logging).
 */
FSLAPI void fsl_mem_free_buf_func(fsl_buf *x, const str *name,
        const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param name symbol name (for logging).
 */
FSLAPI void fsl_mem_free_key_val_func(fsl_key_value *x,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_clear_func(void *x, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief reserve a block of memory for `*x`.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  implemented in `platform_<PLATFORM>.c`.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_map_func(void **x, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief commit a block of mapped memory for `*x`.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  implemented in `platform_<PLATFORM>.c`.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_commit_func(void **x, void *offset, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief remap a block of memory for `*x`.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  implemented in `platform_<PLATFORM>.c`.
 *
 *  @param size_old old size, in bytes.
 *  @param size_new new size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_remap_func(void **x, u64 size_old, u64 size_new,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief unmap a block of memory `*x`.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  implemented in `platform_<PLATFORM>.c`.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 */
FSLAPI void fsl_mem_unmap_func(void **x, u64 size,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief allocate and initialize a memory arena.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_arena_init_func(fsl_mem_arena *x,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief set a remap callback for a memory arena.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_arena_callback_remap_set_func(fsl_mem_arena *x,
        fsl_mem_arena_remap_func func, void *data, const str *name,
        const str *src_file, u64 src_line);

/**
 *  @brief reserve a block of available memory in arena `x` and grow arena if
 *  needed and initialize `handle` metadata.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  handle's metadata:
 *      - a reference to the arena.
 *      - the handle's allocated offset from the arena's base pointer.
 *      - the handle's allocated size.
 *
 *  @param size size, in bytes.
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_arena_push_func(fsl_mem_arena *x, fsl_mem_handle *handle,
        u64 size, const str *name, const str *src_file, u64 src_line);

/**
 *  @brief remove a memory handle from arena `x` and invalidate it.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  @param name symbol name (for logging).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
FSLAPI u32 fsl_mem_arena_pop_func(fsl_mem_handle *handle,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief free a memory arena.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  implemented in `platform_<PLATFORM>.c`.
 *
 *  @param name symbol name (for logging).
 */
FSLAPI void fsl_mem_arena_free_func(fsl_mem_arena *x,
        const str *name, const str *src_file, u64 src_line);

/**
 *  @brief get a memory address from `handle`. (that was previously pushed onto
 *  a memory arena)
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  @return `NULL` on failure.
 */
FSLAPI void *fsl_mem_handle_get_func(fsl_mem_handle handle);

/**
 *  @brief cache a handle's memory address.
 *
 *  @note called indirectly via a macro-wrapper.
 *
 *  cached pointer is at @ref handle->p.
 */
FSLAPI void fsl_mem_handle_cache_func(fsl_mem_handle *handle);

/**
 *  @brief similar to 'printf("%b\n", x)' but only output `bit_count` bits.
 */
FSLAPI void fsl_bits_print(u64 x, u8 bit_count);

/**
 *  @brief swap bits of `c1` and `s2` with each other. (without a `temp`
 *  variable)
 */
FSLAPI void fsl_bits_swap(char *c1, char *c2);

/**
 *  @brief swap bits of 'a' and 'b' with each other. (without a `temp` variable)
 */
FSLAPI void fsl_bits_swap_u8(u8 *a, u8 *b);

/**
 *  @brief swap bits of 'a' and 'b' with each other. (without a `temp` variable)
 */
FSLAPI void fsl_bits_swap_u32(u32 *a, u32 *b);

/**
 *  @brief swap bits of 'a' and 'b' with each other. (without a `temp` variable)
 */
FSLAPI void fsl_bits_swap_u64(u64 *a, u64 *b);

FSLAPI void fsl_buf_sort(fsl_buf *buf);

#endif /* FSL_MEMORY_H */
