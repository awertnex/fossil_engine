#include "deps/fossil/common/types.h"

#include "deps/fossil/assets/asset_types.h"
#include "deps/fossil/logger/logger.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/memory/memory.h"
#include "deps/fossil/shaders/shader_types.h"
#include "deps/fossil/time/time.h"
#include "deps/fossil/ui/ui_element.h"

#include "deps/fossil/external/glad/gl.h"

#include "../../chunking/chunking.h"
#include "../../settings/settings.h"

#include "../../h/assets.h"
#include "../../h/diagnostics.h"
#include "../../h/main.h"

#include "chunking_debug_tools.h"
#include "chunking_debug_tools_internal.h"

/* ---- section: definitions ------------------------------------------------ */

#define CHUNK_GIZMO_PIXEL_HEIGHT 160
#define CHUNK_GIZMO_Z_LAYER_HEIGHT 0.03f

enum ui_element_index
{
    UI_ELEMENT_CONTAINER_GIZMO,
    UI_ELEMENT_CUSTOM_GIZMO,
    UI_ELEMENT_CONTAINER_TOGGLE_LEGEND,
    UI_ELEMENT_PANEL_LEGEND,
    UI_ELEMENT_COUNT
}; /* ui_element_index */

/**
 *  @brief one entry in a chunk gizmo render buffer.
 */
typedef struct hhc_chunk_gizmo_entry
{
    v4i8 pos;
    v4u8 color;
    f32 offset; /* z offset, in normalized coordinates */
} hhc_chunk_gizmo_entry;

/**
 *  @brief chunk gizmo render buffer data for chunk colors.
 */
typedef struct hhc_chunk_gizmo
{
    b8 initialized;
    GLuint vao;
    GLuint data_buf;            /* format: 0xxxyyzz00, 0xrrggbbaa */
    fsl_mem_handle handle;
    hhc_chunk_gizmo_entry *p;   /* cached pointer from `handle` */
} hhc_chunk_gizmo;

/* ---- section: declarations ----------------------------------------------- */

fsl_ui_element ui_element_gizmo[UI_ELEMENT_COUNT] = {0};
fsl_ui_element ui_element_color[CHUNK_DEBUG_COLOR_COUNT] = {0};

f32 chunk_gizmo_layer_position[CHUNK_DEBUG_COLOR_COUNT] = {0};

/**
 *  @brief 3D chunk gizmo to showcase chunk status.
 */
hhc_chunk_gizmo chunk_gizmo = {0};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @internal
 */
static void chunk_gizmo_layer_position_set_internal(u32 index, i32 gizmo_z_layer);

/**
 *  @internal
 */
static void chunk_gizmo_draw_func(fsl_ui_element *element, void *data);

/**
 *  @internal
 */
static void chunk_debug_container_gizmo_click_func(fsl_ui_event event, void *data);

/* ---- section: implementation --------------------------------------------- */

static void chunk_gizmo_layer_position_set_internal(u32 index, i32 gizmo_z_layer)
{
    chunk_gizmo_layer_position[index] = (f32)gizmo_z_layer * CHUNK_GIZMO_Z_LAYER_HEIGHT;
}

