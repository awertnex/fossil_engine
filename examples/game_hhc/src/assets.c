#include "deps/fossil/common/config.h"
#include "deps/fossil/common/types.h"
#include "deps/fossil/assets/assets.h"
#include "deps/fossil/engine/engine_assets.h"
#include "deps/fossil/logger/logger.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/math/vector.h"
#include "deps/fossil/memory/memory.h"
#include "deps/fossil/physics/transform.h"
#include "deps/fossil/shaders/shaders.h"

#include "h/assets.h"
#include "h/diagnostics.h"
#include "h/main.h"

#include <stdio.h>

fsl_mem_arena memory_arena_assets_internal = {0};
static fsl_mem_handle handle_fbo_internal = {0};
static fsl_mem_handle handle_texture_internal = {0};
static fsl_mem_handle handle_mesh_internal = {0};
static fsl_mem_handle handle_shader_internal = {0};
static fsl_mem_handle handle_block_internal = {0};
static fsl_mem_handle handle_block_textures_internal = {0};

fsl_fbo *hhc_fbo_buf = NULL;
fsl_texture *hhc_texture_buf = NULL;
fsl_mesh *hhc_mesh_buf = NULL;
fsl_shader_program *hhc_shader_buf = NULL;
fsl_font *hhc_font_buf[FONT_COUNT] = {0};
hhc_block *hhc_block_buf = NULL;
static fsl_texture *block_textures_internal = NULL;
hhc_g_buffer g_buf = {0};

static GLuint ssbo_texture_indices_id = 0;
static u32 ssbo_texture_indices[BLOCK_COUNT * 6] = {0};
static GLuint ssbo_texture_handles_id = 0;
static u64 ssbo_texture_handles[TEXTURE_BLOCK_COUNT] = {0};

/**
 *  @internal
 */
void assets_mem_arena_callback_remap_func(fsl_mem_arena *x, void *data);

/* ---- section: implementation --------------------------------------------- */

