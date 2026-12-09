#ifndef HHC_SETTINGS_H
#define HHC_SETTINGS_H

#include "deps/fossil/common/types.h"

#include "../chunking/chunk_work.h"

typedef struct hhc_setting_handle_header
{
    u32 id; /* setting unique ID */
    u64 gen; /* generational index */
} hhc_setting_handle_header;

typedef struct hhc_setting_handle
{
    hhc_setting_handle_header header;
    str name[FSL_ID_CAP];

    struct /* flag */
    {
        b8 initialized; /* ID and data given */
        b8 dirty;       /* setting has changed */
        b8 applied;     /* change request confirmed */
    } flag;

    void *data;     /* address of setting value */
} hhc_setting_handle;

typedef struct hhc_settings
{
    struct /* flag */
    {
        b8 render_distance_dirty;
        b8 gui_scale_dirty;
    } flag;

    /* ---- internal -------------------------------------------------------- */

    b8 vsync;
    u32 fps;
    f32 lerp_speed;
    u32 chunk_buf_radius;
    u32 chunk_buf_diameter;
    u32 chunk_buf_layer;
    u32 chunk_buf_volume;
    u32 chunk_tab_center;
    chunk_work_budget frame_budget;

    u32 hotbar_slot_selected; /* player selected hotbar slot */
    f64 reach_distance; /* player reach (arm length) */

    /* ---- controls -------------------------------------------------------- */

    f32 mouse_sensitivity;

    /* ---- video ----------------------------------------------------------- */

    f32 gui_scale;
    f32 font_size;
    u64 target_fps; /* in nanoseconds */

    /* ---- graphics -------------------------------------------------------- */

    f32 fov;
    u32 render_distance;
    b8 anti_aliasing;
    b8 screen_space_ambient_occlusion;
    f32 line_width; /* width of line geometry. (e.g., bounding boxes) */
} hhc_settings;

extern hhc_settings settings;

/**
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 settings_init(void);

/**
 *  @brief update settings flags.
 *
 *  @remark place at the end of a render loop so everything can consume the flag
 *  before it's turned off.
 */
void settings_update(void);

void settings_gui_scale_set(u32 scale);
void settings_gui_scale_advance(void);
void settings_render_distance_set(u32 distance);
void settings_mouse_sensitivity_set(u32 sensitivity);
void settings_hotbar_slot_selected_set(u32 slot);
void settings_hotbar_slot_selected_advance(i32 delta);

#endif /* HHC_SETTINGS_H */
