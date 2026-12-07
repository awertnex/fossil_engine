#ifndef HHC_GUI_CALLBACKS_H
#define HHC_GUI_CALLBACKS_H

#include "deps/fossil/ui/ui_event.h"

void ui_panel_enter_func(fsl_ui_event event, void *data);
void ui_panel_leave_func(fsl_ui_event event, void *data);
void ui_button_enter_func(fsl_ui_event event, void *data);
void ui_button_leave_func(fsl_ui_event event, void *data);
void ui_button_click_func(fsl_ui_event event, void *data);
void ui_button_hold_func(fsl_ui_event event, void *data);
void ui_button_release_func(fsl_ui_event event, void *data);

void ui_button_click_func_menu_title_singleplayer(fsl_ui_event event, void *data);
void ui_button_click_func_menu_title_multiplayer(fsl_ui_event event, void *data);
void ui_button_click_func_menu_title_quit(fsl_ui_event event, void *data);
void ui_button_click_func_menu_settings(fsl_ui_event event, void *data);
void ui_button_click_func_menu_settings_vsync(fsl_ui_event event, void *data);
void ui_button_click_func_menu_settings_gui_scale(fsl_ui_event event, void *data);
void ui_button_click_func_menu_settings_cancel(fsl_ui_event event, void *data);
void ui_button_click_func_menu_pause_resume(fsl_ui_event event, void *data);
void ui_button_click_func_menu_pause_quit_to_title(fsl_ui_event event, void *data);

#endif /* HHC_GUI_CALLBACKS_H */
