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
 *  @file memory_windows.c
 *
 *  @brief memory management.
 *
 *  @remark code specific to the platform: windows.
 */

#include "../common/diagnostics.h"
#include "../common/limits.h"

#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"

#include "memory.h"

#include <stdlib.h>
#include <windows.h>
#include <direct.h>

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

    temp = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!temp)
    {
        LOGERROREX(FSL_ERR_MEM_MAP_FAIL, 0,
                file, line,
                MSG_MEM_MAP_REASON_FAIL(name, *x, size, "`VirtualAlloc()` Failed"));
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
    if (!x || !*X || !offset)
    {
        LOGERROREX(FSL_ERR_POINTER_NULL, 0,
                file, line,
                MSG_MEM_COMMIT_REASON_FAIL(name, x, offset, size, "Pointer `NULL`"));
        return fsl_err;
    }

    if (!VirtualAlloc((*(u8*)x + (u8*)offset), size, MEM_COMMIT, PAGE_READWRITE))
    {
        LOGERROREX(FSL_ERR_MEM_COMMIT_FAIL, 0,
                file, line,
                MSG_MEM_COMMIT_REASON_FAIL(name, *x, offset, size, "`VirtualAlloc()` Failed"));
        return fsl_err;
    }

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_COMMIT(name, *x, offset, size));

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

/* TODO: make 'fsl_mem_remap_func()' for windows */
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

    VirtualFree(x, 0, MEM_RELEASE);
    *x = NULL;
}

void fsl_mem_arena_free_func(fsl_mem_arena *x,
        const str *name, const str *file, u64 line)
{
    fsl_mem_arena nomem_arena = {0};

    if (!x || !x->buf) return;

    LOGTRACEEX(0,
            file, line,
            MSG_MEM_ARENA_FREE(name, x->buf, x->size_buf, x->entry_count, x->entry_cap));

    VirtualFree(x->buf, 0, MEM_RELEASE);
    VirtualFree(x->freelist, 0, MEM_RELEASE);
    VirtualFree(x->entry, 0, MEM_RELEASE);
    *x = nomem_arena;
}
