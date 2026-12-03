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
 *  @file memory_linux.c
 *
 *  @brief memory management.
 *
 *  @remark code specific to the platform: linux.
 */

#include "../common/diagnostics.h"
#include "../common/limits.h"

#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"

#include "memory.h"

#include <stdlib.h>
#include <sys/mman.h>

u32 fsl_mem_map_func(void **x, u64 size,
        const str *name, const str *file, u64 line)
{
    void *temp = NULL;

    if (!x)
    {
        LOGERROREX(FSL_ERR_POINTER_NULL, 0,
                file, line,
                MSG_MEM_MAP_REASON_FAIL(name, *x, size, "Pointer `NULL`"));
        return fsl_err;
    }
    if (*x)
    {
        LOGERROREX(FSL_ERR_POINTER_NOT_NULL, 0,
                file, line,
                MSG_MEM_MAP_REASON_FAIL(name, *x, size, "Memory Already Mapped"));
        return fsl_err;
    }

    if (size == 0)
    {
        LOGERROREX(FSL_ERR_SIZE_TOO_SMALL, 0,
                file, line,
                MSG_MEM_MAP_REASON_FAIL(name, *x, size, "Size Too Small"));
        return fsl_err;
    }

    temp = mmap(NULL, size,
            PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, 0, 0);
    if (temp == MAP_FAILED)
    {
        LOGERROREX(FSL_ERR_MEM_MAP_FAIL, 0,
                file, line,
                MSG_MEM_MAP_REASON_FAIL(name, *x, size, "`mmap()` Failed"));
        return fsl_err;
    }

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_MAP(name, temp, size));
    *x = temp;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_mem_commit_func(void **x, void *offset, u64 size,
        const str *name, const str *file, u64 line)
{
    if (!x || !*x || !offset)
    {
        LOGERROREX(FSL_ERR_POINTER_NULL, 0,
                file, line,
                MSG_MEM_COMMIT_REASON_FAIL(name, x, offset, size, "Pointer `NULL`"));
        return fsl_err;
    }

    if (mprotect(offset, size, PROT_READ | PROT_WRITE) != 0)
    {
        LOGERROREX(FSL_ERR_MEM_COMMIT_FAIL, 0,
                file, line,
                MSG_MEM_COMMIT_REASON_FAIL(name, *x, offset, size, "`mprotect()` Failed"));
        return fsl_err;
    }

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_COMMIT(name, *x, offset, size));

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_mem_remap_func(void **x, u64 size_old, u64 size_new,
        const str *name, const str *file, u64 line)
{
    void *temp = NULL;

    if (!x || !*x)
    {
        LOGERROREX(FSL_ERR_POINTER_NULL, 0,
                file, line,
                MSG_MEM_REMAP_REASON_FAIL(name, NULL, size_old, "Pointer `NULL`"));
        return fsl_err;
    }

    temp = mremap(*x, size_old, size_new, MREMAP_MAYMOVE);
    if (temp == MAP_FAILED)
    {
        LOGERROREX(FSL_ERR_MEM_REMAP_FAIL, 0,
                file, line,
                MSG_MEM_REMAP_REASON_FAIL(name, *x, size_old, "`mremap()` Failed"));
        return fsl_err;
    }

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_REMAP(name, *x, temp, size_old, size_new));

    *x = temp;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

void fsl_mem_unmap_func(void **x, u64 size,
        const str *name, const str *file, u64 line)
{
    if (!x || !*x) return;

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_UNMAP(name, *x, size));

    munmap(*x, size);
    *x = NULL;
}

void fsl_mem_arena_free_func(fsl_mem_arena *x,
        const str *name, const str *file, u64 line)
{
    fsl_mem_arena nomem_arena = {0};

    if (!x || !x->buf) return;

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_ARENA_FREE(name, x->buf, x->buf_cap, x->entry_count, x->entry_cap));

    munmap(x->buf, x->buf_cap);
    munmap(x->freelist, x->freelist_cap);
    munmap(x->entry, x->entry_cap);
    *x = nomem_arena;
}