u32 assets_init(void)
{
    u32 i = 0;
    u32 j = 0;

    const u32 VBO_LEN_COH = 24;
    const u32 EBO_LEN_COH = 36;

    GLfloat vbo_data_coh[] =
    {
        0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f,
        0.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f
    };

    GLuint ebo_data_coh[] =
    {
        0, 4, 5, 5, 1, 0,
        1, 5, 7, 7, 3, 1,
        3, 7, 6, 6, 2, 3,
        2, 6, 4, 4, 0, 2,
        4, 6, 7, 7, 5, 4,
        0, 1, 3, 3, 2, 0
    };

    hhc_font_buf[FONT_REG] =        &fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS];
    hhc_font_buf[FONT_REG_BOLD] =   &fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_BOLD];
    hhc_font_buf[FONT_MONO] =       &fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_MONO];
    hhc_font_buf[FONT_MONO_BOLD] =  &fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_MONO_BOLD];

    if (fsl_mem_arena_init(&memory_arena_assets_internal,
                "assets_init().memory_arena_assets_internal") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_callback_remap_set(&memory_arena_assets_internal,
                assets_mem_arena_callback_remap_func, NULL,
                "assets_init().memory_arena_assets_internal") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_push(&memory_arena_assets_internal, &handle_fbo_internal,
                FBO_COUNT * sizeof(fsl_fbo),
                "assets_init().fbo") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_push(&memory_arena_assets_internal, &handle_texture_internal,
                TEXTURE_COUNT * sizeof(fsl_texture),
                "assets_init().texture") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_push(&memory_arena_assets_internal, &handle_mesh_internal,
                MESH_COUNT * sizeof(fsl_mesh),
                "assets_init().hhc_mesh_buf") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_push(&memory_arena_assets_internal, &handle_shader_internal,
                SHADER_COUNT * sizeof(fsl_shader_program),
                "assets_init().shader") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_push(&memory_arena_assets_internal, &handle_block_internal,
                BLOCK_COUNT * sizeof(hhc_block),
                "assets_init().blocks") != FSL_ERR_SUCCESS ||

            fsl_mem_arena_push(&memory_arena_assets_internal, &handle_block_textures_internal,
                TEXTURE_BLOCK_COUNT * sizeof(fsl_texture),
                "assets_init().block_textures") != FSL_ERR_SUCCESS)
        goto cleanup;

    assets_mem_arena_callback_remap_func(&memory_arena_assets_internal, NULL);

    /* ---- framebuffers ---------------------------------------------------- */

    if (
            fsl_fbo_init(&hhc_fbo_buf[FBO_WORLD],
                render->size.x, render->size.y, NULL, FALSE, 0) != FSL_ERR_SUCCESS ||

            fsl_fbo_init(&hhc_fbo_buf[FBO_WORLD_MSAA],
                render->size.x, render->size.y, NULL, TRUE, 4) != FSL_ERR_SUCCESS ||

            fsl_fbo_init(&hhc_fbo_buf[FBO_HUD],
                render->size.x, render->size.y, NULL, FALSE, 0) != FSL_ERR_SUCCESS ||

            fsl_fbo_init(&hhc_fbo_buf[FBO_HUD_MSAA],
                render->size.x, render->size.y, NULL, TRUE, 4) != FSL_ERR_SUCCESS ||

            fsl_fbo_init(&hhc_fbo_buf[FBO_POST_PROCESSING],
                render->size.x, render->size.y, NULL, FALSE, 0) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (g_buffer_init(&g_buf, render->size.x, render->size.y) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- shaders --------------------------------------------------------- */

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_SKYBOX],
                "Skybox", "skybox",
                "skybox.vert", NULL, "skybox.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_GIZMO_AXIS],
                "Gizmo Axis", "gizmo_axis",
                "gizmo_axis.vert", NULL, "gizmo_axis.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_GIZMO_CHUNK],
                "Gizmo Chunk", "gizmo_chunk",
                "gizmo_chunk.vert", NULL, "gizmo_chunk.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_POST_PROCESSING],
                "Post-Processing", "post_processing",
                "post_processing.vert", NULL, "post_processing.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_VOXEL],
                "Voxel", "voxel",
                "voxel.vert", NULL, "voxel.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_SCREEN_SPACE_AMBIENT_OCCLUSION],
                "Screen-Space Ambient Occlusion",
                "screen_space_ambient_occlusion",
                "screen_space_ambient_occlusion.vert", NULL,
                "screen_space_ambient_occlusion.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_shader_program_init_ex(&hhc_shader_buf[SHADER_BOUNDING_BOX],
                "Bounding Box", "bounding_box",
                "bounding_box.vert", NULL, "bounding_box.frag",
                GAME_DIR_NAME_SHADERS) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- meshes ---------------------------------------------------------- */

    if (fsl_mesh_generate(&hhc_mesh_buf[MESH_CUBE_OF_HAPPINESS],
                "Cube of Happiness", "cube_of_happiness", NULL, NULL,
                &fsl_attrib_vec3, GL_STATIC_DRAW,
                VBO_LEN_COH, EBO_LEN_COH, vbo_data_coh, ebo_data_coh) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mesh_load(&hhc_mesh_buf[MESH_GIZMO_AXIS],
                "Gizmo Axis", "gizmo_axis", "gizmo_axis.obj",
                GAME_DIR_NAME_MODELS) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- textures -------------------------------------------------------- */

    if (
            fsl_texture_init(&hhc_texture_buf[TEXTURE_SKYBOX_VAL],
                "Skybox Val", "skybox_val", "skybox_val.png", GAME_DIR_NAME_ENV,
                GL_RED, GL_NEAREST, FSL_COLOR_CHANNELS_GRAY, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_SKYBOX_HORIZON],
                "Skybox Horizon", "skybox_horizon",
                "skybox_horizon.png", GAME_DIR_NAME_ENV,
                GL_RED, GL_NEAREST, FSL_COLOR_CHANNELS_GRAY, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_SKYBOX_STARS],
                "Skybox Stars", "skybox_stars",
                "skybox_stars.png", GAME_DIR_NAME_ENV,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_SUN],
                "Sun", "sun", "sun.png", GAME_DIR_NAME_ENV,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_MOON],
                "Moon", "moon", "moon.png", GAME_DIR_NAME_ENV,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_BUTTON],
                "Button", "button", "button.png", GAME_DIR_NAME_GUI,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_CROSSHAIR],
                "Crosshair", "crosshair", "crosshair.png", GAME_DIR_NAME_GUI,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_HOTBAR],
                "Hotbar", "hotbar", "hotbar.png", GAME_DIR_NAME_GUI,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS ||

            fsl_texture_init(&hhc_texture_buf[TEXTURE_CONTAINER_INVENTORY_SURVIVAL],
                "Container Inventory Survival",
                "container_inventory_survival",
                "container_inventory_survival.png", GAME_DIR_NAME_GUI,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, FALSE) != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- block textures -------------------------------------------------- */

    if (
            block_texture_init(TEXTURE_BLOCK_GRASS_SIDE, "Grass Side", "grass_side", "grass_side.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_GRASS_TOP, "Grass Top", "grass_top", "grass_top.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_DIRT, "Dirt", "dirt", "dirt.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_DIRTUP, "Dirtup", "dirtup", "dirtup.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_STONE, "Stone", "stone", "stone.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_SAND, "Sand", "sand", "sand.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_GLASS, "Glass", "glass", "glass.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_BIRCH_LOG_SIDE, "Birch Wood Log Side", "wood_birch_log_side", "wood_birch_log_side.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_BIRCH_LOG_TOP, "Birch Wood Log Top", "wood_birch_log_top", "wood_birch_log_top.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_BIRCH_PLANKS, "Birch Wood Planks", "wood_birch_planks", "wood_birch_planks.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_CHERRY_LOG_SIDE, "Cherry Wood Log Side", "wood_cherry_log_side", "wood_cherry_log_side.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_CHERRY_LOG_TOP, "Cherry Wood Log Top", "wood_cherry_log_top", "wood_cherry_log_top.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_CHERRY_PLANKS, "Cherry Wood Planks", "wood_cherry_planks", "wood_cherry_planks.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_OAK_LOG_SIDE, "Oak Wood Log Side", "wood_oak_log_side", "wood_oak_log_side.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_OAK_LOG_TOP, "Oak Wood Log Top", "wood_oak_log_top", "wood_oak_log_top.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_WOOD_OAK_PLANKS, "Oak Wood Planks", "wood_oak_planks", "wood_oak_planks.png") != FSL_ERR_SUCCESS ||
            block_texture_init(TEXTURE_BLOCK_BLOOD, "Blood Block", "block_blood", "block_blood.png") != FSL_ERR_SUCCESS)
        goto cleanup;

    for (i = 0; i < TEXTURE_BLOCK_COUNT; ++i)
        ssbo_texture_handles[i] = block_textures_internal[i].bindless_handle;

    blocks_init();

    for (i = 0, j = 0; i < BLOCK_COUNT; ++i)
    {
        ssbo_texture_indices[j++] = hhc_block_buf[i].texture_index[0];
        ssbo_texture_indices[j++] = hhc_block_buf[i].texture_index[1];
        ssbo_texture_indices[j++] = hhc_block_buf[i].texture_index[2];
        ssbo_texture_indices[j++] = hhc_block_buf[i].texture_index[3];
        ssbo_texture_indices[j++] = hhc_block_buf[i].texture_index[4];
        ssbo_texture_indices[j++] = hhc_block_buf[i].texture_index[5];
    }

    glGenBuffers(1, &ssbo_texture_indices_id);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo_texture_indices_id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, BLOCK_COUNT * sizeof(u32) * 6,
                &ssbo_texture_indices, GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SHADER_BUFFER_BINDING_SSBO_TEXTURE_INDICES,
            ssbo_texture_indices_id);

    glGenBuffers(1, &ssbo_texture_handles_id);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo_texture_handles_id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, TEXTURE_BLOCK_COUNT * sizeof(u64),
                &ssbo_texture_handles, GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SHADER_BUFFER_BINDING_SSBO_TEXTURE_HANDLES,
            ssbo_texture_handles_id);

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    assets_free();
    return *GAME_ERR;
}

