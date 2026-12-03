#ifndef HHC_CHUNKING_H
#define HHC_CHUNKING_H

#include "deps/fossil/common/types.h"

#include "deps/fossil/math/vector.h"

#include "../h/assets.h"
#include "../h/common.h"
#include "../h/raycast.h"

#include "chunk_work.h"

#define VOXEL_FACES_MAX 6

#define CHUNK_DIAMETER  16
#define CHUNK_LAYER     (CHUNK_DIAMETER * CHUNK_DIAMETER)
#define CHUNK_VOLUME    (CHUNK_LAYER * CHUNK_DIAMETER)
#define CHUNK_QUADS_MAX (((CHUNK_VOLUME) / 2) * VOXEL_FACES_MAX)

#define CHUNK_REGION_DIAMETER   32
#define CHUNK_REGION_LAYER      (CHUNK_REGION_DIAMETER * CHUNK_REGION_DIAMETER)
#define CHUNK_REGION_VOLUME     (CHUNK_REGION_LAYER * CHUNK_REGION_DIAMETER)

#define WORLD_RADIUS            2048
#define WORLD_RADIUS_VERTICAL   64

#define WORLD_DIAMETER          (WORLD_RADIUS * 2)
#define WORLD_DIAMETER_VERTICAL (WORLD_RADIUS_VERTICAL * 2)
#define WORLD_CHUNKS_MAX        (WORLD_DIAMETER * WORLD_DIAMETER * WORLD_DIAMETER_VERTICAL)

/**
 *  @brief a margin of chunks before any world edge.
 */
#define WORLD_MARGIN            SET_RENDER_DISTANCE_MAX

#define CHUNK_BUF_RADIUS_MAX    SET_RENDER_DISTANCE_MAX
#define CHUNK_BUF_DIAMETER_MAX  (CHUNK_BUF_RADIUS_MAX * 2 + 1)
#define CHUNK_BUF_LAYER_MAX     (CHUNK_BUF_DIAMETER_MAX * CHUNK_BUF_DIAMETER_MAX)
#define CHUNK_BUF_VOLUME_MAX    (CHUNK_BUF_LAYER_MAX * CHUNK_BUF_DIAMETER_MAX)

/* ---- section: block mask ------------------------------------------------- */

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000000 00001111] 00; */
#define MASK_QUAD_POS           0x000000000000000f

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000000 00000111] 00; */
#define MASK_QUAD_ID            0x0000000000000007

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000011 11111111] 00; */
#define MASK_QUAD_TEXTURE_ID    0x00000000000003ff

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00111111 11111111] 00; */
#define MASK_BLOCK_DATA         0x0000000000003fff

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000011 11111111] 00; */
#define MASK_BLOCK_ID           0x00000000000003ff

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000000 00001111] 00; */
#define MASK_BLOCK_STATE        0x000000000000000f

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000000 00111111] 00; */
#define MASK_BLOCK_FACES        0x000000000000003f

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000000 00001111] 00; */
#define MASK_BLOCK_LIGHT        0x000000000000000f

/*  63 [00000000 00000000 00000000 00000000] 32;
 *  31 [00000000 00000000 00000000 11110000] 00; */
#define MASK_BLOCK_AO           0x00000000000000f0

typedef struct hhc_chunk        hhc_chunk;
typedef struct hhc_chunk_mesh   hhc_chunk_mesh;
typedef struct hhc_chunk_order  hhc_chunk_order;
typedef struct hhc_chunk_table  hhc_chunk_table;
typedef struct hhc_chunk_draw   hhc_chunk_draw;

enum quad_shift
{
    SHIFT_QUAD_X =              0,
    SHIFT_QUAD_Y =              4,
    SHIFT_QUAD_Z =              8,
    SHIFT_QUAD_ID =             12,

    SHIFT_QUAD_DATA =           15,
    SHIFT_QUAD_TEXTURE_ID =     15,
    SHIFT_QUAD_STATE =          27,

