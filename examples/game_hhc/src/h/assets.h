#ifndef HHC_ASSETS_H
#define HHC_ASSETS_H

#include "deps/fossil/common/types.h"

#include "deps/fossil/assets/asset_types.h"
#include "deps/fossil/assets/mesh/mesh.h"
#include "deps/fossil/memory/memory_types.h"
#include "deps/fossil/physics/physics_types.h"
#include "deps/fossil/shaders/shader_types.h"

#include "common.h"

/* ---- section: definitions ------------------------------------------------ */

#define FRICTION_BLOCK_SLIPPERY 0.02
#define FRICTION_BLOCK_WET      0.1
#define FRICTION_BLOCK_HARD     0.6

enum shader_index
{
    SHADER_SKYBOX,
    SHADER_GIZMO_AXIS,
    SHADER_GIZMO_CHUNK,
    SHADER_POST_PROCESSING,
    SHADER_VOXEL,
    SHADER_SCREEN_SPACE_AMBIENT_OCCLUSION,
    SHADER_BOUNDING_BOX,
    SHADER_COUNT
}; /* shader_index */

enum texture_index
{
    TEXTURE_SKYBOX_VAL,
    TEXTURE_SKYBOX_HORIZON,
    TEXTURE_SKYBOX_STARS,
    TEXTURE_SUN,
    TEXTURE_MOON,
    TEXTURE_BUTTON,
    TEXTURE_CROSSHAIR,
    TEXTURE_HOTBAR,
    TEXTURE_CONTAINER_INVENTORY_SURVIVAL,
    TEXTURE_COUNT
}; /* texture_index */

enum texture_block_index
{
    TEXTURE_BLOCK_GRASS_SIDE,
    TEXTURE_BLOCK_GRASS_TOP,
    TEXTURE_BLOCK_DIRT,
    TEXTURE_BLOCK_DIRTUP,
    TEXTURE_BLOCK_STONE,
    TEXTURE_BLOCK_SAND,
    TEXTURE_BLOCK_GLASS,
    TEXTURE_BLOCK_WOOD_BIRCH_LOG_SIDE,
    TEXTURE_BLOCK_WOOD_BIRCH_LOG_TOP,
    TEXTURE_BLOCK_WOOD_BIRCH_PLANKS,
    TEXTURE_BLOCK_WOOD_CHERRY_LOG_SIDE,
    TEXTURE_BLOCK_WOOD_CHERRY_LOG_TOP,
    TEXTURE_BLOCK_WOOD_CHERRY_PLANKS,
    TEXTURE_BLOCK_WOOD_OAK_LOG_SIDE,
    TEXTURE_BLOCK_WOOD_OAK_LOG_TOP,
    TEXTURE_BLOCK_WOOD_OAK_PLANKS,
    TEXTURE_BLOCK_BLOOD,
    TEXTURE_BLOCK_COUNT
}; /* texture_block_index */

typedef struct hhc_g_buffer
{
    fsl_asset asset;
    GLuint fbo;
    GLuint color_buf_pos;
    GLuint color_buf_normal;
    GLuint color_buf_albedo_specular;
    GLuint rbo;
} hhc_g_buffer;

enum block_id
{
    BLOCK_NONE,
    BLOCK_GRASS,
    BLOCK_DIRT,
    BLOCK_DIRTUP,
    BLOCK_STONE,
    BLOCK_SAND,
    BLOCK_GLASS,
    BLOCK_WOOD_BIRCH_LOG,
    BLOCK_WOOD_BIRCH_PLANKS,
    BLOCK_WOOD_CHERRY_LOG,
    BLOCK_WOOD_CHERRY_PLANKS,
    BLOCK_WOOD_OAK_LOG,
    BLOCK_WOOD_OAK_PLANKS,
    BLOCK_BLOOD,
    BLOCK_COUNT
}; /* block_id */

enum block_state
{
    BLOCK_STATE_SOLID = 1
}; /* block_state */

typedef struct hhc_block
{
    fsl_asset asset;
    u32 texture_index[6]; /* px, nx, py, ny, pz, nz */
    enum block_state state;
    fsl_physics_material physics_material;
} hhc_block;

/* ---- section: declarations ----------------------------------------------- */

/**
 *  @brief global memory arena, manages all asset data for the game.
 *
 *  @internal
 *
 *  initialized once in @ref assets_init().
 */
extern fsl_mem_arena memory_arena_assets_internal;

extern fsl_fbo *hhc_fbo_buf;
extern fsl_texture *hhc_texture_buf;
extern fsl_mesh *hhc_mesh_buf;
extern fsl_shader_program *hhc_shader_buf;
extern fsl_font *hhc_font_buf[FONT_COUNT];
extern hhc_block *hhc_block_buf;
extern hhc_g_buffer g_buf;

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 assets_init(void);

void assets_free(void);

/**
 *  @brief initialize a rendering G-buffer.
 *
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 g_buffer_init(hhc_g_buffer *buf, i32 size_x, i32 size_y);

void g_buffer_free(hhc_g_buffer *buf);

/**
 *  @brief print an array of random vec3 values in range [-1, 1] in GLSL syntax
 *  to stdout.
 *
 *  @param count number of kernel samples to generate, 0 for default count.
 */
void ssao_kernel_samples_generate(u32 count);

/**
 *  @param index index into @ref block_textures.
 *
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 block_texture_init(u32 index, const fsl_name *name, const fsl_name_id *name_id, const fsl_file *file);

/**
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
void blocks_init(void);

#endif /* HHC_ASSETS_H */