void assets_free(void)
{
    u32 i = 0;

    if (block_textures_internal)
    {
        for (i = 0; i < TEXTURE_BLOCK_COUNT; ++i)
            fsl_texture_free(&block_textures_internal[i]);
    }

    if (hhc_shader_buf)
    {
        for (i = 0; i < SHADER_COUNT; ++i)
            fsl_shader_program_free(&hhc_shader_buf[i]);
    }

    if (hhc_mesh_buf)
    {
        for (i = 0; i < MESH_COUNT; ++i)
            fsl_mesh_free(&hhc_mesh_buf[i]);
    }

    if (hhc_texture_buf)
    {
        for (i = 0; i < TEXTURE_COUNT; ++i)
            fsl_texture_free(&hhc_texture_buf[i]);
    }

    if (hhc_fbo_buf)
    {
        for (i = 0; i < FBO_COUNT; ++i)
            fsl_fbo_free(&hhc_fbo_buf[i]);
    }

    g_buffer_free(&g_buf);

    if (ssbo_texture_indices_id)
        glDeleteBuffers(1, &ssbo_texture_indices_id);

    if (ssbo_texture_handles_id)
        glDeleteBuffers(1, &ssbo_texture_handles_id);

    fsl_mem_arena_free(&memory_arena_assets_internal, "assets_free().memory_arena_assets_internal");
}