u32 chunk_gizmo_init_internal(fsl_len chunk_count)
{
    u32 i = 0;
    u64 entry_stride = sizeof(hhc_chunk_gizmo_entry);

    if (chunk_gizmo.initialized)
    {
        *GAME_ERR = FSL_ERR_SUCCESS;
        return *GAME_ERR;
    }

    if (!memory_arena_chunk_debug_internal.buf ||

            fsl_mem_arena_push(&memory_arena_chunk_debug_internal, &chunk_gizmo.handle,
                chunk_count * entry_stride,
                "chunk_gizmo_init_internal().chunk_gizmo.handle") != FSL_ERR_SUCCESS)
        goto cleanup;

    chunk_gizmo.p = fsl_mem_handle_get(chunk_gizmo.handle);

    glGenVertexArrays(1, &chunk_gizmo.vao);
    glGenBuffers(1, &chunk_gizmo.data_buf);

    glBindVertexArray(chunk_gizmo.vao);

    glBindBuffer(GL_ARRAY_BUFFER, chunk_gizmo.data_buf);
    glBufferData(GL_ARRAY_BUFFER, chunk_count * entry_stride, NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribIPointer(0, 4, GL_BYTE, entry_stride, (void*)0);
    glVertexAttribDivisor(0, 1);

    glEnableVertexAttribArray(1);
    glVertexAttribIPointer(1, 4, GL_UNSIGNED_BYTE, entry_stride, (void*)sizeof(v4i8));
    glVertexAttribDivisor(1, 1);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, entry_stride, (void*)(2 * sizeof(v4u8)));
    glVertexAttribDivisor(2, 1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_NONE, 3);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_LOADING, 2);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_GENERATING_BASE_TERRAIN, 0);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_MESHING, 0);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_LIGHTING, 0);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_AO, 0);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_FINISHING, 0);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE, 0);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE_NON_VISIBLE, 1);
    chunk_gizmo_layer_position_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE_AIR, 1);

    /* ---- region.start: chunk gizmo UI layout ----------------------------- */

    /* element: gizmo container */
    fsl_ui_element_init(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            FSL_UI_ELEMENT_TYPE_CONTAINER);
    fsl_ui_element_position_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            render->size.x, 0, 0, 0, 0, 0);
    fsl_ui_element_size_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            0, 0, CHUNK_GIZMO_PIXEL_HEIGHT, CHUNK_GIZMO_PIXEL_HEIGHT);
    fsl_ui_element_scale_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_alignment_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO], 1, -1);
    fsl_ui_element_bake(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO]);

    /* element: toggle-legend container */
    fsl_ui_element_init(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND],
            FSL_UI_ELEMENT_TYPE_CONTAINER);
    fsl_ui_element_position_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND],
            0, 0, 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT / 2,
            CHUNK_GIZMO_PIXEL_HEIGHT / 2);
    fsl_ui_element_size_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND],
            0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT * FSL_HALF_PI / 2.0,
            CHUNK_GIZMO_PIXEL_HEIGHT * FSL_HALF_PI / 2.0);
    fsl_ui_element_scale_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND],
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_alignment_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND], 0, 0);
    fsl_ui_element_event_callback_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND],
            FSL_UI_EVENT_TYPE_CLICK, chunk_debug_container_gizmo_click_func, NULL);
    fsl_ui_element_attach(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            &ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND]);
    fsl_ui_element_bake(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND]);

    /* element: gizmo drawable */
    fsl_ui_element_init(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO],
            FSL_UI_ELEMENT_TYPE_CUSTOM);
    fsl_ui_element_size_set(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO], 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT, CHUNK_GIZMO_PIXEL_HEIGHT);
    fsl_ui_element_scale_set(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO],
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_alignment_set(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO], -2, -2);
    fsl_ui_element_attach(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            &ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO]);
    fsl_ui_element_bake(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO]);

    /* element: legend panel */
    fsl_ui_element_init(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND],
            FSL_UI_ELEMENT_TYPE_PANEL);
    fsl_ui_element_position_set(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND], 0, 0, 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT / 2, CHUNK_GIZMO_PIXEL_HEIGHT);
    fsl_ui_element_size_set(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND], 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT / 2 + SET_MARGIN * 2,
            (CHUNK_DEBUG_COLOR_COUNT - 1) * 6 + (CHUNK_DEBUG_COLOR_COUNT - 2) * 3 + SET_MARGIN * 2);
    fsl_ui_element_scale_set(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND],
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_alignment_set(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND], 0, -1);
    fsl_ui_element_tint_hex_set(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND], 0xffffffa0);
    fsl_ui_element_attach(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            &ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND]);
    fsl_ui_element_bake(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND]);

    /* elements: legend color rectangles */
    for (i = 1; i < CHUNK_DEBUG_COLOR_COUNT; ++i)
    {
        fsl_ui_element_init(&ui_element_color[i],
                FSL_UI_ELEMENT_TYPE_RECTANGLE);
        fsl_ui_element_position_set(&ui_element_color[i], 0, 0, 0, 0,
                SET_MARGIN, SET_MARGIN + 9 * (i - 1));
        fsl_ui_element_size_set(&ui_element_color[i], 0, 0,
                6, 6);
        fsl_ui_element_scale_set(&ui_element_color[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_tint_rgba_set(&ui_element_color[i],
                (f32)chunk_debug_color[i].x / 0xff,
                (f32)chunk_debug_color[i].y / 0xff,
                (f32)chunk_debug_color[i].z / 0xff,
                (f32)chunk_debug_color[i].w / 0xff);
        fsl_ui_element_attach(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND],
                &ui_element_color[i]);
        fsl_ui_element_bake(&ui_element_color[i]);
    }

    /* ---- region.end: chunk gizmo UI layout ------------------------------- */

    chunk_debug_chunk_gizmo_ui_bake();

    chunk_gizmo.initialized = TRUE;

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    chunk_gizmo_free_internal();
    return *GAME_ERR;
}

