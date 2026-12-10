#include "deps/fossil/common/config.h"
#include "deps/fossil/assets/assets.h"
#include "deps/fossil/engine/engine_assets.h"
#include "deps/fossil/logger/logger.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/string/string.h"
#include "deps/fossil/ui/ui.h"

#include "../../settings/settings.h"

#include "../../h/assets.h"
#include "../../h/main.h"

#include "super_debugger.h"
#include "super_debugger_callbacks.h"

static str str_sdb_button_text_internal[UI_ELEMENT_SDB_BUTTON_COUNT][FSL_ID_CAP] =
{
    "Toggle Logger\r",
    "Toggle Trans blocks\r",
    "Toggle Bounding Boxes\r",
    "Toggle Chunk Bounds\r",
    "Toggle Chunk Gizmo\r",
    "Toggle Chunk Scheduler Visualizer\r",
    "Toggle MSAA\r",
    "Toggle SSAO\r",
    "Cycle Chunk Renderer\r"
};

fsl_ui_element ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_COUNT] = {0};
fsl_ui_element ui_element_sdb_button[UI_ELEMENT_SDB_BUTTON_COUNT] = {0};

static i32 logger_scroll_pos = 0;

void super_debugger_init(v2i32 render_size)
{
    u32 i = 0;

    /* element: panel: config */
    fsl_ui_element_init(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            FSL_UI_ELEMENT_TYPE_PANEL);
    fsl_ui_element_position_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            0, 0, SET_MARGIN, SET_MARGIN, 0, 0);
    fsl_ui_element_event_callback_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            FSL_UI_EVENT_TYPE_ENTER, super_debugger_panel_enter_func, NULL);
    fsl_ui_element_event_callback_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            FSL_UI_EVENT_TYPE_LEAVE, super_debugger_panel_leave_func, NULL);

    /* element: panel: logger */
    fsl_ui_element_init(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER],
            FSL_UI_ELEMENT_TYPE_PANEL);
    fsl_ui_element_event_callback_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER],
            FSL_UI_EVENT_TYPE_ENTER, super_debugger_panel_enter_func, NULL);
    fsl_ui_element_event_callback_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER],
            FSL_UI_EVENT_TYPE_LEAVE, super_debugger_panel_leave_func, NULL);

    for (i = 0; i < UI_ELEMENT_SDB_PANEL_COUNT; ++i)
        fsl_ui_element_bake(&ui_element_sdb_panel[i]);

    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_LOGGER],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_logger);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_TRANS_BLOCKS],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_trans_blocks);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_BOUNDING_BOXES],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_bounding_boxes);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_CHUNK_BOUNDS],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_chunk_bounds);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_CHUNK_GIZMO],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_chunk_gizmo);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_CHUNK_SCHEDULER_VISUALIZER],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_chunk_scheduler_visualizer);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_ANTI_ALIASING],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_anti_aliasing);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_TOGGLE_SCREEN_SPACE_AMBIENT_OCCLUSION],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_toggle_screen_space_ambient_occlusion);
    super_debugger_button_init(&ui_element_sdb_button[UI_ELEMENT_SDB_CYCLE_CHUNK_RENDERER],
            &ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            super_debugger_button_click_func_cycle_chunk_renderer);

    super_debugger_update(render_size);
    super_debugger_bake();
}

void super_debugger_button_init_func(fsl_ui_element *button, fsl_ui_element *parent,
        fsl_ui_event_func click_func)
{
    fsl_ui_element_init(button, FSL_UI_ELEMENT_TYPE_BUTTON);
    fsl_ui_element_texture_set(button, &fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_ACTIVE]);
    fsl_ui_element_size_set(button, 0, 0, 32, 16);
    fsl_ui_element_event_callback_set(button, FSL_UI_EVENT_TYPE_ENTER,
            super_debugger_button_enter_func, NULL);
    fsl_ui_element_event_callback_set(button, FSL_UI_EVENT_TYPE_LEAVE,
            super_debugger_button_leave_func, NULL);
    fsl_ui_element_event_callback_set(button, FSL_UI_EVENT_TYPE_CLICK, click_func, NULL);
    fsl_ui_element_event_callback_set(button, FSL_UI_EVENT_TYPE_RELEASE,
            super_debugger_button_release_func, NULL);

    if (parent)
        fsl_ui_element_attach(parent, button);

    fsl_ui_element_bake(button);
}

void super_debugger_button_update_func(fsl_ui_element *button, i32 row)
{
    i32 pos_x = button->parent ? button->parent->transform.baked.size.x : 0;

    fsl_ui_element_position_set(button, pos_x, 0, 0, 0, -SET_MARGIN, SET_MARGIN);
    fsl_ui_element_alignment_set(button, 1, -(row * SDB_BUTTON_SPACING) - 1);
}

void super_debugger_update(v2i32 render_size)
{
    i32 i = 0;

    /* element: panel: config */
    super_debugger_panel_config_height_set(core.debug.logger);
    fsl_ui_element_alignment_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG], -1, -1);

    /* element: panel: logger */
    fsl_ui_element_position_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER],
            0, render_size.y, SET_MARGIN, -SET_MARGIN, 0, 0);
    fsl_ui_element_size_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER],
            render_size.x - SET_MARGIN * 2, 400, 0, 0);
    fsl_ui_element_alignment_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER], -1, 1);

    for (i = 0; i < UI_ELEMENT_SDB_BUTTON_COUNT; ++i)
        super_debugger_button_update(&ui_element_sdb_button[i], i);

    if (settings.flag.gui_scale_dirty)
        super_debugger_bake();
}

