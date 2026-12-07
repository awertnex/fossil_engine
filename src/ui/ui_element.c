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
 *  @file ui_element.c
 *
 *  @brief initializing, setting up, drawing and attaching/detaching UI
 *  elements.
 */

#include "../common/config.h"

#include "../engine/engine_assets.h"
#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"
#include "../memory/memory.h"

#include "ui_config.h"
#include "ui_element.h"
#include "ui_internal.h"
#include "ui_types.h"

str str_element_type_name_internal[FSL_UI_ELEMENT_TYPE_COUNT][FSL_ID_CAP] =
{
    "none",
    "container",
    "rectangle",
    "sprite",
    "panel",
    "button",
    "label",
    "custom"
};

u64 ui_element_memory_size_internal[FSL_UI_ELEMENT_TYPE_COUNT] =
{
    0,
    sizeof(fsl_ui_element_container),
    sizeof(fsl_ui_element_rectangle),
    sizeof(fsl_ui_element_sprite),
    sizeof(fsl_ui_element_panel),
    sizeof(fsl_ui_element_button),
    sizeof(fsl_ui_element_label),
    sizeof(fsl_ui_element_custom)
};

/**
 *  @brief define capabilities of every element type.
 *
 *  @internal
 */
static u64 ui_element_capability_def_internal[FSL_UI_ELEMENT_TYPE_COUNT] =
{
    /* none */
    0,

    /* container */
    FSL_FLAG_UI_CAN_EXPAND_X |
        FSL_FLAG_UI_CAN_EXPAND_Y,

    /* rectangle */
    FSL_FLAG_UI_CAN_TEXTURE |
        FSL_FLAG_UI_CAN_EXPAND_X |
        FSL_FLAG_UI_CAN_EXPAND_Y |
        FSL_FLAG_UI_CAN_TINT,

    /* sprite */
    FSL_FLAG_UI_CAN_TEXTURE |
        FSL_FLAG_UI_CAN_EXPAND_X |
        FSL_FLAG_UI_CAN_EXPAND_Y |
        FSL_FLAG_UI_CAN_TINT,

    /* panel */
    FSL_FLAG_UI_CAN_TEXTURE |
        FSL_FLAG_UI_CAN_9_SLICE |
        FSL_FLAG_UI_CAN_EXPAND_X |
        FSL_FLAG_UI_CAN_EXPAND_Y |
        FSL_FLAG_UI_CAN_TINT,

    /* button */
    FSL_FLAG_UI_CAN_TEXTURE |
        FSL_FLAG_UI_CAN_9_SLICE |
        FSL_FLAG_UI_CAN_EXPAND_X |
        FSL_FLAG_UI_CAN_EXPAND_Y |
        FSL_FLAG_UI_CAN_TINT,

    /* label */
    FSL_FLAG_UI_CAN_TINT |
        FSL_FLAG_UI_CAN_TEXT,

    /* custom */
    FSL_FLAG_UI_CAN_EXPAND_X |
        FSL_FLAG_UI_CAN_EXPAND_Y |
        FSL_FLAG_UI_CAN_CUSTOM_DRAW
};

/**
 *  @brief global UI element unique ID, used in initialization of UI elements.
 *
 *  @internal
 */
static u64 element_id_curr_internal = 0;

/**
 *  @brief global UI element group ID, used in initialization of UI elements.
 *
 *  @internal
 */
static u64 element_gid_curr_internal[FSL_UI_ELEMENT_TYPE_COUNT] = {0};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @brief set default transforms for an element.
 *
 *  @internal
 */
static void ui_element_transform_defaults_set_internal(fsl_ui_transform *transform);

/**
 *  @internal
 */
static void ui_element_label_init_internal(fsl_ui_element *element);

/* ---- section: implementation --------------------------------------------- */

b8 ui_element_is_valid_internal(fsl_ui_element *element)
{
    if (!element)
    {
        LOGERROR(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_POINTER_NULL_ACTION("Validate UI Element Type"));
        return FALSE;
    }

    if (!element->hook.id || !element->hook.gid)
    {
        LOGERROR(FSL_ERR_IDENTIFIER_INVALID,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_ID_ERROR(element->hook.id, element->hook.gid));
        return FALSE;
    }

    if (element->type == FSL_UI_ELEMENT_TYPE_NONE)
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                "UI Element Not Initialized\n");
        return FALSE;
    }

    if (
            element->type < FSL_UI_ELEMENT_TYPE_NONE ||
            element->type >= FSL_UI_ELEMENT_TYPE_COUNT)
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                "UI Element Type Invalid\n");
        return FALSE;
    }

    return TRUE;
}