void chunk_gizmo_free_internal(void)
{
    if (chunk_gizmo.initialized)
    {
        chunk_gizmo.initialized = FALSE;
        glDeleteBuffers(1, &chunk_gizmo.data_buf);
        glDeleteVertexArrays(1, &chunk_gizmo.vao);
        fsl_mem_arena_pop(&chunk_gizmo.handle, "chunk_gizmo_free_internal().chunk_gizmo.handle");
    }
}

void chunk_debug_chunk_gizmo_ui_bake(void)
{
    u32 i = 0;

    if (!chunk_gizmo.initialized)
        return;

    fsl_ui_element_position_set(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO],
            render->size.x, 0, 0, 0, 0, 0);

    for (i = 0; i < UI_ELEMENT_COUNT; ++i)
    {
        fsl_ui_element_scale_set(&ui_element_gizmo[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_bake(&ui_element_gizmo[i]);
    }

    for (i = 0; i < CHUNK_DEBUG_COLOR_COUNT; ++i)
    {
        fsl_ui_element_scale_set(&ui_element_color[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_bake(&ui_element_color[i]);
    }
}

void chunk_debug_chunk_gizmo_draw(const fsl_camera *camera)
{
    u32 i = 0;

    if (settings.flag.gui_scale_dirty)
        chunk_debug_chunk_gizmo_ui_bake();

    fsl_ui_element_draw_callback_set(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO],
            chunk_gizmo_draw_func, camera);

    fsl_ui_element_draw(&ui_element_gizmo[UI_ELEMENT_CONTAINER_GIZMO]);
    fsl_ui_element_draw(&ui_element_gizmo[UI_ELEMENT_CUSTOM_GIZMO]);
    fsl_ui_element_draw(&ui_element_gizmo[UI_ELEMENT_CONTAINER_TOGGLE_LEGEND]);

    if (core.debug.chunk_gizmo_legend)
    {
        fsl_ui_element_draw(&ui_element_gizmo[UI_ELEMENT_PANEL_LEGEND]);

        for (i = 1; i < CHUNK_DEBUG_COLOR_COUNT; ++i)
            fsl_ui_element_draw(&ui_element_color[i]);
    }
}

static void chunk_gizmo_draw_func(fsl_ui_element *element, void *data)
{
    fsl_ui_element_custom *custom = (fsl_ui_element_custom*)element->body.p;
    fsl_camera *camera = (fsl_camera*)data;
    f32 scale = ((f32)CHUNK_GIZMO_PIXEL_HEIGHT / 2.0f / (f32)settings.chunk_buf_diameter) *
        render->ndc_scale.y * settings.gui_scale;
    m4f32 mat_scale = {0};
    m4f32 mat_offset = {0};
    m4f32 mat_transform = {0};

    mat_scale.a11 = scale;
    mat_scale.a22 = scale;
    mat_scale.a33 = scale;
    mat_scale.a44 = 1.0f;

    mat_offset.a11 = 1.0f;
    mat_offset.a22 = 1.0f;
    mat_offset.a33 = 1.0f;
    mat_offset.a41 = custom->quad.quad.pos.x;
    mat_offset.a42 = custom->quad.quad.pos.y;
    mat_offset.a44 = 1.0f;

    mat_transform = fsl_multiply_m4f32(mat_scale, camera->projection.target);
    mat_transform = fsl_multiply_m4f32(mat_transform, camera->projection.rotation);
    mat_transform = fsl_multiply_m4f32(mat_transform, camera->projection.orientation);
    mat_transform = fsl_multiply_m4f32(mat_transform, camera->projection.projection);
    mat_transform = fsl_multiply_m4f32(mat_transform, mat_offset);

    glUseProgram(hhc_shader_buf[SHADER_GIZMO_CHUNK].asset.id);

    glUniform2iv(uniform.gizmo_chunk.render_size, 1, (GLint*)&render->size);
    glUniform1i(uniform.gizmo_chunk.chunk_buf_diameter, settings.chunk_buf_diameter);
    glUniformMatrix4fv(uniform.gizmo_chunk.mat_projection, 1, GL_FALSE, (GLfloat*)&mat_transform);
    glUniform3f(uniform.gizmo_chunk.camera_position,
            -camera->yaw.cos * camera->pitch.cos,
            camera->yaw.sin * camera->pitch.cos,
            camera->pitch.sin);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(chunk_gizmo.vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 36, chunk_order.chunks_max);
    glEnable(GL_BLEND);
}

void chunk_debug_chunk_gizmo_write(const hhc_chunk *chunk)
{
    u32 index = chunk_order.inv[chunk->cti];
    i8 radius = settings.chunk_buf_radius;
    hhc_chunk_gizmo_entry *entry = &chunk_gizmo.p[index];
    v4u8 color = chunk_debug_color[chunk->status];

    if (chunk->flag & FLAG_CHUNK_LOADED)
    {
        entry->pos.x = (chunk->cti % settings.chunk_buf_diameter) - radius;
        entry->pos.y = ((chunk->cti / settings.chunk_buf_diameter) % settings.chunk_buf_diameter) - radius;
        entry->pos.z = (chunk->cti / settings.chunk_buf_layer) - radius;
    }

    entry->color.x = (u8)fsl_clamp_i32(color.x + chunk->debug_color_bias, 0, 0xff);
    entry->color.y = (u8)fsl_clamp_i32(color.y + chunk->debug_color_bias, 0, 0xff);
    entry->color.z = (u8)fsl_clamp_i32(color.z + chunk->debug_color_bias, 0, 0xff);
    entry->color.w = color.w;
    entry->offset = chunk_gizmo_layer_position[chunk->status];
}

void chunk_debug_chunk_gizmo_bake(void)
{
    static u64 bake_interval = 0;
    u64 refresh_rate = FSL_SEC2NSEC / CHUNK_GIZMO_REFRESH_RATE;

    if (core.debug.chunk_gizmo &&
            fsl_on_time_interval(&bake_interval, refresh_rate, render->time))
    {
        glBindBuffer(GL_ARRAY_BUFFER, chunk_gizmo.data_buf);
        glBufferData(GL_ARRAY_BUFFER, chunk_order.chunks_max * sizeof(hhc_chunk_gizmo_entry),
                chunk_gizmo.p, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}

static void chunk_debug_container_gizmo_click_func(fsl_ui_event event, void *data)
{
    (void)event;
    (void)data;

    core.debug.chunk_gizmo_legend ^= 1;

    if (core.debug.chunk_gizmo_legend)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Gizmo Legend On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Gizmo Legend Off\n");
}