    SHIFT_QUAD_LIGHT =          0,
    SHIFT_QUAD_AO =             4
}; /* quad_shift */

enum block_shift
{
    SHIFT_BLOCK_DATA =          0,
    SHIFT_BLOCK_ID =            0,
    SHIFT_BLOCK_STATE =         12
}; /* block_shift */

typedef u16 hhc_chunk_flag;
enum chunk_flag
{
    FLAG_CHUNK_LOADED =     (1 << 0),
    FLAG_CHUNK_IMPORTED =   (1 << 1),
    FLAG_CHUNK_DIRTY_GENERATE = (1 << 2),
    FLAG_CHUNK_DIRTY_MESH = (1 << 3),
    FLAG_CHUNK_QUEUED =     (1 << 4),
    FLAG_CHUNK_NON_AIR =    (1 << 5),
    FLAG_CHUNK_GENERATED =  (1 << 6),
    FLAG_CHUNK_VISIBLE =    (1 << 7),

    /**
     *  @brief chunk marking for @ref chunk_tab shifting logic.
     */
    FLAG_CHUNK_EDGE =       (1 << 8)

}; /* chunk_flag */

typedef u8 hhc_chunk_status;
enum chunk_status
{
    STATUS_CHUNK_IDLE,
    STATUS_CHUNK_LOADING,
    STATUS_CHUNK_GENERATING_BASE_TERRAIN,
    STATUS_CHUNK_MESHING,
    STATUS_CHUNK_LIGHTING,
    STATUS_CHUNK_AO,
    STATUS_CHUNK_FINISHING,
    STATUS_CHUNK_DONE,
    STATUS_CHUNK_DONE_NON_VISIBLE,
    STATUS_CHUNK_DONE_AIR,
    STATUS_CHUNK_COUNT
}; /* chunk_status */

struct hhc_chunk
{
    hhc_chunk_flag flag; /* enum: @ref chunk_flag */
    hhc_chunk_status status; /* enum: @ref chunk_status */
    v3i16 pos_world; /* world position, in chunk-space (for rendering) */
    v3i16 pos_wrap; /* canonical position, in chunk-space (for serialization) */

    /**
     *  @brief chunk's unique id derived from its canonical position.
     *
     * format:
     * (pos_wrap.x & 0xffff) << 0x00 |
     * (pos_wrap.y & 0xffff) << 0x10 |
     * (pos_wrap.z & 0xffff) << 0x20.
     */
    u64 id;

    i8 debug_color_bias; /* format: 0xrr */

    /**
     *  @brief block iterator for per-chunk generation progress.
     */
    u32 cursor;

    /**
     *  @brief chunk's own index in @ref chunk_table.p (Chunk-Tab Index).
     */
    u32 cti;

    /**
     *  @brief chunk's priority index (Chunk Priority Index), it's chunk's
     *  distance away from center index of @ref chunk_table.p.
     */
    u32 cpi;

    /**
     *  @brief managed by a @ref hhc_chunk_draw, if needed.
     */
    hhc_chunk_mesh *mesh;

    u16 block[CHUNK_DIAMETER][CHUNK_DIAMETER][CHUNK_DIAMETER];

    /**
     *  @brief cost of work done on generating, meshing, importing and/or exporting
     *  this chunk.
     *
     *  @remark only assigned by chunk scheduler @ref chunk_sched.
     */
    hhc_chunk_receipt receipt;

}; /* hhc_chunk */

struct hhc_chunk_mesh
{
    b8 initialized;
    GLuint vao;

    /**
     *  @brief buffer of block faces compiled from RAM buffer data to VRAM
     *  format.
     *
     *  stride: sizeof(u32).
     *
     *  data packing format:
     *      pos_z[4-bit]: quad's voxel Z position within chunk.
     *      pos_y[4-bit]: quad's voxel Y position within chunk.
     *      pos_x[4-bit]: quad's voxel X position within chunk.
     *      face_id[3-bit]: face id. (e.g., 0 = positive X face, etc..)
     *      texture_id[10-bit]: quad's texture index.
     *      block_state[3-bit]: quad's block state.
     *      ao[4-bit]: baked ambient occlusion weights, 1-bit per quad corner.
     */
    GLuint quad_buf;

