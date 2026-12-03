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
 *  @file file_io_internal.h
 *
 *  @brief directory and file parsing, writing, copying and path resolution.
 *
 *  @internal
 */

#ifndef FSL_FILE_IO_INTERNAL_H
#define FSL_FILE_IO_INTERNAL_H

#include "../common/types.h"
/**
 *  @brief get real path from relative path at `path`.
 *
 *  @internal
 *
 *  implemented in `file_io_<PLATFORM>.c`.
 *
 *  @param path relative path.
 *  @param dst result/canonical `path`, slash (`/`) teminated.
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
u32 path_absolute_get_internal(const fsl_fs_path *path, str *dst);

#endif /* FSL_FILE_IO_INTERNAL_H */
