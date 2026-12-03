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
 *  @file file_io_windows.c
 *
 *  @brief directory and file parsing, writing, copying and path resolution.
 *
 *  @remark code specific to the platform: windows.
 */

#include "../common/diagnostics.h"
#include "../common/limits.h"

#include "file_io_internal.h"

#include <stdlib.h>
#include <windows.h>
#include <direct.h>

u32 path_absolute_get_internal(const fsl_fs_path *fs_path, str *dst)
{
    if (!GetFullPathNameA(fs_path, FSL_PATH_CAP, dst, NULL))
    {
        fsl_err = FSL_ERR_GET_PATH_ABSOLUTE_FAIL;
        return fsl_err;
    }

    fsl_slash_posix(dst);

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}
