#include "deps/fossil/common/types.h"

#include "deps/fossil/assets/asset_types.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/memory/memory.h"

#include "deps/fossil/external/glad/gl.h"

#include "../../chunking/chunking.h"
#include "../../chunking/chunking_internal.h"
#include "../../settings/settings.h"

#include "../../h/common.h"
#include "../../h/assets.h"
#include "../../h/diagnostics.h"
#include "../../h/main.h"

#include "chunking_debug_tools.h"
#include "chunking_debug_tools_internal.h"

/* ---- section: declarations ----------------------------------------------- */

fsl_mem_arena memory_arena_chunk_debug_internal = {0};
v4u8 chunk_debug_color[CHUNK_DEBUG_COLOR_COUNT] = {0};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @internal
 */
static void chunk_debug_color_set_internal(u32 index, u32 debug_color);

/* ---- section: implementation --------------------------------------------- */

static void chunk_debug_color_set_internal(u32 index, u32 debug_color)
{
    chunk_debug_color[index].x = (debug_color >> 0x18) & 0xff;
    chunk_debug_color[index].y = (debug_color >> 0x10) & 0xff;
    chunk_debug_color[index].z = (debug_color >> 0x08) & 0xff;
    chunk_debug_color[index].w = (debug_color >> 0x00) & 0xff;
}

u32 chunk_debug_tools_init(fsl_len chunk_count)
{
    if (fsl_mem_arena_init(&memory_arena_chunk_debug_internal,
                "chunk_debug_tools_init().memory_arena_chunk_debug_internal") != FSL_ERR_SUCCESS)
        return *GAME_ERR;

    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_NONE, 0);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_LOADING, CHUNK_DEBUG_COLOR_LOADING);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_GENERATING_BASE_TERRAIN, CHUNK_DEBUG_COLOR_GENERATING);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_MESHING, CHUNK_DEBUG_COLOR_MESHING);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_LIGHTING, CHUNK_DEBUG_COLOR_LIGHTING);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_AO, CHUNK_DEBUG_COLOR_AO);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_FINISHING, CHUNK_DEBUG_COLOR_FINISHING);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE, CHUNK_DEBUG_COLOR_DONE);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE_NON_VISIBLE, CHUNK_DEBUG_COLOR_DONE_NON_VISIBLE);
    chunk_debug_color_set_internal(CHUNK_DEBUG_COLOR_INDEX_DONE_AIR, CHUNK_DEBUG_COLOR_DONE_AIR);

    if (chunk_gizmo_init_internal(chunk_count) != FSL_ERR_SUCCESS)
        goto cleanup;

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    chunk_debug_tools_free();
    return *GAME_ERR;
}

void chunk_debug_tools_free(void)
{
    chunk_gizmo_free_internal();
    fsl_mem_arena_free(&memory_arena_chunk_debug_internal,
            "chunk_debug_tools_free().memory_arena_chunk_debug_internal");
}

void chunk_debug_chunk_scheduler_visualizer_draw(const fsl_camera *camera)
{
    u32 i = 0;
    hhc_chunk *chunk = NULL;
    hhc_chunk_bucket bucket = {0};
    u32 bucket_end = 0;
    u32 distance = 0;
    f32 distance_normalized = 0.0f;
    v4f32 color = {0};

    distance = chunk_sphere_radius_get_internal(settings.render_distance);

    glBindVertexArray(hhc_mesh_buf[MESH_CUBE_OF_HAPPINESS].vao);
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
