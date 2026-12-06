#ifndef HHC_GUI_MENUS_H
#define HHC_GUI_MENUS_H

#include "deps/fossil/ui/ui_event.h"

#include "gui_menu_types.h"

/* ---- section: definitions: menu capability flags ------------------------- */

/**
 *  menu can show cursor when opened.
 */
#define FLAG_MENU_USE_CURSOR        (1 << 0)

/**
 *  menu can pause game when opened.
 */
#define FLAG_MENU_CAN_PAUSE         (1 << 1)

/**
 *  menu can stop mouse from moving player camera when opened.
 */
#define FLAG_MENU_USE_PLAYER_CAMERA (1 << 2)

/* ---- section: signatures ------------------------------------------------- */

void gui_menus_init(void);
void gui_menus_bake(void);

void ui_button_init(fsl_ui_element *element, fsl_ui_element *parent,
        fsl_ui_event_func click_func, b8 is_functional);

void ui_button_update(fsl_ui_element *element, i32 pos_x, i32 pos_y,
        i32 size_x, i32 size_y, i32 align_x, i32 align_y);

void ui_button_label_init(fsl_ui_element *element, fsl_ui_element *button,
        const str *string, i32 align_x, i32 align_y);

void ui_button_label_update(fsl_ui_element *element);

void gui_cursor_enable(void);
void gui_cursor_disable(void);
void gui_cursor_center(void);

void gui_menu_title_update(void);
void gui_menu_settings_update(void);
void gui_menu_pause_update(void);

void gui_menus_draw(void);
void gui_menu_settings_draw(void);
void gui_menu_pause_draw(void);

/* ---- section: signatures: menu state ------------------------------------- */

/**
 *  @brief get ID of currently open menu.
 *
 *  @return ID of currently open menu, 0 if none open.
 */
hhc_menu_id gui_menu_id_get(void);

/**
 *  @brief send a menu go-back request.
 *
 *  if menu open, it will go back one level or close if it's the only menu open,
 *  if there's no menu open, pause menu will open.
 */
void gui_request_menu_back(void);

/**
 *  @brief process a menu go-back request.
 *
 *  @remark send request using function @ref gui_request_menu_back().
 */
void gui_menu_back_request_respond(void);

/**
 *  @brief send a menu open request.
 *
 *  @remark passing @ref MENU_ID_NONE pauses the game.
 */
void gui_request_menu_open(hhc_menu_id menu_index);

/**
 *  @brief process a menu open request.
 *
 *  @remark send request using function @ref gui_request_menu_open().
 */
void gui_menu_open_request_respond(void);

/**
 *  @brief print the internal menu stack to `stdout`.
 */
void gui_menu_stack_print(void);

#endif /* HHC_GUI_MENUS_H */