b8 ui_element_init_is_valid_internal(fsl_ui_element *element, fsl_ui_element_type type)
{
    if (!element)
    {
        LOGERROR(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_POINTER_NULL_ACTION("Validate UI Element Type"));
        return FALSE;
    }

    if (type == FSL_UI_ELEMENT_TYPE_NONE)
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                "UI Element Not Initialized\n");
        return FALSE;
    }

    if (
            type < FSL_UI_ELEMENT_TYPE_NONE ||
            type >= FSL_UI_ELEMENT_TYPE_COUNT)
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                "UI Element Type Invalid\n");
        return FALSE;
    }

    return TRUE;
}

static void ui_element_transform_defaults_set_internal(fsl_ui_transform *transform)
{
    transform->pos.x = 0;
    transform->pos.y = 0;
    transform->offset.x = 0;
    transform->offset.y = 0;
    transform->offset_scaled.x = 0;
    transform->offset_scaled.y = 0;

    transform->size.x = FSL_UI_WIDTH_DEFAULT;
    transform->size.y = FSL_UI_HEIGHT_DEFAULT;
    transform->size_scaled.x = 0;
    transform->size_scaled.y = 0;

    transform->scale.x = 1.0f;
    transform->scale.y = 1.0f;
    transform->align.x = -1;
    transform->align.y = -1;
}

static void ui_element_label_init_internal(fsl_ui_element *element)
{
    fsl_ui_element_label *label = (fsl_ui_element_label*)element->body.p;

    if (!label->vao_initialized)
    {
        label->vao_initialized = TRUE;

        glGenVertexArrays(1, &label->vao);
        glBindVertexArray(label->vao);

        glGenBuffers(1, &label->vbo);
        glBindBuffer(GL_ARRAY_BUFFER, label->vbo);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                sizeof(fsl_glyph_render_data), (void*)0);
        glVertexAttribDivisor(0, 1);

        glEnableVertexAttribArray(1);
        glVertexAttribIPointer(1, 1, GL_UNSIGNED_INT,
                sizeof(fsl_glyph_render_data), (void*)(2 * sizeof(f32)));
        glVertexAttribDivisor(1, 1);

        glEnableVertexAttribArray(2);
        glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT,
                sizeof(fsl_glyph_render_data), (void*)(2 * sizeof(f32) + sizeof(u32)));
        glVertexAttribDivisor(2, 1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    fsl_ui_element_text_font_set(element, &fsl_font_buf[FSL_FONT_INDEX_DEJAVU_SANS_MONO]);
    fsl_ui_element_text_font_size_set(element, FSL_FONT_SIZE_DEFAULT, 0);
    fsl_ui_element_text_shadow_set(element, TRUE,
            FSL_TEXT_OFFSET_SHADOW, FSL_TEXT_OFFSET_SHADOW, 0, 0);
    fsl_ui_element_text_shadow_tint_hex_set(element, FSL_TEXT_COLOR_SHADOW);
}