void super_debugger_bake(void)
{
    u32 i = 0;

    for (i = 0; i < UI_ELEMENT_SDB_PANEL_COUNT; ++i)
    {
        fsl_ui_element_scale_set(&ui_element_sdb_panel[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_bake(&ui_element_sdb_panel[i]);
    }

    for (i = 0; i < UI_ELEMENT_SDB_BUTTON_COUNT; ++i)
    {
        fsl_ui_element_scale_set(&ui_element_sdb_button[i],
                settings.gui_scale, settings.gui_scale);
        fsl_ui_element_bake(&ui_element_sdb_button[i]);
    }
}

void super_debugger_draw(v2i32 render_size)
{
    b8 setting_is_active[UI_ELEMENT_SDB_BUTTON_COUNT] = {0};
    u32 color_setting_on = COLOR_TEXT_ENABLED;
    i32 logger_panel_height =
        ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER].transform.baked.size.y - SET_MARGIN * settings.gui_scale;
    fsl_log_entry *log_entry = NULL;
    u32 index = 0;
    i32 i = 0;

    setting_is_active[UI_ELEMENT_SDB_TOGGLE_LOGGER] = core.debug.logger;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_TRANS_BLOCKS] = core.debug.trans_blocks;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_BOUNDING_BOXES] = core.debug.bounding_boxes;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_CHUNK_BOUNDS] = core.debug.chunk_bounds;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_CHUNK_GIZMO] = core.debug.chunk_gizmo;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_CHUNK_SCHEDULER_VISUALIZER] =
        core.debug.chunk_scheduler_visualizer;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_ANTI_ALIASING] = settings.anti_aliasing;
    setting_is_active[UI_ELEMENT_SDB_TOGGLE_SCREEN_SPACE_AMBIENT_OCCLUSION] =
        settings.screen_space_ambient_occlusion;
    setting_is_active[UI_ELEMENT_SDB_CYCLE_CHUNK_RENDERER] = FALSE;

    if (!core.flag.super_debug)
        return;

    super_debugger_update(render_size);

    fsl_ui_start(TRUE);

    /* ---- configs panel --------------------------------------------------- */

    fsl_ui_element_draw(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG]);

    for (i = 0; i < UI_ELEMENT_SDB_BUTTON_COUNT; ++i)
        fsl_ui_element_draw(&ui_element_sdb_button[i]);

    fsl_text_start(hhc_font_buf[FONT_MONO], settings.font_size, 0, FALSE);

    for (i = 0; i < UI_ELEMENT_SDB_BUTTON_COUNT; ++i)
    {
        fsl_text_push(str_sdb_button_text_internal[i],
                ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG].transform.baked.pos.x + SET_MARGIN * settings.gui_scale,
                ui_element_sdb_button[i].transform.baked.pos.y +
                ui_element_sdb_button[i].transform.baked.size.y / 2.0f,
                0, FSL_TEXT_ALIGN_CENTER, 0,
                setting_is_active[i] ? color_setting_on : COLOR_TEXT_DEFAULT);
        fsl_text_render(TRUE, FSL_TEXT_COLOR_SHADOW);
    }

    /* ---- logger panel ---------------------------------------------------- */

    if (core.debug.logger)
    {
        fsl_ui_start(FALSE);

        fsl_ui_element_draw(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER]);
        fsl_text_start(hhc_font_buf[FONT_MONO_BOLD], settings.font_size, 0, FALSE);

        log_entry = fsl_log_core.buf.p;
        for (i = logger_panel_height / settings.font_size; i > 0; --i)
        {
            index = fsl_mod_i32(fsl_log_core.cursor - i - logger_scroll_pos, FSL_LOGGER_HISTORY_MAX);
            fsl_text_push(fsl_stringf("%s\n", log_entry[index].message),
                    SET_MARGIN * 2, render_size.y - SET_MARGIN * 2,
                    0, 0, render_size.x - SET_MARGIN * 4,
                    log_entry[index].color);

            if ((i32)fsl_text_height_get() + SET_MARGIN * 2 >= logger_panel_height)
                break;
        }

        /* this "useless" function call aligns all the pushed strings correctly once
         * at the end of the loop, do not touch it. */
        fsl_text_push("", 0, 0, 0, FSL_TEXT_ALIGN_BOTTOM, 0, 0);
        fsl_text_render(TRUE, FSL_TEXT_COLOR_SHADOW);
    }

    fsl_fbo_blit(0);
    fsl_ui_stop();
}

void super_debugger_panel_config_height_set(b8 logger_panel_is_visible)
{
    i32 height = render->size.y - SET_MARGIN * 2;

    if (logger_panel_is_visible)
    {
        height -=
            ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_LOGGER].transform.baked.size.y +
            SET_MARGIN;
        height = fsl_clamp_i32(height,
                ((fsl_ui_element_panel*)ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG].body.p)->quad.slice_size * 4,
                render->size.y);
    }

    fsl_ui_element_size_set(&ui_element_sdb_panel[UI_ELEMENT_SDB_PANEL_CONFIG],
            470, height, 0, 0);
}

void super_debugger_logger_scroll(i32 delta)
{
    logger_scroll_pos =
        fsl_clamp_i32(logger_scroll_pos + delta * SET_CONSOLE_SCROLL_SPEED, 0, fsl_log_core.cursor);
}
