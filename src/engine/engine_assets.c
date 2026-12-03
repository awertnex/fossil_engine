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
 *  @file engine_assets.c
 *
 *  @brief loading and unloading engine's default assets.
 */

#include "../common/config.h"
#include "../common/diagnostics.h"
#include "../common/types.h"

#include "../assets/assets.h"
#include "../memory/memory.h"
#include "../shaders/shader_types.h"
#include "../shaders/shaders.h"

#include "engine_assets.h"

#include <stdio.h>

/* ---- section: declarations ----------------------------------------------- */

/**
 *  @brief engine's default assets memory arena.
 *
 *  @internal
 */
static fsl_mem_arena mem_arena_engine_assets_internal = {0};

/**
 *  @brief engine's default textures memory handle.
 *
 *  @internal
 */
static fsl_mem_handle handle_texture_internal = {0};

/**
 *  @brief engine's default shaders memory handle.
 *
 *  @internal
 */
static fsl_mem_handle handle_shader_internal = {0};

/**
 *  @brief engine's default fonts memory handle.
 *
 *  @internal
 */
static fsl_mem_handle handle_font_internal = {0};

/**
 *  @brief engine's default meshes memory handle.
 *
 *  @internal
 */
static fsl_mem_handle handle_mesh_internal = {0};

fsl_texture *fsl_texture_buf = NULL;
fsl_shader_program *fsl_shader_buf = NULL;
fsl_font *fsl_font_buf = NULL;
fsl_mesh *fsl_mesh_buf = NULL;
fsl_mesh fsl_mesh_unit_quad = {0};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @internal
 */
static void engine_assets_mem_arena_callback_remap_func(fsl_mem_arena *x, void *data);

/* ---- section: implementation --------------------------------------------- */

