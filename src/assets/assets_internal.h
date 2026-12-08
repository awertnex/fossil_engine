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
 *  @file assets_internal.h
 *
 *  @brief asset parsing, loading and unloading.
 *
 *  @internal
 */

#ifndef FSL_ASSETS_INTERNAL_H
#define FSL_ASSETS_INTERNAL_H

#include "../memory/memory_types.h"

#include "asset_types.h"

/**
 *  @brief assets memory arena.
 *
 *  @internal
 *
 *  initialized in @ref fsl_engine_init().
 */
extern fsl_mem_arena mem_arena_assets_internal;

/**
 *  @brief load image data from a raw buffer into a texture and set texture info.
 *
 *  @internal
 *
 *  @param name asset display name (optional) (@ref fsl_asset_metadata_set() parameter).
 *
 *  @param name_id asset stable, unique name for asset-search, and logging (optional) (@ref fsl_asset_metadata_set() parameter).
 *  naming convention: "[a-z_][a-z0-9_]*", or:
 *      - no leading digits.
 *      - only lowercase characters, digits 0 -> 9 and underscores.
 *
 *  @param file base file name (optional) (@ref fsl_asset_metadata_set() parameter).
 *  @param path path to asset file without file name (optional) (@ref fsl_asset_metadata_set() parameter).
 *
 *  @param bindless use 'OpenGL' extension 'GL_ARB_bindless_texture'
 *  (handle is in @ref texture->handle).
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
u32 texture_init_internal(fsl_texture *texture, u8 *buf, i32 size_x, i32 size_y,
        const fsl_name *name, const fsl_name_id *name_id, const fsl_file *file, const fsl_path *path,
        const GLint format, GLint filter, b8 grayscale, b8 bindless);

#endif /* FSL_ASSETS_INTERNAL_H */
