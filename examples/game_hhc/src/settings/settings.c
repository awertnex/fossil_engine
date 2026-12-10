#include "deps/fossil/common/diagnostics.h"
#include "deps/fossil/common/config.h"

#include "deps/fossil/file_io/file_io.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/memory/memory.h"

#include "../h/common.h"
#include "../h/container.h"
#include "../h/diagnostics.h"
#include "../h/player.h"

#include "settings.h"

#include <stdio.h>
#include <string.h>

#define SETTINGS_FILE_SIZE_MAX (8 * 1024)

hhc_settings settings = {0};

u32 settings_init(void)
{
    str tokens[4][24] =
    {
        "mouse_sensitivity",
        "field_of_view",
        "render_distance",
        "target_fps",
    };
    str *file_contents_out = NULL;
    str *file_contents_in = NULL;

    if (fsl_mem_alloc((void*)&file_contents_out, SETTINGS_FILE_SIZE_MAX,
                "settings_init().file_contents_out") != FSL_ERR_SUCCESS)
        return *GAME_ERR;

    if (fsl_dir_is_exists(GAME_DIR_NAME_CONFIG, TRUE) != FSL_ERR_SUCCESS)
        goto cleanup;

    snprintf(file_contents_out, SETTINGS_FILE_SIZE_MAX,
            "%s = %d\n"
            "%s = %d\n"
            "%s = %d\n"
            "%s = %d\n",
            tokens[0], SET_MOUSE_SENSITIVITY_DEFAULT,
            tokens[1], SET_FOV_DEFAULT,
            tokens[2], SET_RENDER_DISTANCE_DEFAULT,
            tokens[3], FSL_TARGET_FPS_DEFAULT);

    if (fsl_file_is_exists(GAME_DIR_NAME_CONFIG GAME_FILE_NAME_SETTINGS, FALSE) != FSL_ERR_SUCCESS)
    {
        fsl_file_write(GAME_DIR_NAME_CONFIG GAME_FILE_NAME_SETTINGS,
                strlen(file_contents_out),
                file_contents_out, TRUE, TRUE);
    }

    fsl_file_contents_get(GAME_DIR_NAME_CONFIG GAME_FILE_NAME_SETTINGS,
            (void*)&file_contents_in, TRUE);
    if (*GAME_ERR != FSL_ERR_SUCCESS)
        goto cleanup;

    settings.lerp_speed = SET_LERP_SPEED_DEFAULT;

    settings_render_distance_set(0);
    settings.frame_budget = CHUNK_WORK_BUDGET_DEFAULT;
    settings.reach_distance = PLAYER_REACH_DISTANCE_MAX;
    settings_mouse_sensitivity_set(0);
    settings.font_size = 20.0f;
    settings.target_fps = 0;
    settings.fov = SET_FOV_DEFAULT;
    settings.anti_aliasing = FALSE;
    settings.line_width = 1.0f;
    settings_gui_scale_set(SET_GUI_SCALE_DEFAULT);

    fsl_mem_free((void*)&file_contents_out, SETTINGS_FILE_SIZE_MAX,
            "settings_init().file_contents_out");
    if (file_contents_in)
        fsl_mem_free((void*)&file_contents_in, strlen(file_contents_in),
                "settings_init().file_contents_in");

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;

cleanup:

    fsl_mem_free((void*)&file_contents_out, SETTINGS_FILE_SIZE_MAX,
            "settings_init().file_contents_out");
    if (file_contents_in)
        fsl_mem_free((void*)&file_contents_in, strlen(file_contents_in),
                "settings_init().file_contents_in");
    return *GAME_ERR;
}

void settings_update(void)
{
    settings.flag.render_distance_dirty = FALSE;
    settings.flag.gui_scale_dirty = FALSE;
}

void settings_gui_scale_set(u32 scale)
{
    settings.flag.gui_scale_dirty = TRUE;

    if (scale == 0.0f)
        scale = SET_GUI_SCALE_DEFAULT;

    settings.gui_scale = scale;
}

void settings_gui_scale_advance(void)
{
    f32 scale = settings.gui_scale;

    if (scale == SET_GUI_SCALE_0)
        scale = SET_GUI_SCALE_1;
    else if (scale == SET_GUI_SCALE_1)
        scale = SET_GUI_SCALE_2;
    else if (scale == SET_GUI_SCALE_2)
        scale = SET_GUI_SCALE_3;
    else if (scale == SET_GUI_SCALE_3)
        scale = SET_GUI_SCALE_4;
    else if (scale == SET_GUI_SCALE_4)
        scale = SET_GUI_SCALE_0;

    settings_gui_scale_set(scale);
}

void settings_render_distance_set(u32 distance)
{
    u32 radius = 0;
    u32 diameter = 0;
    u32 layer = 0;
    u32 volume = 0;

    settings.flag.render_distance_dirty = TRUE;

    if (distance == 0)
        distance = SET_RENDER_DISTANCE_DEFAULT;

    radius = fsl_clamp_u32(distance, SET_RENDER_DISTANCE_MIN, SET_RENDER_DISTANCE_MAX);
    diameter = radius * 2 + 1;
    layer = diameter * diameter;
    volume = layer * diameter;

    settings.render_distance = radius;
    settings.chunk_buf_radius = radius;
    settings.chunk_buf_diameter = diameter;
    settings.chunk_buf_layer = layer;
    settings.chunk_buf_volume = volume;
    settings.chunk_tab_center = radius + radius * diameter + radius * layer;
}

void settings_mouse_sensitivity_set(u32 sensitivity)
{
    if (sensitivity == 0)
        sensitivity = SET_MOUSE_SENSITIVITY_DEFAULT;

    settings.mouse_sensitivity = (f32)fsl_clamp_u32(sensitivity,
            SET_MOUSE_SENSITIVITY_MIN, SET_MOUSE_SENSITIVITY_MAX) * SET_MOUSE_SENSITIVITY_RATE;
}

void settings_hotbar_slot_selected_set(u32 slot)
{
    settings.hotbar_slot_selected = slot;
}

void settings_hotbar_slot_selected_advance(i32 delta)
{
    i32 index = settings.hotbar_slot_selected + delta;

    if (index >= CONTAINER_HOTBAR_SLOTS_MAX)
        index = 0;
    else if (index < 0)
        index = CONTAINER_HOTBAR_SLOTS_MAX - 1;

    settings_hotbar_slot_selected_set(index);
}
