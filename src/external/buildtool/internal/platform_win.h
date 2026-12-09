#ifndef BUILDTOOL_PLATFORM_WIN_H
#define BUILDTOOL_PLATFORM_WIN_H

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
#include "logger.h"
#include "memory.h"
#include "platform_shared.h"

#include <minwindef.h>
#include <wtypes.h>

#include <fileapi.h>
#include <handleapi.h>
#include <io.h>
#include <processthreadsapi.h>
#include <synchapi.h>
#include <winbase.h>
#include <winnt.h>

/* ---- section: implementation --------------------------------------------- */

void apply_file_stats_internal(const str *path, struct stat *stats)
{
    struct timespec ts[2] = {0};

    if (stats->st_atime == 0)
        stats->st_atime = 1;
    else if (stats->st_atime >= 1000000000L)
        stats->st_atime = 1000000000L - 1;

    if (stats->st_mtime == 0)
        stats->st_mtime = 1;
    else if (stats->st_mtime >= 1000000000L)
        stats->st_mtime = 1000000000L - 1;

    ts[0] = stats->st_atime;
    ts[1] = stats->st_mtime;
    utimensat(AT_FDCWD, path, ts, AT_SYMLINK_NOFOLLOW);
}

u32 get_path_absolute_internal(const str *path, str *path_real)
{
    if (!GetFullPathNameA(path, PATH_CAP, path_real, NULL))
    {
        build_err = ERR_GET_PATH_ABSOLUTE_FAIL;
        return build_err;
    }

    posix_slash(path_real);
    build_err = ERR_SUCCESS;
    return build_err;
}

u32 get_path_bin_root_internal(str *path)
{
    if (strlen(_pgmptr) + 1 >= PATH_CAP)
    {
        LOGFATAL(ERR_GET_PATH_BIN_ROOT_FAIL, FALSE,
                "Failed 'get_path_bin_root()', Process Aborted\n");
        return build_err;
    }

    strncpy(path, _pgmptr, PATH_CAP);
    retract_path(path);
    posix_slash(path);

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 exec(bt_buf *cmd, str *cmd_name)
{
    STARTUPINFOA        startup_info = {0};
    PROCESS_INFORMATION process_info = {0};
    DWORD exit_code = 0;
    str *cmd_cat = NULL;
    u32 i;

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);

    if (!cmd->loaded || !cmd->buf)
    {
        LOGERROR(ERR_PROCESS_FORK_FAIL, TRUE,
                logger_stringf("Failed to Fork '%s'\n", cmd_name));
        return build_err;
    }

    if (mem_alloc((void*)&cmd_cat, cmd->size * cmd->memb,
            stringf("exec().%s", cmd_name)) != ERR_SUCCESS)
        return build_err;

    for (i = 0; i < cmd->memb; ++i)
        strncat(cmd_cat, stringf("%s ", cmd->i[i]), cmd->size);

    if(!CreateProcessA(NULL, cmd_cat, NULL, NULL, FALSE, 0, NULL, NULL,
                &startup_info, &process_info))
    {
        LOGFATAL(ERR_EXEC_FAIL, TRUE,
                logger_stringf("Failed to Fork '%s', Process Aborted\n", cmd_name));
        goto cleanup;
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);

    GetExitCodeProcess(process_info.hProcess, &exit_code);

    CloseHandle(process_info.hProcess);
    CloseHandle(process_info.hThread);

    if (exit_code == 0)
        LOGSUCCESS(FALSE,
                logger_stringf("'%s' Exit Code: %d\n", cmd_name, exit_code));
    else
    {
        LOGINFO(TRUE,
                logger_stringf("'%s' Exit Code: %d\n", cmd_name, exit_code));
        build_err = ERR_EXEC_PROCESS_NON_ZERO;
        goto cleanup;
    }

    mem_free((void*)&cmd_cat, cmd->memb * cmd->size, stringf("exec().%s", cmd_name));

    build_err = ERR_SUCCESS;
    return build_err;

cleanup:

    mem_free((void*)&cmd_cat, cmd->memb * cmd->size, stringf("exec().%s", cmd_name));
    return build_err;
}

#endif /* BUILDTOOL_PLATFORM_WIN_H */
