/**
 *  Copyright 2026 Lily Awertnex
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 */

/**
 *  @file ui_internal.h
 *
 *  @brief UI internal definitions.
 *
 *  @internal
 */

#ifndef FSL_UI_INTERNAL_H
#define FSL_UI_INTERNAL_H

#include "../common/limits.h"
#include "../common/types.h"

#include "ui_element.h"
#include "ui_types.h"

/**
 *  @brief align text relative to accumulated width/height of text at any given
 *  point of parsing glyph metrics.
 *
 *  @param text raw text string.
 *  @param buf buffer of glyphs to adjust positions.
 *  @param i current parsing position in `text`.
 *  @param cursor current parsing position in `buf`.
 *  @param size_x accumulated text advance at time of invocation.
 *  @param size_y accumulated text height at time of invocation.
 *
 *  @internal
 */
typedef void (*ui_text_align_func)(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

enum ui_element_flag_internal
{
    FSL_FLAG_UI_INACTIVE =          (1 << 0),
    FSL_FLAG_UI_DIRTY_TRANSFORM =   (1 << 1),
    FSL_FLAG_UI_DIRTY_PARENT =      (1 << 2),
    FSL_FLAG_UI_DIRTY_CHILDREN =    (1 << 3),
    FSL_FLAG_UI_DIRTY_TEXT =        (1 << 4),
    FSL_FLAG_UI_EXPAND_X =          (1 << 5),
    FSL_FLAG_UI_EXPAND_Y =          (1 << 6)
}; /* fsl_ui_element_flag */

enum ui_element_capability_internal
{
    FSL_FLAG_UI_CAN_TEXTURE =       (1 << 0),
    FSL_FLAG_UI_CAN_9_SLICE =       (1 << 1),
    FSL_FLAG_UI_CAN_EXPAND_X =      (1 << 2),
    FSL_FLAG_UI_CAN_EXPAND_Y =      (1 << 3),
    FSL_FLAG_UI_CAN_TINT =          (1 << 4),
    FSL_FLAG_UI_CAN_TEXT =          (1 << 5),
    FSL_FLAG_UI_CAN_CUSTOM_DRAW =   (1 << 6)
}; /* ui_element_capability_internal */

/**
 *  @brief white texture used for drawing UI rectangles or any element that uses
 *  tint without requiring a texture.
 *
 *  @internal
 */
extern fsl_texture ui_texture_blank_internal;

/**
 *  @internal
 */
extern str str_element_type_name_internal[FSL_UI_ELEMENT_TYPE_COUNT][FSL_ID_CAP];

/**
 *  @internal
 */
extern u64 ui_element_memory_size_internal[FSL_UI_ELEMENT_TYPE_COUNT];

/* ---- section: signatures: ui element ------------------------------------- */

/**
 *  @brief get UI element struct size.
 *
 *  @internal
 *
 *  @return struct size, in bytes.
 */
u64 ui_element_memory_size_get_internal(fsl_ui_element_type type);

/**
 *  @brief general error-checking for element validity.
 *
 *  @internal
 *
 *  checks for out-of-range values and logs accordingly, and possibly checks
 *  other stuff.
 */
b8 ui_element_is_valid_internal(fsl_ui_element *element);

/**
 *  @brief like @ref ui_element_is_valid_internal(), but only for the UI element
 *  initialization function.
 *
 *  @internal
 */
b8 ui_element_init_is_valid_internal(fsl_ui_element *element, fsl_ui_element_type type);

/**
 *  @brief push a UI element's body onto an internal memory arena.
 *
 *  @internal
 *
 *  gives memory handle to `element->body`.
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
u32 ui_element_push_internal(fsl_ui_element *element);

/**
 *  @brief check whether an element needs baking and notify its children if so.
 *
 *  @internal
 *
 *  @return FALSE on failure.
 */
b8 ui_element_should_bake_internal(fsl_ui_element *element);

/**
 *  @brief poll event data and parse element's callbacks (e.g., button pressed).
 *
 *  @internal
 *
 *  @remark called automatically from @ref fsl_ui_element_draw().
 */
void ui_element_listen_internal(fsl_ui_element *element, v2f64 mouse_pos,
        v2f64 mouse_delta);

/**
 *  @brief apply element transforms to `element->transform.baked`.
 *
 *  @internal
 *
 *  @remark called automatically from @ref fsl_ui_element_bake().
 */
void ui_element_transform_apply_internal(fsl_ui_element *element);

/**
 *  @brief apply element transforms to `element->transform.baked`, but for
 *  text-based elements.
 *
 *  @internal
 *
 *  @param text_dimensions outer bounding box of text contents.
 *
 *  @remark called automatically from @ref fsl_ui_element_bake().
 */
void ui_element_transform_apply_text_internal(fsl_ui_element *element,
        v2i32 text_dimensions);

/**
 *  @brief convert glyph metrics from 'em' to normalized coordinates based on
 *  scale.
 *
 *  @internal
 */
void ui_glyph_metrics_bake_internal(const fsl_glyph *src, fsl_glyph_baked *dst,
        u64 count, f32 scale_x, f32 scale_y);

/**
 *  @brief bake nothing, placeholder for non-bake-able element types.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_none_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a container.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_container_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a rectangle.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_rectangle_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a sprite.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_sprite_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a 9-slice panel.
 *
 *  @internal
 */
void ui_element_panel_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a button.
 *
 *  @internal
 */
void ui_element_button_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a label.
 *
 *  @internal
 */
void ui_element_label_bake_func(fsl_ui_element *element);

/**
 *  @brief bake a custom drawable.
 *
 *  @internal
 */
void ui_element_custom_bake_func(fsl_ui_element *element);

/**
 *  @brief make a 1-slice quad.
 *
 *  @internal
 *
 *  makes a render-ready quad from an element's baked transform.
 */
void ui_element_quad_1_slice_make_internal(fsl_ui_element *element,
        fsl_ui_quad_1_slice *quad, v2i32 texture_size);

/**
 *  @brief make a 9-slice quad.
 *
 *  @internal
 *
 *  makes 9 render-ready quads from an element's baked transform for 9-slice
 *  rendering.
 */
void ui_element_quad_9_slice_make_internal(fsl_ui_element *element,
        fsl_ui_quad_9_slice *quad, v2i32 texture_size);

/**
 *  @brief draw nothing, placeholder for non-drawable element types.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_none_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a container.
 *
 *  @internal
 *
 *  only draws attached children.
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_container_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a rectangle.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_rectangle_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a sprite.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_sprite_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a 9-slice panel.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_panel_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a button.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_button_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a label.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_label_draw_func(fsl_ui_element *element);

/**
 *  @brief draw a custom UI element.
 *
 *  @internal
 *
 *  @note called indirectly via a function pointer array.
 */
void ui_element_custom_draw_func(fsl_ui_element *element);

/* ---- section: signatures: ui event --------------------------------------- */

/**
 *  @internal
 */
void ui_event_init_internal(void);

#endif /* FSL_UI_INTERNAL_H */
