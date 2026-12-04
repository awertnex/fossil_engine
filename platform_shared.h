#ifndef BUILDTOOL_PLATFORM_SHARED_H
#define BUILDTOOL_PLATFORM_SHARED_H

/*  MIT License
 *
 *  Copyright (c) 2026 Lily Awertnex
 *
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software and associated documentation files (the "Software"), to deal
 *  in the Software without restriction, including without limitation the rights
 *  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *  copies of the Software, and to permit persons to whom the Software is
 *  furnished to do so, subject to the following conditions:
 *
 *  The above copyright notice and this permission notice shall be included in all
 *  copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 */

#include "common.h"
#include "diagnostics.h"
#include "logger.h"

/**
 *  @brief append @ref SLASH_NATIVE onto `path` if `path` not ending in @ref SLASH_NATIVE, null (`\n`) terminated.
 *
 *  @remark @ref build_err is set accordingly on failure.
 */
extern void check_slash(str *path);

/**
 *  @brief change all backslashes (`\`) to slashes ('\').
 *
 *  @remark @ref build_err is set accordingly on failure.
 */
extern void posix_slash(str *path);

/**
 *  @brief get `path` retracted to its parent directory.
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 retract_path(str *path);

/**
 *  @brief get base name of `path`.
 *
 *  @param size max size of `dst` to use.
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 get_base_name(const str *path, str *dst, u64 size);

void check_slash(str *path)
{
    u64 len = 0;

    if (!path)
    {
        build_err = ERR_POINTER_NULL;
        return;
    }

    len = strlen(path);
    if (len >= PATH_CAP - 1)
    {
        build_err = ERR_PATH_TOO_LONG;
        return;
    }

    if (path[len - 1] == '/' || path[len - 1] == '\\')
    {
        build_err = ERR_SUCCESS;
        return;
    }

    path[len] = SLASH_NATIVE;
    path[len + 1] = 0;
    build_err = ERR_SUCCESS;
}

void posix_slash(str *path)
{
    u64 len = 0, i = 0;

    if (!path)
    {
        build_err = ERR_POINTER_NULL;
        return;
    }

    len = strlen(path);

    for (i = 0; i < len; ++i)
    {
        if (path[i] == '\\')
            path[i] = '/';
    }

    build_err = ERR_SUCCESS;
}

u32 retract_path(str *path)
{
    u64 len = 0, i = 0, stage = 0;

    if (!path)
    {
        build_err = ERR_POINTER_NULL;
        return build_err;
    }

    len = strlen(path);
    if (len <= 1)
    {
        LOGERROR(ERR_SIZE_TOO_SMALL, TRUE,
                "Failed to Retract Path, Size Too Small\n");
        return build_err;
    }

    for (i = 0; i < len; ++i)
    {
        if (stage == 1 &&
                (path[len - i - 1] == SLASH_NATIVE ||
                 path[len - i - 1] == SLASH_NON_NATIVE))
            break;
        if (path[len - i - 1])
        {
            path[len - i - 1] = 0;
            stage = 1;
        }
    }

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 get_base_name(const str *path, str *dst, u64 size)
{
    i64 i = 0;
    u64 len = 0;
    str path_resolved[PATH_CAP] = {0};

    if (size == 0)
    {
        LOGERROR(ERR_SIZE_TOO_SMALL, TRUE,
                logger_stringf("Failed to Get Base Name of '%s', 'size' Too Small\n", path));
        return build_err;
    }

    if (!path || !path[0] || !dst)
    {
        LOGERROR(ERR_POINTER_NULL, TRUE,
                "Failed to Get Base Name, Pointer NULL\n");
        return build_err;
    }

    len = strlen(path);
    if (len >= PATH_CAP - 1)
    {
        LOGERROR(ERR_PATH_TOO_LONG, TRUE,
                logger_stringf("Failed to Get Base Name of '%s', Path Too Long\n", path));
        return build_err;
    }

    snprintf(path_resolved, PATH_CAP, "%s", path);
    posix_slash(path_resolved);

    i = (i64)len - 1;
    if (path_resolved[i] == '/')
    {
        if (i == 0)
        {
            dst[0] = '/';
            build_err = ERR_SUCCESS;
            return build_err;
        }
        else --i;
    }

    while (i > 0 && path_resolved[i - 1] != '/')
        --i;

    snprintf(dst, size, "%s", path_resolved + i);

    build_err = ERR_SUCCESS;
    return build_err;
}

#endif /* BUILDTOOL_PLATFORM_SHARED_H */
