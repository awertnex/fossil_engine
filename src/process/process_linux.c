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
 *  @file process_linux.c
 *
 *  @brief execute commands externally, identify current process, and general
 *  process management.
 *
 *  @remark code specific to the platform: linux.
 */

#include "../common/diagnostics.h"
#include "../common/types.h"

#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"

#include "process.h"

#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

u32 path_bin_root_get_internal(str *dst)
{
    /* here, "FSL_PATH_CAP - 2" to leave space for a slash (`/`) and a null (`\0`) terminator */
    if (readlink("/proc/self/exe", dst, FSL_PATH_CAP - 2) < 1)
    {
        LOGFATAL(FSL_ERR_GET_PATH_BIN_ROOT_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_FATAL("Get Binary Root", "`path_bin_root_get_internal()` Failed"));
        return fsl_err;
    }

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_exec(fsl_buf *cmd, str *cmd_name)
{
    pid_t pid = fork();
    int status = 0;
    int exit_code = 0;
    int sig = 0;

    if (!cmd->loaded || !cmd->buf)
    {
        LOGERROR(FSL_ERR_BUFFER_EMPTY, 0,
                MSG_ACTION_SUBJECT_REASON_ERROR("Execute CMD", cmd_name, "`cmd` Empty"));
        return fsl_err;
    }

    if (pid < 0)
    {
        LOGERROR(FSL_ERR_PROCESS_FORK_FAIL, 0,
                MSG_ACTION_SUBJECT_REASON_ERROR("Execute CMD", cmd_name, "`fork()` Failed"));
        return fsl_err;
    }
    else if (pid == 0)
    {
        execvp((const str*)cmd->i[0], (str *const *)cmd->i);
        LOGERROR(FSL_ERR_EXEC_FAIL, 0,
                MSG_ACTION_SUBJECT_REASON_ERROR("Execute CMD", cmd_name, "`execvp()` Failed"));
        return fsl_err;
    }

    if (waitpid(pid, &status, 0) == -1)
    {
        LOGERROR(FSL_ERR_WAITPID_FAIL, 0,
                MSG_ACTION_SUBJECT_REASON_ERROR("Execute CMD", cmd_name, "`waitpid()` Failed"));
        return fsl_err;
    }

    if (WIFEXITED(status))
    {
        exit_code = WEXITSTATUS(status);
        if (exit_code == 0)
            LOGSUCCESS(FSL_FLAG_LOG_NO_VERBOSE,
                    MSG_EXEC(cmd_name, exit_code));
        else
        {
            LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
                    MSG_EXEC(cmd_name, exit_code));
            fsl_err = FSL_ERR_EXEC_PROCESS_NON_ZERO;
            return fsl_err;
        }
    }
    else if (WIFSIGNALED(status))
    {
        sig = WTERMSIG(status);
        LOGERROR(FSL_ERR_EXEC_SIGTERM, 0,
                MSG_EXEC_SIGTERM(cmd_name, sig));
        return fsl_err;
    }
    else
    {
        LOGERROR(FSL_ERR_EXEC_ABNORMAL_EXIT, 0,
                MSG_EXEC_ABNORMAL_EXIT(cmd_name));
        return fsl_err;
    }

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}