u32 g_buffer_init(hhc_g_buffer *buf, i32 size_x, i32 size_y)
{
    GLuint status = 0;
    GLuint attachments[3] =
    {
        GL_COLOR_ATTACHMENT0,
        GL_COLOR_ATTACHMENT1,
        GL_COLOR_ATTACHMENT2
    };

    if (!buf->asset.initialized)
    {
        buf->asset.type = FSL_ASSET_FBO;

        glGenFramebuffers(1, &buf->fbo);
        glGenTextures(1, &buf->color_buf_pos);
        glGenTextures(1, &buf->color_buf_normal);
        glGenTextures(1, &buf->color_buf_albedo_specular);
        glGenRenderbuffers(1, &buf->rbo);
        buf->asset.initialized = TRUE;

        glBindFramebuffer(GL_FRAMEBUFFER, buf->fbo);

        /* ---- color buffers ----------------------------------------------- */

        glBindTexture(GL_TEXTURE_2D, buf->color_buf_pos);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                buf->color_buf_pos, 0);

        glBindTexture(GL_TEXTURE_2D, buf->color_buf_normal);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
                buf->color_buf_normal, 0);

        glBindTexture(GL_TEXTURE_2D, buf->color_buf_albedo_specular);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D,
                buf->color_buf_albedo_specular, 0);

        glDrawBuffers(3, attachments);

        /* ---- render buffer ----------------------------------------------- */

        glBindRenderbuffer(GL_RENDERBUFFER, buf->rbo);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, buf->rbo);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, buf->fbo);

    /* ---- color buffers --------------------------------------------------- */

    glBindTexture(GL_TEXTURE_2D, buf->color_buf_pos);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, size_x, size_y, 0, GL_RGBA, GL_FLOAT, NULL);

    glBindTexture(GL_TEXTURE_2D, buf->color_buf_normal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB32F, size_x, size_y, 0, GL_RGB, GL_FLOAT, NULL);

    glBindTexture(GL_TEXTURE_2D, buf->color_buf_albedo_specular);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size_x, size_y, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    /* ---- render buffer --------------------------------------------------- */

    glBindRenderbuffer(GL_RENDERBUFFER, buf->rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size_x, size_y);

    status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        LOGFATAL(FSL_ERR_FBO_REALLOC_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Failed to Initialize G-Buffer[%u], Status[%u]\n", buf->fbo, status));
        goto cleanup;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    g_buffer_free(buf);
    return *GAME_ERR;
}

