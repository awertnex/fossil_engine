#include "deps/fossil/ui/ui_element.h"
#include "deps/fossil/ui/ui_event.h"

#include "gui.h"
#include "gui_callbacks.h"

void ui_button_enter_func(fsl_ui_event event, void *data)
{
    (void)data;
    fsl_ui_element_tint_hex_set(event.caller, UI_TINT_BUTTON_ACTIVE);
}

void ui_button_leave_func(fsl_ui_event event, void *data)
{
    (void)data;
    fsl_ui_element_tint_hex_set(event.caller, UI_TINT_BUTTON_INACTIVE);
}

void ui_button_click_func(fsl_ui_event event, void *data)
{
    (void)data;
    fsl_ui_element_tint_hex_set(event.caller, UI_TINT_BUTTON_SELECTED);
}

void ui_button_hold_func(fsl_ui_event event, void *data)
{
    (void)data;
    fsl_ui_element_tint_hex_set(event.caller, UI_TINT_BUTTON_SELECTED);
}

void ui_button_release_func(fsl_ui_event event, void *data)
{
    ui_button_enter_func(event, data);
}
