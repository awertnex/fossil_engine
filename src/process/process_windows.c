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
 *  @file process_windows.c
 *
 *  @brief execute commands externally, identify current process, and general
 *  process management.
 *
 *  @remark code specific to the platform: windows.
 */

#include "../common/diagnostics.h"
#include "../common/types.h"

#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"
#include "../memory/memory.h"
#include "../string/string_internal.h"

#include "process.h"

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <direct.h>

u32 path_bin_root_get_internal(str *dst)
{
    /* here, "FSL_PATH_CAP - 2" to leave space for a slash (`/`) and a null (`\0`) terminator */
    if (strlen(_pgmptr) > FSL_PATH_CAP - 2)
    {
        LOGFATAL(FSL_ERR_GET_PATH_BIN_ROOT_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_FATAL("Get Binary Root", "`path_bin_root_get_internal()` Failed"));
        return fsl_err;
    }
    memcpy(dst, _pgmptr, FSL_PATH_CAP - 2);
    fsl_path_retract(dst);
    fsl_slash_posix(dst);

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_exec(fsl_buf *cmd, str *cmd_name)
{
    STARTUPINFOA startup_info = {0};
    PROCESS_INFORMATION process_info = {0};
    DWORD exit_code = 0;
    str *cmd_cat = NULL;
    u32 i = 0;

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);

    if (!cmd->loaded || !cmd->buf)
    {
        LOGERROR(FSL_ERR_BUFFER_EMPTY, 0,
                MSG_ACTION_SUBJECT_REASON_ERROR("Execute CMD", cmd_name, "`cmd` Empty"));
        return fsl_err;
    }

    if (fsl_mem_alloc((void*)&cmd_cat, cmd->size * cmd->memb,
            stringf_internal("exec().%s", cmd_name)) != FSL_ERR_SUCCESS)
        return fsl_err;

    for (i = 0; i < cmd->memb; ++i)
        strncat(cmd_cat, stringf_internal("%s ", cmd->i[i]), cmd->size);

    if(!CreateProcessA(NULL, cmd_cat, NULL, NULL, FALSE, 0, NULL, NULL,
                &startup_info, &process_info))
    {
        LOGFATAL(FSL_ERR_PROCESS_FORK_FAIL, 0,
                MSG_ACTION_SUBJECT_REASON_ERROR("Execute CMD", cmd_name, "`CreateProcessA()` Failed"));
        goto cleanup;
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);
    GetExitCodeProcess(process_info.hProcess, &exit_code);
    CloseHandle(process_info.hProcess);
    CloseHandle(process_info.hThread);

    if (exit_code == 0)
        LOGSUCCESS(FSL_FLAG_LOG_NO_VERBOSE,
                MSG_EXEC(cmd_name, exit_code));
    else
    {
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
                MSG_EXEC(cmd_name, exit_code));
        fsl_err = FSL_ERR_EXEC_PROCESS_NON_ZERO;
        goto cleanup;
    }

    fsl_mem_free((void*)&cmd_cat, cmd->memb * cmd->size, stringf("exec().%s", cmd_name));

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;

cleanup:

    fsl_mem_free((void*)&cmd_cat, cmd->memb * cmd->size, stringf("exec().%s", cmd_name));
    return fsl_err;
}