void g_buffer_free(hhc_g_buffer *buf)
{
    hhc_g_buffer nog_buf = {0};

    if (!buf)
        return;

    if (buf->asset.initialized)
    {
        buf->asset.initialized = FALSE;
        glDeleteTextures(1, &buf->color_buf_pos);
        glDeleteTextures(1, &buf->color_buf_normal);
        glDeleteTextures(1, &buf->color_buf_albedo_specular);
    }

    *buf = nog_buf;
}

void ssao_kernel_samples_generate(u32 count)
{
    v3f32 sample = {0};
    u32 kernel_size = 0;
    f32 scale = 0.0f;
    f32 rand_scale = 1.0f / FSL_U32_MAX;
    static u32 seed = 0;
    u32 i = 0;

    if (count == 0)
        count = 64;

    kernel_size = count;

    printf("const vec3 noise_vec[%u] = vec3[%u](\n", count, count);

    for (; i < kernel_size; ++i)
    {
        scale = (f32)i / kernel_size;
        scale = fsl_lerp_f32(0.1f, 1.0f, scale * scale);

        sample.x = (f32)fsl_rand_u32((u32)render->time + seed++) * rand_scale * 2.0f - 1.0f;
        sample.y = (f32)fsl_rand_u32((u32)render->time + seed++) * rand_scale * 2.0f - 1.0f;
        sample.z = (f32)fsl_rand_u32((u32)render->time + seed++) * rand_scale;
        sample = fsl_normalize_v3f32(sample);

        sample.x *= (f32)fsl_rand_u32((u32)render->time + seed++) * rand_scale;
        sample.y *= (f32)fsl_rand_u32((u32)render->time + seed++) * rand_scale;
        sample.z *= (f32)fsl_rand_u32((u32)render->time + seed++) * rand_scale;
        sample.x *= scale;
        sample.y *= scale;
        sample.z *= scale;

        printf("    vec3(%.3f, %.3f, %.3f),\n",
                sample.x,
                sample.y,
                sample.z);
    }

    printf("%s\n\n", ");");

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE, "SSAO Kernel Samples Generated, Copy and Paste Code to SSAO Fragment Shader!\n");
}

