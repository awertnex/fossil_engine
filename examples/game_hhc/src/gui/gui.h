#ifndef HHC_GUI_H
#define HHC_GUI_H

#include "deps/fossil/common/types.h"

#include "deps/fossil/math/vector.h"
#include "deps/fossil/ui/ui_element.h"

#define UI_TINT_BUTTON_INACTIVE     0xffffffff
#define UI_TINT_BUTTON_ACTIVE       0xc3d7e1ff
#define UI_TINT_BUTTON_SELECTED     0xddf9ffff
#define UI_TINT_BUTTON_DISABLED     0x6d6d6dff
#define UI_TINT_TEXT_BUTTON_DEFAULT 0x6a6a6aff
#define UI_TINT_TEXT_BUTTON_HOVER   0x51616aff
#define UI_TINT_TEXT_BUTTON_DISABLED 0x242424ff
#define UI_TINT_TEXT_BUTTON_SHADOW  0x00000020

enum ui_element_index
{
    UI_ELEMENT_CROSSHAIR,
    UI_ELEMENT_HOTBAR,
    UI_ELEMENT_HOTBAR_SELECTED,
    UI_ELEMENT_CONTAINER_INVENTORY_SURVIVAL,
    UI_ELEMENT_FUCK,
    UI_ELEMENT_COUNT
}; /* ui_element_index */

enum menu_index
{
    MENU_NONE,
    MENU_TITLE,
    MENU_SINGLEPLAYER,
    MENU_MULTIPLAYER,
    MENU_SETTINGS,
    MENU_SETTINGS_AUDIO,
    MENU_SETTINGS_VIDEO,
    MENU_GAME_PAUSE,
    MENU_DEATH,
    MENU_COUNT
}; /* menu_index */

extern fsl_ui_element ui_element_sprite[UI_ELEMENT_COUNT];

/**
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 gui_init(v2i32 render_size);

void gui_update(v2i32 render_size);
void gui_bake(void);
void gui_free(void);

/**
 *  @brief bind resources to start drawing UI items.
 */
void gui_start_ui_items(v2i32 render_size);

/**
 *  @brief draw UI item (e.g., hotbar items, container items).
 */
void gui_draw_ui_item(u32 item_id, f32 pos_x, f32 pos_y, v2i32 render_size);

void gui_hotbar_slot_selected_bake(void);

#endif /* HHC_GUI_H */
