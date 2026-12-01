#include "deps/fossil/common/types.h"
#include "deps/fossil/assets/asset_types.h"
#include "deps/fossil/assets/mesh/mesh.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/memory/memory.h"
#include "deps/fossil/shaders/shader_types.h"
#include "deps/fossil/ui/ui_element.h"

#include "deps/fossil/h/time.h"

#include "deps/fossil/external/glad/gl.h"

#include "../settings/settings.h"

#include "../h/common.h"
#include "../h/assets.h"
#include "../h/diagnostics.h"
#include "../h/main.h"

#include "chunking.h"
#include "chunking_debug_tools.h"
#include "chunking_internal.h"

/* ---- section: definitions ------------------------------------------------ */

/**
 *  @brief one entry in a chunk gizmo render buffer.
 */
typedef struct hhc_chunk_gizmo_entry
{
    v4i8 pos;
    v4u8 color;
    f32 offset; /* z offset in screen-space coordinates */
} hhc_chunk_gizmo_entry;

/**
 *  @brief chunk gizmo render buffer data for chunk colors.
 *
 *  for rendering chunk gizmo in one draw call.
 *
 *  format: 0xxxyyzz00, 0xrrggbbaa.
 */
typedef struct hhc_chunk_gizmo
{
    b8 initialized;
    GLuint vao;
    GLuint data_buf;
    fsl_mem_handle handle;
    hhc_chunk_gizmo_entry *p; /* cached pointer from `handle` */
} hhc_chunk_gizmo;

static struct /* chunk_gizmo_ui_layout */
{
    fsl_ui_element_container gizmo_container;
    fsl_ui_element_custom gizmo_drawable;

    fsl_ui_element_panel legend_panel;
    fsl_ui_element_rectangle legend_colors[CHUNK_DEBUG_COLOR_COUNT];
} chunk_gizmo_ui_layout = {0};

/* ---- section: signatures ------------------------------------------------- */

static u32 chunk_debug_chunk_gizmo_init_internal(fsl_len chunk_count);
static void chunk_debug_chunk_gizmo_draw_func(fsl_ui_element *element, void *data);

/* ---- section: declarations ----------------------------------------------- */

static fsl_mem_arena memory_arena_chunk_debug_internal = {0};

v4u8 chunk_debug_color[CHUNK_DEBUG_COLOR_COUNT] = {0};
f32 chunk_gizmo_layer_position[CHUNK_DEBUG_COLOR_COUNT] = {0};

/**
 *  @brief 3D chunk gizmo to showcase chunk status.
 */
hhc_chunk_gizmo chunk_gizmo = {0};

/* ---- section: implementation --------------------------------------------- */

static void chunk_gizmo_metadata_set_internal(u32 index, u32 debug_color, i32 gizmo_z_layer)
{
    chunk_debug_color[index].x = (debug_color >> 0x18) & 0xff;
    chunk_debug_color[index].y = (debug_color >> 0x10) & 0xff;
    chunk_debug_color[index].z = (debug_color >> 0x08) & 0xff;
    chunk_debug_color[index].w = (debug_color >> 0x00) & 0xff;
    chunk_gizmo_layer_position[index] = (f32)gizmo_z_layer * CHUNK_GIZMO_Z_LAYER_HEIGHT;
}