void fsl_ui_element_init_func(fsl_ui_element *element, fsl_ui_element_type type)
{
    u64 id = element_id_curr_internal;
    u64 id_cache = 0;
    u64 gid = 0;
    u64 gid_cache = 0;

    if (!ui_element_init_is_valid_internal(element, type))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Initialize UI Element"));
        return;
    }

    gid = element_gid_curr_internal[type];

    ++id;
    if (id == 0)
        ++id;
    ++gid;
    if (gid == 0)
        ++gid;

    id_cache = element->hook.id;
    gid_cache = element->hook.gid;
    element->hook.id = id;
    element->hook.gid = gid;
    element->type = type;
    element->capabilities = ui_element_capability_def_internal[type];

    if (ui_element_push_internal(element) != FSL_ERR_SUCCESS)
    {
        element->hook.id = id_cache;
        element->hook.gid = gid_cache;
        return;
    }

    element_id_curr_internal = id;
    element_gid_curr_internal[type] = gid;

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_CONTAINER:
            ui_element_transform_defaults_set_internal(&element->transform);
            break;

        case FSL_UI_ELEMENT_TYPE_RECTANGLE:
            ui_element_transform_defaults_set_internal(&element->transform);
            fsl_ui_element_uv_set(element, 0, 0,
                    ui_texture_blank_internal.size.x,
                    ui_texture_blank_internal.size.y);
            fsl_ui_element_tint_hex_set(element, 0xffffffff);
            break;

        case FSL_UI_ELEMENT_TYPE_SPRITE:
            ui_element_transform_defaults_set_internal(&element->transform);
            fsl_ui_element_tint_hex_set(element, 0xffffffff);
            break;

        case FSL_UI_ELEMENT_TYPE_PANEL:
            ui_element_transform_defaults_set_internal(&element->transform);
            fsl_ui_element_corner_size_set(element, FSL_UI_SLICE_SIZE_DEFAULT);
            fsl_ui_element_texture_set(element, &fsl_texture_buf[FSL_TEXTURE_INDEX_PANEL_INACTIVE]);
            fsl_ui_element_uv_set(element, 0, 0,
                    fsl_texture_buf[FSL_TEXTURE_INDEX_PANEL_INACTIVE].size.x,
                    fsl_texture_buf[FSL_TEXTURE_INDEX_PANEL_INACTIVE].size.y);
            fsl_ui_element_tint_hex_set(element, 0xffffffff);
            break;

        case FSL_UI_ELEMENT_TYPE_BUTTON:
            ui_element_transform_defaults_set_internal(&element->transform);
            fsl_ui_element_corner_size_set(element, FSL_UI_SLICE_SIZE_DEFAULT);
            fsl_ui_element_texture_set(element, &fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_INACTIVE]);
            fsl_ui_element_uv_set(element, 0, 0,
                    fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_INACTIVE].size.x,
                    fsl_texture_buf[FSL_TEXTURE_INDEX_BUTTON_INACTIVE].size.y);
            fsl_ui_element_tint_hex_set(element, 0xffffffff);
            break;

        case FSL_UI_ELEMENT_TYPE_LABEL:
            ui_element_transform_defaults_set_internal(&element->transform);
            ui_element_label_init_internal(element);
            fsl_ui_element_tint_hex_set(element, 0xffffffff);
            break;

        case FSL_UI_ELEMENT_TYPE_CUSTOM:
            ui_element_transform_defaults_set_internal(&element->transform);
            fsl_ui_element_uv_set(element, 0, 0, 1, 1);
            break;

        default:
            break;
    }

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            MSG_UI_ELEMENT_INIT(str_element_type_name_internal[element->type], element->hook.id, element->hook.gid));
}

void fsl_ui_element_texture_set_func(fsl_ui_element *element, fsl_texture *texture)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Texture"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TEXTURE))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Texture", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Textures"));
        return;
    }

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;
    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_SPRITE:
            ((fsl_ui_element_sprite*)element->body.p)->texture = texture;
            break;

        case FSL_UI_ELEMENT_TYPE_PANEL:
            ((fsl_ui_element_panel*)element->body.p)->texture = texture;
            break;

        case FSL_UI_ELEMENT_TYPE_BUTTON:
            ((fsl_ui_element_button*)element->body.p)->texture = texture;
            break;

        default:
            break;
    }
}

void fsl_ui_element_uv_set_func(fsl_ui_element *element,
        i32 uv_pos_x, i32 uv_pos_y, i32 uv_size_x, i32 uv_size_y)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element UV"));
        return;
    }

    if (
            element->transform.uv_pos.x == uv_pos_x &&
            element->transform.uv_pos.y == uv_pos_y &&
            element->transform.uv_size.x == uv_size_x &&
            element->transform.uv_size.y == uv_size_y)
        return;

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;

    element->transform.uv_pos.x = uv_pos_x;
    element->transform.uv_pos.y = uv_pos_y;
    element->transform.uv_size.x = uv_size_x;
    element->transform.uv_size.y = uv_size_y;
}

void fsl_ui_element_position_set_func(fsl_ui_element *element,
        i32 pos_x, i32 pos_y, i32 offset_x, i32 offset_y,
        i32 offset_scaled_x, i32 offset_scaled_y)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Position"));
        return;
    }

    if (
            element->transform.pos.x == pos_x &&
            element->transform.pos.y == pos_y &&
            element->transform.offset.x == offset_x &&
            element->transform.offset.y == offset_y &&
            element->transform.offset_scaled.x == offset_scaled_x &&
            element->transform.offset_scaled.y == offset_scaled_y)
        return;

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;

    element->transform.pos.x = pos_x;
    element->transform.pos.y = pos_y;
    element->transform.offset.x = offset_x;
    element->transform.offset.y = offset_y;
    element->transform.offset_scaled.x = offset_scaled_x;
    element->transform.offset_scaled.y = offset_scaled_y;
}

void fsl_ui_element_size_set_func(fsl_ui_element *element,
        i32 size_x, i32 size_y, i32 size_scaled_x, i32 size_scaled_y)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Size"));
        return;
    }

    if (
            element->transform.size.x == size_x &&
            element->transform.size.y == size_y &&
            element->transform.size_scaled.x == size_scaled_x &&
            element->transform.size_scaled.y == size_scaled_y)
        return;

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;

    element->transform.size.x = size_x;
    element->transform.size.y = size_y;
    element->transform.size_scaled.x = size_scaled_x;
    element->transform.size_scaled.y = size_scaled_y;

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            element->hook.flag |= FSL_FLAG_UI_DIRTY_TEXT;
            break;

        default:
            break;
    }
}