    /**
     *  @brief buffer of quad lighting data.
     *
     *  stride: sizeof(u8).
     *
     *  data packing format:
     *      light[5-bit]: quad's light value.
     */
    GLuint light_buf;

    u32 buf_len; /* length of both buffers */

    hhc_chunk *chunk; /* chunk the mesh is a member of */
}; /* hhc_chunk_mesh */

/**
 *  @brief chunk pointer look-up table that points to @ref chunk_buffer.p addresses.
 *
 *  @ref chunk_buffer.p addresses ordered by their positions in 3d space relative to player position.
 */
struct hhc_chunk_table
{
    fsl_mem_handle handle;
    hhc_chunk **p; /* cached pointer from `handle` */

    /**
     *  @brief player-relative `p` access.
     */
    u32 index;

    hhc_chunk_receipt_printed receipt_center; /* receipt info of center-most chunk */
}; /* hhc_chunk_table */

/**
 *  @brief chunk pointer pointer look-up table that points to @ref chunk_table.p addresses.
 *
 *  @ref chunk_table.p addresses ordered by distance from @ref chunk_tab center in ascending order.
 */
struct hhc_chunk_order
{
    fsl_mem_handle handle_p;
    fsl_mem_handle handle_inv;
    u32 *p; /* cached pointer from `handle_p` */

    /**
     *  @brief inverse of @ref chunk_order.p, to translate @ref chunk_tab.p indices
     *  to @ref chunk_order.p indices.
     *
     *  @remark cached pointer from `handle_inv`.
     */
    u32 *inv;

    /**
     *  @brief look-up table to reduce redundant checking of untouched indices of @ref chunk_tab
     *  and @ref chunk_order.
     *
     *  1-based indexing, so to use render-distance as an index.
     *
     *  the sphere of chunks around @ref chunk_tab center are the only chunks that ever
     *  get processed, and since @ref chunk_order is a look-up that orders @ref chunk_tab
     *  addresses by their distance from that table's center, it becomes easy to iterate
     *  from @ref chunk_order.p[0] to @ref chunk_order.p[chunk_order.len[render_distance]]
     *  (or @ref chunk_order.chunks_max) and get exactly that sphere.
     *
     *  @remark index 0 of this array is always 0 since render distance of 0 is not
     *  possible (it is possible, but goofy).
     *
     *  @remark read-only, initialized internally in @ref chunking_init().
     */
    u32 len[SET_RENDER_DISTANCE_MAX + 1];

    /**
     *  @brief max number of chunks for current render distance setting,
     *  cached from `len`.
     *
     *  @remark read-only, initialized internally in @ref chunking_init() and
     *  updated in @ref setting_render_distance_set().
     */
    u32 chunks_max;

}; /* hhc_chunk_order */

/**
 *  @brief buffer of drawable chunks.
 *
 *  @ref chunk_order is traversed backwards, visible chunks are pushed to this
 *  buffer so further chunks can be drawn first.
 *
 *  @remark updated on a fixed time-step.
 */
struct hhc_chunk_draw
{
    fsl_len count;          /* number of chunks listed */
    u32 offset;             /* offset of draw into @ref chunk_order.p */
    u32 cursor;             /* dirty chunk scanner */
    fsl_mem_handle handle;
    hhc_chunk_mesh *p;      /* cached pointer from `handle` */
    fsl_len len;            /* number of members in `p` */
}; /* hhc_chunk_draw */

#define GET_BLOCK_ID(block) \
    (block & MASK_BLOCK_ID)

#define SET_BLOCK_ID(block, id) \
    (block = (block & ~MASK_BLOCK_ID) | (id & MASK_BLOCK_ID))