u32 block_texture_init(u32 index, const fsl_name *name, const fsl_name_id *name_id, const fsl_file *file)
{
    if (!name_id)
    {
        LOGERROR(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Failed to Initialize Texture [%u], `name_id` `NULL`\n", index));
        goto cleanup;
    }

    if (fsl_texture_init(&block_textures_internal[index], name, name_id, file, GAME_DIR_NAME_BLOCKS,
                GL_RGBA, GL_NEAREST, FSL_COLOR_CHANNELS_RGBA, FALSE, TRUE) != FSL_ERR_SUCCESS)
        goto cleanup;

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    fsl_texture_free(&block_textures_internal[index]);
    return *GAME_ERR;
}

void blocks_init(void)
{
    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_NONE].asset, FSL_ASSET_CUSTOM,
            "None", "none", NULL, NULL);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_GRASS].asset, FSL_ASSET_CUSTOM,
            "Grass Block", "block_grass", "block_grass", NULL);
    hhc_block_buf[BLOCK_GRASS].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_GRASS].texture_index[0] = TEXTURE_BLOCK_GRASS_SIDE;
    hhc_block_buf[BLOCK_GRASS].texture_index[1] = TEXTURE_BLOCK_GRASS_SIDE;
    hhc_block_buf[BLOCK_GRASS].texture_index[2] = TEXTURE_BLOCK_GRASS_SIDE;
    hhc_block_buf[BLOCK_GRASS].texture_index[3] = TEXTURE_BLOCK_GRASS_SIDE;
    hhc_block_buf[BLOCK_GRASS].texture_index[4] = TEXTURE_BLOCK_GRASS_TOP;
    hhc_block_buf[BLOCK_GRASS].texture_index[5] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_GRASS].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_DIRT].asset, FSL_ASSET_CUSTOM,
            "Dirt Block", "block_dirt", "block_dirt", NULL);
    hhc_block_buf[BLOCK_DIRT].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_DIRT].texture_index[0] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_DIRT].texture_index[1] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_DIRT].texture_index[2] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_DIRT].texture_index[3] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_DIRT].texture_index[4] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_DIRT].texture_index[5] = TEXTURE_BLOCK_DIRT;
    hhc_block_buf[BLOCK_DIRT].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_DIRTUP].asset, FSL_ASSET_CUSTOM,
            "Dirtup", "block_dirtup", "block_dirtup", NULL);
    hhc_block_buf[BLOCK_DIRTUP].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_DIRTUP].texture_index[0] = TEXTURE_BLOCK_DIRTUP;
    hhc_block_buf[BLOCK_DIRTUP].texture_index[1] = TEXTURE_BLOCK_DIRTUP;
    hhc_block_buf[BLOCK_DIRTUP].texture_index[2] = TEXTURE_BLOCK_DIRTUP;
    hhc_block_buf[BLOCK_DIRTUP].texture_index[3] = TEXTURE_BLOCK_DIRTUP;
    hhc_block_buf[BLOCK_DIRTUP].texture_index[4] = TEXTURE_BLOCK_DIRTUP;
    hhc_block_buf[BLOCK_DIRTUP].texture_index[5] = TEXTURE_BLOCK_DIRTUP;
    hhc_block_buf[BLOCK_DIRTUP].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_STONE].asset, FSL_ASSET_CUSTOM,
            "Stone", "block_stone", "block_stone", NULL);
    hhc_block_buf[BLOCK_STONE].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_STONE].texture_index[0] = TEXTURE_BLOCK_STONE;
    hhc_block_buf[BLOCK_STONE].texture_index[1] = TEXTURE_BLOCK_STONE;
    hhc_block_buf[BLOCK_STONE].texture_index[2] = TEXTURE_BLOCK_STONE;
    hhc_block_buf[BLOCK_STONE].texture_index[3] = TEXTURE_BLOCK_STONE;
    hhc_block_buf[BLOCK_STONE].texture_index[4] = TEXTURE_BLOCK_STONE;
    hhc_block_buf[BLOCK_STONE].texture_index[5] = TEXTURE_BLOCK_STONE;
    hhc_block_buf[BLOCK_STONE].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_SAND].asset, FSL_ASSET_CUSTOM,
            "Sand", "block_sand", "block_sand", NULL);
    hhc_block_buf[BLOCK_SAND].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_SAND].texture_index[0] = TEXTURE_BLOCK_SAND;
    hhc_block_buf[BLOCK_SAND].texture_index[1] = TEXTURE_BLOCK_SAND;
    hhc_block_buf[BLOCK_SAND].texture_index[2] = TEXTURE_BLOCK_SAND;
    hhc_block_buf[BLOCK_SAND].texture_index[3] = TEXTURE_BLOCK_SAND;
    hhc_block_buf[BLOCK_SAND].texture_index[4] = TEXTURE_BLOCK_SAND;
    hhc_block_buf[BLOCK_SAND].texture_index[5] = TEXTURE_BLOCK_SAND;
    hhc_block_buf[BLOCK_SAND].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_GLASS].asset, FSL_ASSET_CUSTOM,
            "Glass", "block_glass", "block_glass", NULL);
    hhc_block_buf[BLOCK_GLASS].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_GLASS].texture_index[0] = TEXTURE_BLOCK_GLASS;
    hhc_block_buf[BLOCK_GLASS].texture_index[1] = TEXTURE_BLOCK_GLASS;
    hhc_block_buf[BLOCK_GLASS].texture_index[2] = TEXTURE_BLOCK_GLASS;
    hhc_block_buf[BLOCK_GLASS].texture_index[3] = TEXTURE_BLOCK_GLASS;
    hhc_block_buf[BLOCK_GLASS].texture_index[4] = TEXTURE_BLOCK_GLASS;
    hhc_block_buf[BLOCK_GLASS].texture_index[5] = TEXTURE_BLOCK_GLASS;
    hhc_block_buf[BLOCK_GLASS].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].asset, FSL_ASSET_CUSTOM,
            "Birch Wood Log", "wood_birch_log", "wood_birch_log", NULL);
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].texture_index[0] = TEXTURE_BLOCK_WOOD_BIRCH_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].texture_index[1] = TEXTURE_BLOCK_WOOD_BIRCH_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].texture_index[2] = TEXTURE_BLOCK_WOOD_BIRCH_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].texture_index[3] = TEXTURE_BLOCK_WOOD_BIRCH_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].texture_index[4] = TEXTURE_BLOCK_WOOD_BIRCH_LOG_TOP;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].texture_index[5] = TEXTURE_BLOCK_WOOD_BIRCH_LOG_TOP;
    hhc_block_buf[BLOCK_WOOD_BIRCH_LOG].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].asset, FSL_ASSET_CUSTOM,
            "Birch Wood Planks", "wood_birch_planks", "wood_birch_planks", NULL);
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].texture_index[0] = TEXTURE_BLOCK_WOOD_BIRCH_PLANKS;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].texture_index[1] = TEXTURE_BLOCK_WOOD_BIRCH_PLANKS;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].texture_index[2] = TEXTURE_BLOCK_WOOD_BIRCH_PLANKS;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].texture_index[3] = TEXTURE_BLOCK_WOOD_BIRCH_PLANKS;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].texture_index[4] = TEXTURE_BLOCK_WOOD_BIRCH_PLANKS;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].texture_index[5] = TEXTURE_BLOCK_WOOD_BIRCH_PLANKS;
    hhc_block_buf[BLOCK_WOOD_BIRCH_PLANKS].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].asset, FSL_ASSET_CUSTOM,
            "Cherry Wood Log", "wood_cherry_log", "wood_cherry_log", NULL);
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].texture_index[0] = TEXTURE_BLOCK_WOOD_CHERRY_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].texture_index[1] = TEXTURE_BLOCK_WOOD_CHERRY_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].texture_index[2] = TEXTURE_BLOCK_WOOD_CHERRY_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].texture_index[3] = TEXTURE_BLOCK_WOOD_CHERRY_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].texture_index[4] = TEXTURE_BLOCK_WOOD_CHERRY_LOG_TOP;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].texture_index[5] = TEXTURE_BLOCK_WOOD_CHERRY_LOG_TOP;
    hhc_block_buf[BLOCK_WOOD_CHERRY_LOG].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].asset, FSL_ASSET_CUSTOM,
            "Cherry Wood Planks", "wood_cherry_planks", "wood_cherry_planks", NULL);
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].texture_index[0] = TEXTURE_BLOCK_WOOD_CHERRY_PLANKS;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].texture_index[1] = TEXTURE_BLOCK_WOOD_CHERRY_PLANKS;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].texture_index[2] = TEXTURE_BLOCK_WOOD_CHERRY_PLANKS;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].texture_index[3] = TEXTURE_BLOCK_WOOD_CHERRY_PLANKS;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].texture_index[4] = TEXTURE_BLOCK_WOOD_CHERRY_PLANKS;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].texture_index[5] = TEXTURE_BLOCK_WOOD_CHERRY_PLANKS;
    hhc_block_buf[BLOCK_WOOD_CHERRY_PLANKS].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_WOOD_OAK_LOG].asset, FSL_ASSET_CUSTOM,
            "Oak Wood Log", "wood_oak_log", "wood_oak_log", NULL);
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].texture_index[0] = TEXTURE_BLOCK_WOOD_OAK_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].texture_index[1] = TEXTURE_BLOCK_WOOD_OAK_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].texture_index[2] = TEXTURE_BLOCK_WOOD_OAK_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].texture_index[3] = TEXTURE_BLOCK_WOOD_OAK_LOG_SIDE;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].texture_index[4] = TEXTURE_BLOCK_WOOD_OAK_LOG_TOP;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].texture_index[5] = TEXTURE_BLOCK_WOOD_OAK_LOG_TOP;
    hhc_block_buf[BLOCK_WOOD_OAK_LOG].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].asset, FSL_ASSET_CUSTOM,
            "Oak Wood Planks", "wood_oak_planks", "wood_oak_planks", NULL);
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].texture_index[0] = TEXTURE_BLOCK_WOOD_OAK_PLANKS;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].texture_index[1] = TEXTURE_BLOCK_WOOD_OAK_PLANKS;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].texture_index[2] = TEXTURE_BLOCK_WOOD_OAK_PLANKS;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].texture_index[3] = TEXTURE_BLOCK_WOOD_OAK_PLANKS;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].texture_index[4] = TEXTURE_BLOCK_WOOD_OAK_PLANKS;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].texture_index[5] = TEXTURE_BLOCK_WOOD_OAK_PLANKS;
    hhc_block_buf[BLOCK_WOOD_OAK_PLANKS].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD, FRICTION_BLOCK_HARD,
                0.0, 0.0, 0.0, 0.0);

    fsl_asset_metadata_set(&hhc_block_buf[BLOCK_BLOOD].asset, FSL_ASSET_CUSTOM,
            "Blood Block", "block_blood", "block_blood", NULL);
    hhc_block_buf[BLOCK_BLOOD].state = BLOCK_STATE_SOLID;
    hhc_block_buf[BLOCK_BLOOD].texture_index[0] = TEXTURE_BLOCK_BLOOD;
    hhc_block_buf[BLOCK_BLOOD].texture_index[1] = TEXTURE_BLOCK_BLOOD;
    hhc_block_buf[BLOCK_BLOOD].texture_index[2] = TEXTURE_BLOCK_BLOOD;
    hhc_block_buf[BLOCK_BLOOD].texture_index[3] = TEXTURE_BLOCK_BLOOD;
    hhc_block_buf[BLOCK_BLOOD].texture_index[4] = TEXTURE_BLOCK_BLOOD;
    hhc_block_buf[BLOCK_BLOOD].texture_index[5] = TEXTURE_BLOCK_BLOOD;
    hhc_block_buf[BLOCK_BLOOD].physics_material =
        fsl_physics_material_init(FRICTION_BLOCK_WET, FRICTION_BLOCK_WET, FRICTION_BLOCK_WET,
                0.0, 0.0, 0.0, 0.0);
}

void assets_mem_arena_callback_remap_func(fsl_mem_arena *x, void *data)
{
    (void)x;
    (void)data;

    fsl_mem_handle_cache(&handle_texture_internal);
    fsl_mem_handle_cache(&handle_fbo_internal);
    fsl_mem_handle_cache(&handle_mesh_internal);
    fsl_mem_handle_cache(&handle_shader_internal);
    fsl_mem_handle_cache(&handle_block_internal);
    fsl_mem_handle_cache(&handle_block_textures_internal);
    hhc_texture_buf = handle_texture_internal.p;
    hhc_fbo_buf = handle_fbo_internal.p;
    hhc_mesh_buf = handle_mesh_internal.p;
    hhc_shader_buf = handle_shader_internal.p;
    hhc_block_buf = handle_block_internal.p;
    block_textures_internal = handle_block_textures_internal.p;
}

/* ---- special_blocks ------------------------------------------------------ */

/* ---- items --------------------------------------------------------------- */

/* ---- tools --------------------------------------------------------------- */