u32 chunk_debug_init_internal(fsl_len chunk_count)
{
    if (fsl_mem_arena_init(&memory_arena_chunk_debug_internal,
                "chunk_debug_init().memory_arena_chunk_debug_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (chunk_debug_chunk_gizmo_init_internal(chunk_count) != FSL_ERR_SUCCESS)
        goto cleanup;

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    chunk_debug_free_internal();
    return *GAME_ERR;
}

void chunk_debug_free_internal(void)
{
    if (chunk_gizmo.initialized)
    {
        chunk_gizmo.initialized = FALSE;
        glDeleteBuffers(1, &chunk_gizmo.data_buf);
        glDeleteVertexArrays(1, &chunk_gizmo.vao);
    }

    fsl_mem_arena_free(&memory_arena_chunk_debug_internal,
            "chunk_debug_free_internal().memory_arena_chunk_debug_internal");
}

static u32 chunk_debug_chunk_gizmo_init_internal(fsl_len chunk_count)
{
    u32 i = 0;
    u64 entry_stride = sizeof(hhc_chunk_gizmo_entry);

    if (fsl_mem_arena_push(&memory_arena_chunk_debug_internal, &chunk_gizmo.handle,
                chunk_count * entry_stride,
                "chunk_debug_chunk_gizmo_init_internal().chunk_gizmo.handle") != FSL_ERR_SUCCESS)
        return *GAME_ERR;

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

    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_NONE,
            0, 3);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_LOADING,
            CHUNK_DEBUG_COLOR_LOADING, 2);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_GENERATING_BASE_TERRAIN,
            CHUNK_DEBUG_COLOR_GENERATING, 0);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_MESHING,
            CHUNK_DEBUG_COLOR_MESHING, 0);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_LIGHTING,
            CHUNK_DEBUG_COLOR_LIGHTING, 0);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_AO,
            CHUNK_DEBUG_COLOR_AO, 0);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_FINISHING,
            CHUNK_DEBUG_COLOR_FINISHING, 0);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE,
            CHUNK_DEBUG_COLOR_DONE, 0);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE_NON_VISIBLE,
            CHUNK_DEBUG_COLOR_DONE_NON_VISIBLE, 1);
    chunk_gizmo_metadata_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE_AIR,
            CHUNK_DEBUG_COLOR_DONE_AIR, 1);

    /* ---- region.start: chunk gizmo UI layout ----------------------------- */

    fsl_ui_element_type_set(&chunk_gizmo_ui_layout.gizmo_container,
            FSL_UI_ELEMENT_TYPE_CONTAINER);
    fsl_ui_element_position_set(&chunk_gizmo_ui_layout.gizmo_container,
            render->size.x, 0, 0, 0, CHUNK_GIZMO_PIXEL_HEIGHT, 0);

    fsl_ui_element_type_set(&chunk_gizmo_ui_layout.gizmo_drawable,
            FSL_UI_ELEMENT_TYPE_CUSTOM);
    fsl_ui_element_position_set(&chunk_gizmo_ui_layout.gizmo_drawable, 0, 0, 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT, CHUNK_GIZMO_PIXEL_HEIGHT);
    fsl_ui_element_size_set(&chunk_gizmo_ui_layout.gizmo_drawable, 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT, CHUNK_GIZMO_PIXEL_HEIGHT);
    fsl_ui_element_scale_set(&chunk_gizmo_ui_layout.gizmo_drawable,
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_attach(&chunk_gizmo_ui_layout.gizmo_container,
            &chunk_gizmo_ui_layout.gizmo_drawable);

    fsl_ui_element_type_set(&chunk_gizmo_ui_layout.legend_panel,
            FSL_UI_ELEMENT_TYPE_PANEL);
    fsl_ui_element_position_set(&chunk_gizmo_ui_layout.legend_panel, 0, 0, 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT, CHUNK_GIZMO_PIXEL_HEIGHT * 2);
    fsl_ui_element_size_set(&chunk_gizmo_ui_layout.legend_panel, 0, 0,
            CHUNK_GIZMO_PIXEL_HEIGHT + SET_MARGIN * 2,
            (CHUNK_DEBUG_COLOR_COUNT - 1) * 6 + (CHUNK_DEBUG_COLOR_COUNT - 2) * 3 + SET_MARGIN * 2);
    fsl_ui_element_scale_set(&chunk_gizmo_ui_layout.legend_panel,
            settings.gui_scale, settings.gui_scale);
    fsl_ui_element_alignment_set(&chunk_gizmo_ui_layout.legend_panel, 0, -1);
    fsl_ui_element_attach(&chunk_gizmo_ui_layout.gizmo_container,
            &chunk_gizmo_ui_layout.legend_panel);
    fsl_ui_element_tint_hex_set(&chunk_gizmo_ui_layout.legend_panel, 0xffffffa0);

    for (i = 1; i < CHUNK_DEBUG_COLOR_COUNT; ++i)
    {
        fsl_ui_element_type_set(&chunk_gizmo_ui_layout.legend_colors[i],
                FSL_UI_ELEMENT_TYPE_RECTANGLE);
        fsl_ui_element_position_set(&chunk_gizmo_ui_layout.legend_colors[i], 0, 0, 0, 0,
                SET_MARGIN, SET_MARGIN + 9 * (i - 1));
        fsl_ui_element_size_set(&chunk_gizmo_ui_layout.legend_colors[i], 0, 0,
                6, 6);
        fsl_ui_element_scale_set(&chunk_gizmo_ui_layout.legend_colors[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_tint_rgba_set(&chunk_gizmo_ui_layout.legend_colors[i],
                (f32)chunk_debug_color[i].x / 0xff,
                (f32)chunk_debug_color[i].y / 0xff,
                (f32)chunk_debug_color[i].z / 0xff,
                (f32)chunk_debug_color[i].w / 0xff);
        fsl_ui_element_attach(&chunk_gizmo_ui_layout.legend_panel,
                &chunk_gizmo_ui_layout.legend_colors[i]);
    }

    /* ---- region.end: chunk gizmo UI layout ------------------------------- */

    chunk_debug_chunk_gizmo_bake();

    chunk_gizmo.initialized = TRUE;

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;
}

void chunk_debug_chunk_gizmo_bake(void)
{
    u32 i = 0;

    fsl_ui_element_position_set(&chunk_gizmo_ui_layout.gizmo_container,
            render->size.x, 0, 0, 0, -CHUNK_GIZMO_PIXEL_HEIGHT * 4, 0);

    fsl_ui_element_bake(&chunk_gizmo_ui_layout.gizmo_container);
    fsl_ui_element_bake(&chunk_gizmo_ui_layout.gizmo_drawable);
    fsl_ui_element_bake(&chunk_gizmo_ui_layout.legend_panel);

    for (i = 1; i < CHUNK_DEBUG_COLOR_COUNT; ++i)
        fsl_ui_element_bake(&chunk_gizmo_ui_layout.legend_colors[i]);
}

void chunk_debug_chunk_gizmo_draw(const fsl_camera *camera)
{
    u32 i = 0;

    if (!core.debug.chunk_gizmo)
        return;

    fsl_ui_element_draw_callback_set(&chunk_gizmo_ui_layout.gizmo_drawable,
            chunk_debug_chunk_gizmo_draw_func, camera);

    fsl_ui_element_draw(&chunk_gizmo_ui_layout.gizmo_container);
    fsl_ui_element_draw(&chunk_gizmo_ui_layout.legend_panel);

    for (i = 1; i < CHUNK_DEBUG_COLOR_COUNT; ++i)
        fsl_ui_element_draw(&chunk_gizmo_ui_layout.legend_colors[i]);

    fsl_ui_element_draw(&chunk_gizmo_ui_layout.gizmo_drawable);
}

static void chunk_debug_chunk_gizmo_draw_func(fsl_ui_element *element, void *data)
{
    fsl_ui_element_custom *custom = (fsl_ui_element_custom*)element;
    fsl_camera *camera = (fsl_camera*)data;
    fsl_shader_program *shader_p = fsl_mem_handle_get(hhc_shader_buf);
    f32 scale = (CHUNK_GIZMO_PIXEL_HEIGHT / (f32)settings.chunk_buf_diameter) *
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

    glUseProgram(shader_p[SHADER_GIZMO_CHUNK].asset.id);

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

void chunk_debug_chunk_gizmo_write_internal(const hhc_chunk *chunk)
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

void chunk_debug_chunk_gizmo_bake_internal(void)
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

void chunk_debug_scheduler_visualizer_draw(const fsl_camera *camera)
{
    fsl_mesh *mesh_p = fsl_mem_handle_get(hhc_mesh_buf);
    u32 i = 0;
    hhc_chunk *chunk = NULL;
    hhc_chunk_bucket bucket = {0};
    u32 bucket_end = 0;
    u32 distance = 0;
    f32 distance_normalized = 0.0f;
    v4f32 color = {0};

    distance = chunk_sphere_radius_get_internal(settings.render_distance);

    glBindVertexArray(mesh_p[MESH_CUBE_OF_HAPPINESS].vao);
    glUniformMatrix4fv(uniform.bounding_box.mat_perspective, 1, GL_FALSE,
            (GLfloat*)&camera->projection.perspective);
    glUniform3f(uniform.bounding_box.size,
            CHUNK_DIAMETER, CHUNK_DIAMETER, CHUNK_DIAMETER);

    for (; i < chunk_sched.buckets_max; ++i)
    {
        bucket = chunk_sched.bucket[i];

        if (bucket.count)
        {
            bucket_end = bucket.pos + bucket.len;
            do
            {
                chunk = chunk_sched.p[bucket.pop];

                distance_normalized = (f32)chunk->cpi / distance;
                color.x = fsl_map_range_f32(distance_normalized, 0.0f, 1.0f, 0.3f, 0.9f);
                color.y = fsl_map_range_f32(distance_normalized, 0.0f, 1.0f, 0.9f, 0.3f);
                color.z = fsl_map_range_f32(distance_normalized, 0.0f, 1.0f, 0.3f, 0.3f);
                color.w = fsl_map_range_f32(distance_normalized, 0.0f, 1.0f, 1.0f, 0.3f);

                glUniform3f(uniform.bounding_box.position,
                        (f32)(chunk->pos_world.x * CHUNK_DIAMETER),
                        (f32)(chunk->pos_world.y * CHUNK_DIAMETER),
                        (f32)(chunk->pos_world.z * CHUNK_DIAMETER));
                glUniform4fv(uniform.bounding_box.color, 1, (GLfloat*)&color);
                glDrawElements(GL_LINE_STRIP, 24, GL_UNSIGNED_INT, 0);

                ++bucket.pop;
                if (bucket.pop >= bucket_end)
                    bucket.pop = bucket.pos;
            } while (bucket.pop != bucket.push);
        }
    }
}