void fsl_ui_element_scale_set_func(fsl_ui_element *element,
        f32 scale_x, f32 scale_y)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Scale"));
        return;
    }

    if (
            element->transform.scale.x == scale_x &&
            element->transform.scale.y == scale_y)
        return;

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;

    element->transform.scale.x = scale_x;
    element->transform.scale.y = scale_y;

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            element->hook.flag |= FSL_FLAG_UI_DIRTY_TEXT;
            break;

        default:
            break;
    }
}

void fsl_ui_element_alignment_set_func(fsl_ui_element *element,
        i32 align_x, i32 align_y)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Alignment"));
        return;
    }

    if (
            element->transform.align.x == align_x &&
            element->transform.align.y == align_y)
        return;

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;

    element->transform.align.x = align_x;
    element->transform.align.y = align_y;

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            element->hook.flag |= FSL_FLAG_UI_DIRTY_TEXT;
            break;

        default:
            break;
    }
}

void fsl_ui_element_corner_size_set_func(fsl_ui_element *element, i32 slice_size)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Corner Size"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_9_SLICE))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Corner Size", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "9-Slice"));
        return;
    }

    element->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;
    fsl_mem_handle_cache(&element->body);

    if (slice_size <= 0)
        slice_size = FSL_UI_SLICE_SIZE_DEFAULT;

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_PANEL:
            ((fsl_ui_element_panel*)element->body.p)->quad.slice_size = slice_size;
            break;

        case FSL_UI_ELEMENT_TYPE_BUTTON:
            ((fsl_ui_element_button*)element->body.p)->quad.slice_size = slice_size;
            break;

        default:
            break;
    }
}

void fsl_ui_element_tint_set_func(fsl_ui_element *element,
        f32 tint_r, f32 tint_g, f32 tint_b, f32 tint_a)
{
    v4f32 tint = {0};

    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Tint"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TINT))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Tint", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Tint"));
        return;
    }

    tint.x = tint_r;
    tint.y = tint_g;
    tint.z = tint_b;
    tint.w = tint_a;

    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_RECTANGLE:
            ((fsl_ui_element_rectangle*)element->body.p)->tint = tint;
            break;

        case FSL_UI_ELEMENT_TYPE_SPRITE:
            ((fsl_ui_element_sprite*)element->body.p)->tint = tint;
            break;

        case FSL_UI_ELEMENT_TYPE_PANEL:
            ((fsl_ui_element_panel*)element->body.p)->tint = tint;
            break;

        case FSL_UI_ELEMENT_TYPE_BUTTON:
            ((fsl_ui_element_button*)element->body.p)->tint = tint;
            break;

        case FSL_UI_ELEMENT_TYPE_LABEL:
            element->hook.flag |= FSL_FLAG_UI_DIRTY_TEXT;
            ((fsl_ui_element_label*)element->body.p)->tint = tint;
            break;

        default:
            break;
    }
}

void fsl_ui_element_text_font_set_func(fsl_ui_element* element, fsl_font *font)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Font"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TEXT))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Font", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Text"));
        return;
    }

    element->hook.flag |=
        FSL_FLAG_UI_DIRTY_TRANSFORM |
        FSL_FLAG_UI_DIRTY_TEXT;

    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            ((fsl_ui_element_label*)element->body.p)->font = font;
            break;

        default:
            break;
    }
}

void fsl_ui_element_text_font_size_set_func(fsl_ui_element* element, i32 size,
        i32 size_scaled)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Font Size"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TEXT))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Font Size", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Text"));
        return;
    }

    element->hook.flag |=
        FSL_FLAG_UI_DIRTY_TRANSFORM |
        FSL_FLAG_UI_DIRTY_TEXT;

    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            ((fsl_ui_element_label*)element->body.p)->font_size = size;
            ((fsl_ui_element_label*)element->body.p)->font_size_scaled = size_scaled;
            break;

        default:
            break;
    }
}