#define SET_BLOCK_FACES(block, faces) \
    (block = (block & ~MASK_BLOCK_FACES) | (faces & MASK_BLOCK_FACES))

#define GET_BLOCK_LIGHT(block) \
    (block & MASK_BLOCK_LIGHT_VAL)

#define SET_BLOCK_LIGHT(block, val) \
    (block = (block & ~MASK_BLOCK_LIGHT_VAL) | (val & MASK_BLOCK_LIGHT_VAL))

#define COPY_BLOCK_LIGHT(src, dst) \
    (src = (src & ~MASK_BLOCK_LIGHT_VAL) | (dst & MASK_BLOCK_LIGHT_VAL))

#define SET_BLOCK_AO(block, val) \
    (block = (block & ~MASK_BLOCK_LIGHT_AO) | ((val << SHIFT_BLOCK_LIGHT_AO) & MASK_BLOCK_LIGHT_AO))

/* ---- section: declarations ----------------------------------------------- */

extern hhc_chunk_table chunk_tab;
extern hhc_chunk_order chunk_order;
extern hhc_chunk_draw chunk_draw;

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @brief initialize chunking resources.
 *
 *  - allocate @ref chunk_arena and push @ref chunk_buf, @ref chunk_tab,
 *    @ref chunk_order and @ref chunk_sched onto it.
 *  - load necessary look-ups from disk if found and build them if not.
 *
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 chunking_init(v3i32 *player_chunk_delta);

/**
 *  @update everything about chunks during gameplay.
 *
 *  1. load dirty chunks into @ref chunk_sched based on their distance from
       the player.
 *
 *  2. if @ref core.flag.chunk_buf_dirty, shift @ref chunk_tab to compensate for
 *     player crossing a chunk boundary.
 *
 *  3. check if player has crossed multiple axes and shift for each one.
 *
 *  4. find empty chunk slots in @ref chunk_tab within @ref settings.render_distance distance,
 *     push chunks onto @ref chunk_buf and return the address to the respective
 *     index to @ref chunk_tab.
 *
 *  5. un-dirty @ref core.flag.chunk_buf_dirty when done.
 */
void chunking_update(v3i32 player_chunk, v3i32 *player_chunk_delta, block_hit hit);

void chunking_free(void);

/**
 *  @brief draw all world chunks to a framebuffer of choice.
 */
void chunk_draw_render(void);

/**
 *  @brief get chunk relative to position.
 *
 *  @remark this function breaks at render-distance of 1.
 *
 *  @return chunk at index if `x`, `y` and `z` are within chunk bounds and
 *  return the correct neighboring chunk otherwise.
 */
hhc_chunk *chunk_resolved_get(u32 index, i32 x, i32 y, i32 z);

/**
 *  @brief get index of chunk in @ref chunk_tab by world coordinates relative to chunk position.
 *
 *  @param chunk_pos chunk position in world coordinates.
 *  @param pos block position in world coordinates.
 *
 *  @return index into global array @ref chunk_tab.
 *  @return @ref settings.chunk_tab_center if index out of bounds.
 */
u32 chunk_index_get(v3i32 chunk_pos, v3i64 pos);

/**
 *  @brief get block relative to chunk.
 *
 *  @return block address in chunk if `x`, `y` and `z` are within chunk bounds and
 *  return the correct block in the neighboring chunk otherwise.
 */
u16 *block_resolved_get(hhc_chunk *chunk, i32 x, i32 y, i32 z);

/**
 *  @brief get first block pointed at by start point towards end point.
 *
 *  @param origin entity's origin point, used to get entity's current chunk.
 */
block_hit block_hit_get(v3f64 origin, f64 start_x, f64 start_y, f64 start_z,
        f64 end_x, f64 end_y, f64 end_z, f64 distance_max);

/**
 *  @param index index into global array @ref chunk_tab.
 *  @param normal face direction to place block onto.
 */
void block_place(block_hit hit, enum block_id block_id);

void block_break(block_hit hit);

#endif /* HHC_CHUNKING_H */