u32 engine_assets_init_internal(void)
{
    if (fsl_mem_arena_init(&mem_arena_engine_assets_internal,
                "engine_assets_init_internal().mem_arena_engine_assets_internal") != FSL_ERR_SUCCESS)
        return fsl_err;

    if (fsl_mem_arena_callback_remap_set(&mem_arena_engine_assets_internal,
                engine_assets_mem_arena_callback_remap_func, NULL,
                "engine_assets_init_internal().mem_arena_engine_assets_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mem_arena_push(&mem_arena_engine_assets_internal, &handle_texture_internal,
                FSL_TEXTURE_INDEX_COUNT * sizeof(fsl_texture),
                "engine_assets_init_internal().handle_texture_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mem_arena_push(&mem_arena_engine_assets_internal, &handle_shader_internal,
                FSL_SHADER_INDEX_COUNT * sizeof(fsl_shader_program),
                "engine_assets_init_internal().handle_shader_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mem_arena_push(&mem_arena_engine_assets_internal, &handle_font_internal,
                FSL_FONT_INDEX_COUNT * sizeof(fsl_font),
                "engine_assets_init_internal().handle_font_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mem_arena_push(&mem_arena_engine_assets_internal, &handle_mesh_internal,
                FSL_MESH_INDEX_COUNT * sizeof(fsl_mesh),
                "engine_assets_init_internal().handle_mesh_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- engine textures ------------------------------------------------- */

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_PANEL_ACTIVE],
                "Panel Active", "panel_active", "panel_active.png", FSL_DIR_NAME_TEXTURES,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_PANEL_INACTIVE],
                "Panel Inactive", "panel_inactive", "panel_inactive.png", FSL_DIR_NAME_TEXTURES,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_PANEL_DEBUG_NINE_SLICE],
                "Panel Debug 9-Slice", "panel_debug_9_slice", "panel_debug_nine_slice.png", FSL_DIR_NAME_TEXTURES,
                GL_RGB, GL_NEAREST, FSL_COLOR_CHANNELS_RGB, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_ACTIVE],
                "Button Active", "button_active", "button_active.png", FSL_DIR_NAME_TEXTURES,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_INACTIVE],
                "Button Inactive", "button_inactive", "button_inactive.png", FSL_DIR_NAME_TEXTURES,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_SELECTED],
                "Button Selected", "button_selected", "button_selected.png", FSL_DIR_NAME_TEXTURES,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_texture_init(&fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_PRESSED],
                "Button Pressed", "button_pressed", "button_pressed.png", FSL_DIR_NAME_TEXTURES,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- engine meshes --------------------------------------------------- */

    fsl_mesh_buf = handle_mesh_internal.p;

    if (fsl_mesh_load(&fsl_mesh_buf[FSL_MESH_INDEX_SKYBOX],
                "Skybox", "skybox", "skybox.obj", FSL_DIR_NAME_MODELS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_asset_metadata_set(&fsl_mesh_unit_quad.asset, FSL_ASSET_MESH,
                "Unit Quad", "unit_quad", NULL, NULL) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- engine shaders -------------------------------------------------- */

    if (fsl_shader_program_init_ex(&fsl_shader_buf[FSL_SHADER_INDEX_UNIT_QUAD],
                "Unit Quad", "unit_quad", "unit_quad.vert", NULL, "unit_quad.frag",
                FSL_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&fsl_shader_buf[FSL_SHADER_INDEX_TEXT],
                "Text", "text", "text.vert", NULL, "text.frag",
                FSL_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&fsl_shader_buf[FSL_SHADER_INDEX_UI],
                "UI", "ui", "ui.vert", NULL, "ui.frag",
                FSL_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&fsl_shader_buf[FSL_SHADER_INDEX_OBJECT],
                "Object", "object", "object.vert", NULL, "object.frag",
                FSL_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- engine fonts ---------------------------------------------------- */

    if (fsl_font_init(&fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS],
                FSL_FONT_RESOLUTION_DEFAULT,
                "DejaVu Sans (Latin-1)",
                "dejavu_sans_latin_1",
                "dejavu-fonts-ttf/dejavu_sans_latin_1.ttf",
                FSL_DIR_NAME_FONTS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_font_init(&fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_BOLD],
                FSL_FONT_RESOLUTION_DEFAULT,
                "DejaVu Sans Bold (Latin-1)",
                "dejavu_sans_bold_latin_1",
                "dejavu-fonts-ttf/dejavu_sans_bold_latin_1.ttf",
                FSL_DIR_NAME_FONTS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_font_init(&fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_MONO],
                FSL_FONT_RESOLUTION_DEFAULT,
                "DejaVu Sans Mono (Latin-1)",
                "dejavu_sans_mono_latin_1",
                "dejavu-fonts-ttf/dejavu_sans_mono_latin_1.ttf",
                FSL_DIR_NAME_FONTS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_font_init(&fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_MONO_BOLD],
                FSL_FONT_RESOLUTION_DEFAULT,
                "DejaVu Sans Mono Bold (Latin-1)",
                "dejavu_sans_mono_bold_latin_1",
                "dejavu-fonts-ttf/dejavu_sans_mono_bold_latin_1.ttf",
                FSL_DIR_NAME_FONTS) != FSL_ERR_SUCCESS)
        goto cleanup;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;

cleanup:

    return fsl_err;
}

void engine_assets_free_internal(void)
{
    i32 i = 0;

    fsl_mesh_free(&fsl_mesh_unit_quad);

    if (handle_texture_internal.p)
    {
        for (i = 0; i < FSL_TEXTURE_INDEX_COUNT; ++i)
            fsl_texture_free(&fsl_texture_buf[i]);
    }

    if (handle_shader_internal.p)
    {
        for (i = 0; i < FSL_SHADER_INDEX_COUNT; ++i)
            fsl_shader_program_free(&fsl_shader_buf[i]);
    }

    if (handle_font_internal.p)
    {
        for (i = 0; i < FSL_FONT_INDEX_COUNT; ++i)
            fsl_font_free(&fsl_font_buf[i]);
    }

    fsl_mem_arena_free(&mem_arena_engine_assets_internal,
            "fsl_engine_close().mem_arena_engine_assets_internal");
}

static void engine_assets_mem_arena_callback_remap_func(fsl_mem_arena *x, void *data)
{
    (void)x;
    (void)data;

    fsl_mem_handle_cache(&handle_texture_internal);
    fsl_mem_handle_cache(&handle_shader_internal);
    fsl_mem_handle_cache(&handle_font_internal);
    fsl_mem_handle_cache(&handle_mesh_internal);
    fsl_texture_buf = handle_texture_internal.p;
    fsl_shader_buf = handle_shader_internal.p;
    fsl_font_buf = handle_font_internal.p;
    fsl_mesh_buf = handle_mesh_internal.p;
}
