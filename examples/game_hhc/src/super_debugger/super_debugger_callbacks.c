#include "deps/fossil/engine/engine_assets.h"
#include "deps/fossil/logger/logger.h"
#include "deps/fossil/memory/memory.h"
#include "deps/fossil/ui/ui_element.h"
#include "deps/fossil/ui/ui_event.h"

#include "../settings/settings.h"

#include "../h/main.h"

#include "super_debugger.h"
#include "super_debugger_callbacks.h"

void super_debugger_panel_enter_func(fsl_ui_event event, void *data)
{
    fsl_texture *fsl_texture_p = fsl_mem_handle_get(fsl_texture_buf);
    (void)data;
    fsl_ui_element_texture_set(event.caller, &fsl_texture_p[FSL_TEXTURE_INDEX_PANEL_ACTIVE]);
}

void super_debugger_panel_leave_func(fsl_ui_event event, void *data)
{
    fsl_texture *fsl_texture_p = fsl_mem_handle_get(fsl_texture_buf);
    (void)data;
    fsl_ui_element_texture_set(event.caller, &fsl_texture_p[FSL_TEXTURE_INDEX_PANEL_INACTIVE]);
}

void super_debugger_panel_hold_func(fsl_ui_event event, void *data)
{
    (void)data;
    fsl_ui_element_position_set(event.caller,
            (i32)(event.mouse_pos.x - event.mouse_click_pos_diff.x),
            (i32)(event.mouse_pos.y - event.mouse_click_pos_diff.y),
            0, 0, 0, 0);
    super_debugger_update(render->size);
}

void super_debugger_button_enter_func(fsl_ui_event event, void *data)
{
    fsl_texture *fsl_texture_p = fsl_mem_handle_get(fsl_texture_buf);
    (void)data;
    fsl_ui_element_texture_set(event.caller, &fsl_texture_p[FSL_TEXTURE_INDEX_BUTTON_SELECTED]);
}

void super_debugger_button_leave_func(fsl_ui_event event, void *data)
{
    fsl_texture *fsl_texture_p = fsl_mem_handle_get(fsl_texture_buf);
    (void)data;
    fsl_ui_element_texture_set(event.caller, &fsl_texture_p[FSL_TEXTURE_INDEX_BUTTON_ACTIVE]);
}

void super_debugger_button_click_func(fsl_ui_event event, void *data)
{
    fsl_texture *fsl_texture_p = fsl_mem_handle_get(fsl_texture_buf);
    (void)data;
    fsl_ui_element_texture_set(event.caller, &fsl_texture_p[FSL_TEXTURE_INDEX_BUTTON_PRESSED]);
}

void super_debugger_button_hold_func(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);
}

void super_debugger_button_release_func(fsl_ui_event event, void *data)
{
    super_debugger_button_enter_func(event, data);
}

void super_debugger_button_click_func_toggle_logger(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    core.debug.logger ^= 1;

    super_debugger_panel_config_height_set(core.debug.logger);

    if (core.debug.logger)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Logger Panel On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Logger Panel Off\n");
}

void super_debugger_button_click_func_toggle_trans_blocks(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    core.debug.trans_blocks ^= 1;

    if (core.debug.trans_blocks)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Transparent Blocks On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Transparent Blocks Off\n");
}

void super_debugger_button_click_func_toggle_bounding_boxes(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    core.debug.bounding_boxes ^= 1;

    if (core.debug.bounding_boxes)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Bounding Boxes On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Bounding Boxes Off\n");
}

void super_debugger_button_click_func_toggle_chunk_bounds(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    core.debug.chunk_bounds ^= 1;

    if (core.debug.chunk_bounds)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Boundaries On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Boundaries Off\n");
}

void super_debugger_button_click_func_toggle_chunk_gizmo(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    core.debug.chunk_gizmo ^= 1;

    if (core.debug.chunk_gizmo)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Gizmo On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Gizmo Off\n");
}

void super_debugger_button_click_func_toggle_chunk_scheduler_visualizer(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    core.debug.chunk_scheduler_visualizer ^= 1;

    if (core.debug.chunk_scheduler_visualizer)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Scheduler Visualizer On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Chunk Scheduler Visualizer Off\n");
}

void super_debugger_button_click_func_toggle_anti_aliasing(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    settings.anti_aliasing ^= 1;

    if (settings.anti_aliasing)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Multi-Sample Anti-Aliasing On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Multi-Sample Anti-Aliasing Off\n");
}

void super_debugger_button_click_func_toggle_screen_space_ambient_occlusion(fsl_ui_event event, void *data)
{
    super_debugger_button_click_func(event, data);

    settings.screen_space_ambient_occlusion ^= 1;

    if (settings.screen_space_ambient_occlusion)
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Screen-Space Ambient Occlusion On\n");
    else
        LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Screen-Space Ambient Occlusion Off\n");
}