void fsl_ui_element_text_shadow_set_func(fsl_ui_element* element, b8 use_shadow,
        i32 distance_x, i32 distance_y, i32 distance_scaled_x, i32 distance_scaled_y)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Text Shadow"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TEXT))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Text Shadow", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Text"));
        return;
    }

    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            ((fsl_ui_element_label*)element->body.p)->shadow.use = use_shadow;
            ((fsl_ui_element_label*)element->body.p)->shadow.distance.x = distance_x;
            ((fsl_ui_element_label*)element->body.p)->shadow.distance.y = distance_y;
            ((fsl_ui_element_label*)element->body.p)->shadow.distance_scaled.x = distance_scaled_x;
            ((fsl_ui_element_label*)element->body.p)->shadow.distance_scaled.y = distance_scaled_y;
            break;

        default:
            break;
    }
}

void fsl_ui_element_text_shadow_tint_set_func(fsl_ui_element* element,
        f32 tint_r, f32 tint_g, f32 tint_b, f32 tint_a)
{
    v4f32 tint = {0};

    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Text Shadow Tint"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TEXT))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Text Shadow Tint", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Text"));
        return;
    }

    fsl_mem_handle_cache(&element->body);

    tint.x = tint_r;
    tint.y = tint_g;
    tint.z = tint_b;
    tint.w = tint_a;

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            ((fsl_ui_element_label*)element->body.p)->shadow.tint = tint;
            break;

        default:
            break;
    }
}

i32 fsl_ui_element_text_string_set_func(fsl_ui_element* element, const str *string)
{
    i32 len = 0;

    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Text String"));
        return 0;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_TEXT))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Text String", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Text"));
        return 0;
    }

    element->hook.flag |=
        FSL_FLAG_UI_DIRTY_TRANSFORM |
        FSL_FLAG_UI_DIRTY_TEXT;

    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_LABEL:
            len = snprintf(((fsl_ui_element_label*)element->body.p)->text, FSL_UI_LABEL_TEXT_CAP,
                    "%s", string);
            break;

        default:
            break;
    }

    return len;
}

void fsl_ui_element_event_callback_set_func(fsl_ui_element *element,
        fsl_ui_event_type event_type, fsl_ui_event_func func, void *data)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Event Callback"));
        return;
    }

    element->event_func[event_type].func = func;
    element->event_func[event_type].data = data;
}

void fsl_ui_element_draw_callback_set_func(fsl_ui_element *element,
        fsl_ui_draw_func func, void *data)
{
    if (!ui_element_is_valid_internal(element))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Set UI Element Draw Callback"));
        return;
    }

    if (!(element->capabilities & FSL_FLAG_UI_CAN_CUSTOM_DRAW))
    {
        LOGERROR(FSL_ERR_TYPE_MISMATCH,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_SET_ERROR("Draw Callback", str_element_type_name_internal[element->type], element->hook.id, element->hook.gid, "Custom Draw"));
        return;
    }

    fsl_mem_handle_cache(&element->body);

    switch (element->type)
    {
        case FSL_UI_ELEMENT_TYPE_CUSTOM:
            ((fsl_ui_element_custom*)element->body.p)->draw_func.func = func;
            ((fsl_ui_element_custom*)element->body.p)->draw_func.data = data;
            break;

        default:
            break;
    }
}

void fsl_ui_element_attach_func(fsl_ui_element *parent, fsl_ui_element *child)
{
    if (!parent || !ui_element_is_valid_internal(parent))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_ERROR("Attach UI Element", "Parent Element Not Initialized"));
        return;
    }

    if (!child || !ui_element_is_valid_internal(child))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_ERROR("Attach UI Element", "Child Element Not Initialized"));
        return;
    }

    parent->hook.flag |= FSL_FLAG_UI_DIRTY_CHILDREN;
    child->hook.flag |= FSL_FLAG_UI_DIRTY_PARENT;
    child->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;
    child->parent = parent;

    fsl_mem_array_push(&parent->children, &child->hook, sizeof(fsl_ui_element_hook));

    LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
            MSG_UI_ELEMENT_ATTACH(str_element_type_name_internal[child->type], child->hook.id, child->hook.gid, str_element_type_name_internal[parent->type], parent->hook.id, parent->hook.gid));
}

void fsl_ui_element_detach_func(fsl_ui_element *child)
{
    if (!ui_element_is_valid_internal(child))
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_ERROR("Detach UI Element"));
        return;
    }

    if (child->parent)
        child->parent->hook.flag |= FSL_FLAG_UI_DIRTY_CHILDREN;

    child->hook.flag |= FSL_FLAG_UI_DIRTY_PARENT;
    child->hook.flag |= FSL_FLAG_UI_DIRTY_TRANSFORM;
    child->parent = NULL;

    LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
            MSG_UI_ELEMENT_DETACH(str_element_type_name_internal[child->type], child->hook.id, child->hook.gid, str_element_type_name_internal[child->parent->type], child->parent->hook.id, child->parent->hook.gid));
}
