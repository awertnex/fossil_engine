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
 *  @file memory_types.h
 *
 *  @brief memory definitions and data structures.
 */

#ifndef FSL_MEMORY_TYPES_H
#define FSL_MEMORY_TYPES_H

#include "../common/types.h"

/**
 *  @brief offset specific to memory arena pushes, it is a memory offset from
 *  an arena's base pointer.
 */
typedef u64 fsl_off;

typedef struct fsl_mem_handle           fsl_mem_handle;
typedef struct fsl_mem_arena_remap_callback fsl_mem_arena_remap_callback;
typedef struct fsl_mem_arena_handle     fsl_mem_arena_handle;
typedef struct fsl_mem_arena            fsl_mem_arena;

/**
 *  @brief callback invoked when a memory arena's buffer remaps.
 */
typedef void (*fsl_mem_arena_remap_func)(fsl_mem_arena *x, void *data);

/**
 *  @remark retrieve allocation address using @ref fsl_mem_handle_get().
 */
struct fsl_mem_handle
{
    fsl_mem_arena *arena;   /* address of arena the handle was allocated on */
    fsl_off offset;         /* handle's data offset into arena, in bytes */
    u64 size;               /* handle's allocated size, in bytes */

    /**
     *  @brief cached pointer from `arena->buf`. (optional.)
     *
     *  @remark cached when a handle is pushed onto a memory arena.
     */
    void *p;

}; /* fsl_mem_handle */

struct fsl_mem_arena_remap_callback
{
    fsl_mem_arena_remap_func func;
    void *data;
}; /* fsl_mem_arena_remap_callback */

struct fsl_mem_arena
{
    fsl_mem_arena_handle *entry; /* allocated zones in `buf` */
    u64 entry_cap;      /* current capacity of `entry`, in bytes */
    u64 entry_count;    /* entry count */

    fsl_mem_arena_handle *freelist; /* unallocated zones in `buf` */
    u64 freelist_cap;   /* current capacity of `freelist`, in bytes */

    void *buf;          /* raw data */
    u64 buf_cap;        /* current capacity of `buf`, in bytes */
    fsl_off buf_cursor; /* -- DEPRECATED IN v0.8.0-beta --; current usage */

    fsl_mem_arena_remap_callback remap_func;
}; /* fsl_mem_arena */

#endif /* FSL_MEMORY_TYPES_H */
