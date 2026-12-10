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
 *  @file ui.c
 *
 *  @brief initializing UI module and drawing things on screen.
 */

#include "../common/common.h"
#include "../common/config.h"
#include "../common/diagnostics.h"
#include "../common/limits.h"
#include "../common/types.h"

#include "../assets/assets.h"
#include "../assets/assets_internal.h"
#include "../assets/asset_types.h"
#include "../engine/engine.h"
#include "../engine/engine_assets.h"
#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"
#include "../memory/memory.h"
#include "../math/vector.h"
#include "../shaders/shader_types.h"

#include "ui.h"
#include "ui_internal.h"
#include "ui_types.h"

#include <string.h>

/* ---- section: declarations ----------------------------------------------- */

static struct text_core
{
    v2i32 render_size; /* render size cached */
    fsl_font *font;
    fsl_glyph_baked glyph[FSL_GLYPH_MAX];
    f32 font_size;
    f32 line_height_total;
    f32 advance;
    v2f32 text_scale;

    /**
     *  @brief iterator for `buf`, resets at @ref fsl_text_start() and
     *  @ref fsl_text_render().
     */
    GLuint cursor;

    /**
     *  @brief glyph buffer, raw glyph data.
     *
     *  stores render data of a text batch.
     */
    fsl_glyph_render_data *buf;

    u64 buf_len;
    GLuint vao;
    GLuint vertex_data_unit_quad;
    GLuint vbo_text_data;
    b8 vao_initialized;
} text_core = {0};

static struct ui_core
{
    GLuint vao;
    GLuint vertex_data_curr_quad;
    b8 vao_initialized;

    /**
     *  @brief buffers for each UI element type.
     */
    fsl_mem_arena element_buf[FSL_UI_ELEMENT_TYPE_COUNT];

    struct /* uniform */
    {
        struct /* text */
        {
            GLint font_size;
            GLint draw_shadow;
            GLint shadow_color;
            GLint shadow_offset;
        } text;

        struct /* ui */
        {
            GLint tint;
        } ui;

    } uniform;

} ui_core = {0};

fsl_texture ui_texture_blank_internal = {0};

/**
 *  @internal
 */
static void (*ui_element_bake_func_internal[FSL_UI_ELEMENT_TYPE_COUNT])(
        fsl_ui_element *element) =
{
    ui_element_none_bake_func,
    ui_element_container_bake_func,
    ui_element_rectangle_bake_func,
    ui_element_sprite_bake_func,
    ui_element_panel_bake_func,
    ui_element_button_bake_func,
    ui_element_label_bake_func,
    ui_element_custom_bake_func
};

/**
 *  @internal
 */
static void (*ui_element_draw_func_internal[FSL_UI_ELEMENT_TYPE_COUNT])(
        fsl_ui_element *element) =
{
    ui_element_none_draw_func,
    ui_element_container_draw_func, /* TODO: make function `ui_element_container_draw_func()` */
    ui_element_rectangle_draw_func,
    ui_element_sprite_draw_func,
    ui_element_panel_draw_func,
    ui_element_button_draw_func,
    ui_element_label_draw_func,
    ui_element_custom_draw_func
};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @brief init text rendering settings. (and engine default fonts at
 *  @ref fsl_font_buf)
 *
 *  @internal
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
static u32 ui_text_init_internal(void);

/**
 *  @internal
 */
static void ui_text_align_x_none_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

/**
 *  @internal
 */
static void ui_text_align_x_center_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

/**
 *  @internal
 */
static void ui_text_align_x_right_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

/**
 *  @internal
 */
static void ui_text_align_y_none_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

/**
 *  @internal
 */
static void ui_text_align_y_center_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

/**
 *  @internal
 */
static void ui_text_align_y_bottom_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y);

/* ---- section: implementation: text --------------------------------------- */

static u32 ui_text_init_internal(void)
{
    if (fsl_mem_map((void*)&text_core.buf, FSL_STRING_MAX * sizeof(fsl_glyph_render_data),
                "ui_text_init_internal().text_core.buf") != FSL_ERR_SUCCESS)
        goto cleanup;

    text_core.buf_len = FSL_STRING_MAX;

    if (!text_core.vao_initialized)
    {
        glGenVertexArrays(1, &text_core.vao);
        glBindVertexArray(text_core.vao);

        /* ---- text data --------------------------------------------------- */

        glGenBuffers(1, &text_core.vbo_text_data);
        glBindBuffer(GL_ARRAY_BUFFER, text_core.vbo_text_data);
        glBufferData(GL_ARRAY_BUFFER, text_core.buf_len * sizeof(fsl_glyph_render_data),
                NULL, GL_DYNAMIC_DRAW);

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

    ui_core.uniform.text.font_size =
        glGetUniformLocation(fsl_shader_buf[FSL_SHADER_INDEX_TEXT].asset.id, "font_size");
    ui_core.uniform.text.draw_shadow =
        glGetUniformLocation(fsl_shader_buf[FSL_SHADER_INDEX_TEXT].asset.id, "draw_shadow");
    ui_core.uniform.text.shadow_color =
        glGetUniformLocation(fsl_shader_buf[FSL_SHADER_INDEX_TEXT].asset.id, "shadow_color");
    ui_core.uniform.text.shadow_offset =
        glGetUniformLocation(fsl_shader_buf[FSL_SHADER_INDEX_TEXT].asset.id, "shadow_offset");

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;

cleanup:

    fsl_ui_free();
    LOGFATAL(FSL_ERR_TEXT_INIT_FAIL,
            FSL_FLAG_LOG_NO_VERBOSE,
            MSG_ACTION_FATAL("Initialize Text"));
    return fsl_err;
}

void fsl_text_start(fsl_font *font, f32 size, u64 length, b8 clear)
{
    f32 scale = 0.0f;

    fsl_fbo_bind();

    if (!length)
        length = FSL_STRING_MAX;
    else if (length > text_core.buf_len)
    {
        if (fsl_mem_remap((void*)&text_core.buf,
                    text_core.buf_len * sizeof(fsl_glyph_render_data),
                    length * sizeof(fsl_glyph_render_data),
                    "fsl_text_start().text_core.buf") != FSL_ERR_SUCCESS)
            goto cleanup;

        text_core.buf_len = length;

        glBindBuffer(GL_ARRAY_BUFFER, text_core.vbo_text_data);
        glBufferData(GL_ARRAY_BUFFER, text_core.buf_len * sizeof(fsl_glyph_render_data),
                NULL, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    if (text_core.font == NULL || font->asset.id != text_core.font->asset.id ||
            text_core.font_size != size ||
            text_core.render_size.x != render_internal.size.x ||
            text_core.render_size.y != render_internal.size.y)
    {
        text_core.render_size = render_internal.size;
        text_core.font = font;
        text_core.font_size = size;
        text_core.line_height_total = 0.0f;
        text_core.advance = 0.0f;
        text_core.cursor = 0;

        scale = size / font->fheight;
        text_core.text_scale.x = scale * render_internal.ndc_scale.x;
        text_core.text_scale.y = scale * render_internal.ndc_scale.y;

        ui_glyph_metrics_bake_internal(text_core.font->glyph, text_core.glyph,
                FSL_GLYPH_MAX, text_core.text_scale.x, text_core.text_scale.y);
    }

    glUseProgram(fsl_shader_buf[FSL_SHADER_INDEX_TEXT].asset.id);
    glUniform2f(ui_core.uniform.text.font_size,
            text_core.font_size * render_internal.ndc_scale.x,
            text_core.font_size * render_internal.ndc_scale.y);

    glBindTexture(GL_TEXTURE_2D, text_core.font->asset.id);
    glDisable(GL_DEPTH_TEST);
    if (clear)
        glClear(GL_COLOR_BUFFER_BIT);
    return;

cleanup:

    LOGERROR(fsl_err,
            FSL_FLAG_LOG_NO_VERBOSE,
            MSG_ACTION_ERROR("Start Text"));
}

void fsl_text_push(const str *text, f32 pos_x, f32 pos_y, i8 align_x, i8 align_y,
        i32 window_x, u32 color)
{
    u64 len = 0, i = 0;
    i32 indent_alignment = 0;
    f32 descent = 0.0f, line_height = 0.0f;
    fsl_glyph_baked *g = NULL;
    f32 window_x_f = (f32)window_x * render_internal.ndc_scale.x;
    ui_text_align_func align_x_func = ui_text_align_x_none_func;
    ui_text_align_func align_y_func = ui_text_align_y_none_func;

    if (!text_core.buf)
    {
        LOGERROR(FSL_ERR_BUFFER_EMPTY,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_ERROR("Push Text", "`text_core.buf` `NULL`"));
        return;
    }

    len = strlen(text);
    if (len >= FSL_STRING_MAX)
    {
        LOGERROR(FSL_ERR_STRING_TOO_LONG,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_ERROR("Push Text", "Text Too Long"));
        return;
    }

    if (text_core.cursor + len >= text_core.buf_len)
    {
        if (
                fsl_mem_remap((void*)&text_core.buf,
                    text_core.buf_len * sizeof(fsl_glyph_render_data),
                    (text_core.buf_len + FSL_STRING_MAX) * sizeof(fsl_glyph_render_data),
                    "fsl_text_push().text_core.buf") != FSL_ERR_SUCCESS)
        {
            LOGERROR(fsl_err,
                    FSL_FLAG_LOG_NO_VERBOSE,
                    MSG_ACTION_REASON_ERROR("Push Text", "`fsl_mem_remap()` Failed"));
            return;
        }

        text_core.buf_len += FSL_STRING_MAX;

        glBindBuffer(GL_ARRAY_BUFFER, text_core.vbo_text_data);
        glBufferData(GL_ARRAY_BUFFER, text_core.buf_len * sizeof(fsl_glyph_render_data),
                NULL, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    if (align_x == FSL_TEXT_ALIGN_CENTER)
        align_x_func = ui_text_align_x_center_func;
    else if (align_x == FSL_TEXT_ALIGN_RIGHT)
        align_x_func = ui_text_align_x_right_func;

    if (align_y == FSL_TEXT_ALIGN_CENTER)
        align_y_func = ui_text_align_y_center_func;
    else if (align_y == FSL_TEXT_ALIGN_BOTTOM)
        align_y_func = ui_text_align_y_bottom_func;

    pos_x *= render_internal.ndc_scale.x;
    pos_y *= render_internal.ndc_scale.y;
    pos_y += text_core.font->scale.y * text_core.text_scale.y;

    descent = text_core.font->descent * text_core.text_scale.y;
    line_height = text_core.font->line_height * text_core.text_scale.y;
    for (i = 0; i < len; ++i)
    {
        g = &text_core.glyph[(u64)text[i]];

        if (text[i] == '\n')
        {
            align_x_func(text, text_core.buf, (i64)i, text_core.cursor,
                    text_core.advance, 0.0f);
            text_core.line_height_total += line_height;
            text_core.advance = 0.0f;
            continue;
        }
        else if (text[i] == '\r')
        {
            align_x_func(text, text_core.buf, (i64)i, text_core.cursor,
                    text_core.advance, 0.0f);
            text_core.advance = 0.0f;
            continue;
        }
        else if (text[i] == '\t')
        {
            indent_alignment = FSL_TEXT_TAB_SIZE - (i % FSL_TEXT_TAB_SIZE);
            text_core.advance += text_core.glyph[' '].advance * (f32)indent_alignment;
            continue;
        }

        if (window_x && text_core.advance + g->advance >= window_x_f)
        {
            align_x_func(text, text_core.buf, (i64)i, text_core.cursor,
                    text_core.advance, 0.0f);

            text_core.advance = 0.0f;
            text_core.line_height_total += line_height;
        }

        text_core.buf[text_core.cursor].pos.x =
            pos_x + text_core.advance + g->bearing.x;
        text_core.buf[text_core.cursor].pos.y =
            -pos_y - descent - text_core.line_height_total + g->bearing.y;
        text_core.buf[text_core.cursor].char_index = (u32)text[i];
        text_core.buf[text_core.cursor].color = color;

        ++text_core.cursor;
        text_core.advance += g->advance;
    }

    if (text_core.line_height_total == 0.0f)
        text_core.line_height_total = line_height;

    align_y_func(NULL, text_core.buf, 0, text_core.cursor, 0.0f, text_core.line_height_total);
}

void fsl_text_render(b8 shadow, u32 shadow_color)
{
    if (!text_core.buf)
    {
        LOGERROR(FSL_ERR_BUFFER_EMPTY,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_ERROR("Render Text", "`text_core.buf` `NULL`"));
        return;
    }

    glBindBuffer(GL_ARRAY_BUFFER, text_core.vbo_text_data);
    glBufferSubData(GL_ARRAY_BUFFER, 0, text_core.cursor * sizeof(fsl_glyph_render_data),
            text_core.buf);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(text_core.vao);

    if (shadow)
    {
        glUniform1i(ui_core.uniform.text.draw_shadow, TRUE);
        glUniform4f(ui_core.uniform.text.shadow_color,
                (f32)((shadow_color >> 0x18) & 0xff) / 0xff,
                (f32)((shadow_color >> 0x10) & 0xff) / 0xff,
                (f32)((shadow_color >> 0x08) & 0xff) / 0xff,
                (f32)((shadow_color >> 0x00) & 0xff) / 0xff);
        glUniform2f(ui_core.uniform.text.shadow_offset,
                FSL_TEXT_OFFSET_SHADOW * render_internal.ndc_scale.x,
                FSL_TEXT_OFFSET_SHADOW * render_internal.ndc_scale.y);
        glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, text_core.cursor);
    }

    glUniform1i(ui_core.uniform.text.draw_shadow, FALSE);
    glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, text_core.cursor);

    text_core.cursor = 0;
    text_core.line_height_total = 0;
    text_core.advance = 0.0f;
}

f32 fsl_text_height_get(void)
{
    return text_core.line_height_total * text_core.text_scale.y;
}

static void ui_text_align_x_none_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y)
{
    (void)text;
    (void)buf;
    (void)i;
    (void)cursor;
    (void)size_x;
    (void)size_y;
}

static void ui_text_align_x_center_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y)
{
    i64 j = 1;
    (void)size_y;
    size_x *= 0.5f;
    for (; i - j >= 0 && text[i - j] != '\n' && text[i - j] != '\r'; ++j)
        buf[cursor - j].pos.x -= size_x;
}

static void ui_text_align_x_right_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y)
{
    i64 j = 1;
    (void)size_y;
    for (; i - j >= 0 && text[i - j] != '\n' && text[i - j] != '\r'; ++j)
        buf[cursor - j].pos.x -= size_x;
}

static void ui_text_align_y_none_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y)
{
    (void)text;
    (void)buf;
    (void)i;
    (void)cursor;
    (void)size_x;
    (void)size_y;
}

static void ui_text_align_y_center_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y)
{
    (void)text;
    (void)size_x;
    size_y *= 0.5f;
    for (i = 0; i < cursor; ++i)
        buf[i].pos.y += size_y;
}

static void ui_text_align_y_bottom_func(const str *text, fsl_glyph_render_data *buf,
        i64 i, i64 cursor, f32 size_x, f32 size_y)
{
    (void)text;
    (void)size_x;
    for (i = 0; i < cursor; ++i)
        buf[i].pos.y += size_y;
}

/* ---- section: implementation: ui ----------------------------------------- */

u32 fsl_ui_init(void)
{
    u32 i = 0;
    u8 ui_texture_blank_buf[FSL_TEXTURE_WIDTH_MIN * FSL_TEXTURE_HEIGHT_MIN * FSL_COLOR_CHANNELS_RGBA] = {0};

    memset(ui_texture_blank_buf, 0xff,
            FSL_TEXTURE_WIDTH_MIN * FSL_TEXTURE_HEIGHT_MIN * FSL_COLOR_CHANNELS_RGBA);

    if (ui_text_init_internal() != FSL_ERR_SUCCESS)
        return fsl_err;

    ui_event_init_internal();

    if (!ui_core.vao_initialized)
    {
        glGenVertexArrays(1, &ui_core.vao);
        glBindVertexArray(ui_core.vao);

        glGenBuffers(1, &ui_core.vertex_data_curr_quad);
        glBindBuffer(GL_ARRAY_BUFFER, ui_core.vertex_data_curr_quad);
        glBufferData(GL_ARRAY_BUFFER, 8 * sizeof(GLfloat),
                NULL, GL_DYNAMIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                8 * sizeof(GLfloat), (void*)0);
        glVertexAttribDivisor(0, 1);

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                8 * sizeof(GLfloat), (void*)(2 * sizeof(GLfloat)));
        glVertexAttribDivisor(1, 1);

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                8 * sizeof(GLfloat), (void*)(4 * sizeof(GLfloat)));
        glVertexAttribDivisor(2, 1);

        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE,
                8 * sizeof(GLfloat), (void*)(6 * sizeof(GLfloat)));
        glVertexAttribDivisor(3, 1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        ui_core.vao_initialized = TRUE;
    }

    for (i = 0; i < FSL_UI_ELEMENT_TYPE_COUNT; ++i)
    {
        if (fsl_mem_arena_init(&ui_core.element_buf[i],
                    fsl_logger_stringf("fsl_ui_init().ui_core.element_buf[%u]", i)) != FSL_ERR_SUCCESS)
            return fsl_err;
    }

    ui_core.uniform.ui.tint =
        glGetUniformLocation(fsl_shader_buf[FSL_SHADER_INDEX_UI].asset.id, "tint");

    if (texture_init_internal(&ui_texture_blank_internal, ui_texture_blank_buf,
                FSL_TEXTURE_WIDTH_MIN, FSL_TEXTURE_HEIGHT_MIN,
        "UI Blank", "ui_blank", NULL, NULL,
        GL_RGBA, GL_NEAREST, FALSE, FALSE) != FSL_ERR_SUCCESS)
        return fsl_err;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

void fsl_ui_start(b8 clear)
{
    fsl_fbo_bind();

    glViewport(0, 0, render_internal.size.x, render_internal.size.y);
    glUseProgram(fsl_shader_buf[FSL_SHADER_INDEX_UI].asset.id);
    glDisable(GL_DEPTH_TEST);

    if (clear)
        glClear(GL_COLOR_BUFFER_BIT);
}

void fsl_ui_stop(void)
{
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void fsl_ui_free(void)
{
    fsl_mem_arena *label_buf = &ui_core.element_buf[FSL_UI_ELEMENT_TYPE_LABEL];
    u64 label_buf_entry_count = label_buf->entry_count;
    fsl_ui_element_label *label = label_buf->buf;
    fsl_ui_element_label nolabel = {0};
    u64 i = 0;

    if (text_core.vao_initialized)
    {
        glDeleteVertexArrays(1, &text_core.vao);
        glDeleteBuffers(1, &text_core.vertex_data_unit_quad);
        glDeleteBuffers(1, &text_core.vbo_text_data);
    }

    fsl_texture_free(&ui_texture_blank_internal);

    fsl_mem_unmap((void*)&text_core.buf, text_core.buf_len * sizeof(fsl_glyph_render_data),
            "fsl_ui_free().text_core.buf");

    if (label_buf->entry_count)
    {
        for (i = 0; i < label_buf->entry_count && label_buf_entry_count; ++i, ++label) /* TODO: deal with memory arena fragmentation */
        {
            if (label->vao_initialized)
            {
                glDeleteVertexArrays(1, &label->vao);
                glDeleteBuffers(1, &label->vbo);
                *label = nolabel;
                --label_buf_entry_count;
            }
        }
    }

    for (i = 0; i < FSL_UI_ELEMENT_TYPE_COUNT; ++i)
        fsl_mem_arena_free(&ui_core.element_buf[i],
                fsl_logger_stringf("fsl_ui_free().ui_core.element_buf[%u]", i));

    if (ui_core.vao_initialized)
    {
        glDeleteVertexArrays(1, &ui_core.vao);
        glDeleteBuffers(1, &ui_core.vertex_data_curr_quad);
    }
}

/* ---- section: implementation: ui element --------------------------------- */

u32 ui_element_push_internal(fsl_ui_element *element, fsl_ui_element_type type)
{
    if (!ui_core.element_buf[type].buf)
    {
        LOGERROR(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_PUSH_ERROR(str_element_type_name_internal[type], element->head.id, element->head.gid));
        return fsl_err;
    }

    if (fsl_mem_arena_push(&ui_core.element_buf[type],
            &element->body, ui_element_memory_size_internal[type],
            "ui_element_push_internal().element->body") != FSL_ERR_SUCCESS)
    {
        LOGERROR(fsl_err,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_UI_ELEMENT_PUSH_ERROR(str_element_type_name_internal[type], element->head.id, element->head.gid));
        return fsl_err;
    }

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

b8 ui_element_should_bake_internal(fsl_ui_element *element)
{
    if (element->head.gen.transform_delta != element->head.gen.transform)
        return TRUE;
    if (element->parent)
    {
        if (element->head.gen.self != element->parent->head.gen.attach)
            return TRUE;
    }
    else if (element->head.gen.self != render_internal.size_gen)
        return TRUE;
    return FALSE;
}

void ui_element_transform_apply_internal(fsl_ui_element *element)
{
    fsl_ui_transform *t = &element->transform;
    v2f32 size = {0};
    v2f32 size_half = {0};
    v2f32 alignment = {0};
    v2f32 pos = {0};

    size.x = t->size.x + t->size_scaled.x * t->scale.x;
    size.y = t->size.y + t->size_scaled.y * t->scale.y;
    size_half.x = size.x / 2.0f;
    size_half.y = size.y / 2.0f;
    alignment.x = size_half.x + t->align.x * size_half.x;
    alignment.y = size_half.y + t->align.y * size_half.y;
    pos.x = t->pos.x + t->offset.x + t->offset_scaled.x * t->scale.x;
    pos.y = t->pos.y + t->offset.y + t->offset_scaled.y * t->scale.y;

    t->pos_local.x = pos.x - alignment.x;
    t->pos_local.y = pos.y - alignment.y;
    t->baked.pos.x = t->pos_local.x;
    t->baked.pos.y = t->pos_local.y;
    t->baked.size.x = size.x;
    t->baked.size.y = size.y;

    if (element->parent)
    {
        t->baked.pos.x += element->parent->transform.baked.pos.x;
        t->baked.pos.y += element->parent->transform.baked.pos.y;
    }

    if (element->head.flag & FSL_FLAG_UI_CENTER_X)
    {
        if (element->parent)
        {
            if (ui_element_should_bake_internal(element->parent))
                fsl_ui_element_bake(element->parent);
            t->baked.pos.x += element->parent->transform.baked.size.x / 2;
        }
        else
            t->baked.pos.x += (f32)render_internal.size.x / 2;
    }
    else if ((ui_element_capability_def_internal[element->head.type] & FSL_FLAG_UI_CAN_EXPAND_X) &&
            (element->head.flag & FSL_FLAG_UI_EXPAND_X))
    {
        if (element->parent)
        {
            t->baked.pos.x = element->parent->transform.baked.pos.x;
            t->baked.size.x = element->parent->transform.baked.size.x;
        }
        else
        {
            t->baked.pos.x = 0.0f;
            t->baked.size.x = render_internal.size.x;
        }
    }

    if (element->head.flag & FSL_FLAG_UI_CENTER_Y)
    {
        if (element->parent)
        {
            if (ui_element_should_bake_internal(element->parent))
                fsl_ui_element_bake(element->parent);
            t->baked.pos.y += element->parent->transform.baked.size.y / 2;
        }
        else
            t->baked.pos.y += (f32)render_internal.size.y / 2;
    }
    else if ((ui_element_capability_def_internal[element->head.type] & FSL_FLAG_UI_CAN_EXPAND_Y) &&
            (element->head.flag & FSL_FLAG_UI_EXPAND_Y))
    {
        if (element->parent)
        {
            t->baked.pos.y = element->parent->transform.baked.pos.y;
            t->baked.size.y = element->parent->transform.baked.size.y;
        }
        else
        {
            t->baked.pos.y = 0.0f;
            t->baked.size.y = render_internal.size.y;
        }
    }

    LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
            MSG_UI_ELEMENT_TRANSFORM_APPLY(str_element_type_name_internal[element->head.type], element->head.id, element->head.gid, t->baked.pos.x, t->baked.pos.y, t->baked.size.x, t->baked.size.y));
}

void ui_element_transform_apply_text_internal(fsl_ui_element *element,
        v2i32 text_dimensions)
{
    fsl_ui_transform *t = &element->transform;
    v2f32 size = {0};
    v2f32 pos = {0};

    size.x = text_dimensions.x;
    size.y = text_dimensions.y;
    pos.x = t->pos.x + t->offset.x + t->offset_scaled.x * t->scale.x;
    pos.y = t->pos.y + t->offset.y + t->offset_scaled.y * t->scale.y;

    t->pos_local.x = pos.x;
    t->pos_local.y = pos.y;
    t->baked.pos.x = t->pos_local.x;
    t->baked.pos.y = t->pos_local.y;
    t->baked.size.x = size.x;
    t->baked.size.y = size.y;

    if (element->parent)
    {
        t->baked.pos.x += element->parent->transform.baked.pos.x;
        t->baked.pos.y += element->parent->transform.baked.pos.y;
    }

    if (element->head.flag & FSL_FLAG_UI_CENTER_X)
    {
        if (element->parent)
        {
            if (ui_element_should_bake_internal(element->parent))
                fsl_ui_element_bake(element->parent);
            t->baked.pos.x += element->parent->transform.baked.size.x / 2;
        }
        else
            t->baked.pos.x += (f32)render_internal.size.x / 2;
    }
    else if ((ui_element_capability_def_internal[element->head.type] & FSL_FLAG_UI_CAN_EXPAND_X) &&
            (element->head.flag & FSL_FLAG_UI_EXPAND_X))
    {
        if (element->parent)
        {
            t->baked.pos.x = element->parent->transform.baked.pos.x;
            t->baked.size.x = element->parent->transform.baked.size.x;
        }
        else
        {
            t->baked.pos.x = 0.0f;
            t->baked.size.x = render_internal.size.x;
        }
    }

    if (element->head.flag & FSL_FLAG_UI_CENTER_Y)
    {
        if (element->parent)
        {
            if (ui_element_should_bake_internal(element->parent))
                fsl_ui_element_bake(element->parent);
            t->baked.pos.y += element->parent->transform.baked.size.y / 2;
        }
        else
            t->baked.pos.y += (f32)render_internal.size.y / 2;
    }
    else if ((ui_element_capability_def_internal[element->head.type] & FSL_FLAG_UI_CAN_EXPAND_Y) &&
            (element->head.flag & FSL_FLAG_UI_EXPAND_Y))
    {
        if (element->parent)
        {
            t->baked.pos.y = element->parent->transform.baked.pos.y;
            t->baked.size.y = element->parent->transform.baked.size.y;
        }
        else
        {
            t->baked.pos.y = 0.0f;
            t->baked.size.y = render_internal.size.y;
        }
    }

    LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
            MSG_UI_ELEMENT_TRANSFORM_APPLY(str_element_type_name_internal[element->head.type], element->head.id, element->head.gid, t->baked.pos.x, t->baked.pos.y, t->baked.size.x, t->baked.size.y));
}

void ui_glyph_metrics_bake_internal(const fsl_glyph *src, fsl_glyph_baked *dst,
        u64 count, f32 scale_x, f32 scale_y)
{
    u32 i = 0;
    for (; i < count; ++i)
    {
        if (!src[i].loaded)
            continue;
        dst[i].bearing.x = src[i].bearing.x * scale_x;
        dst[i].bearing.y = src[i].bearing.y * scale_y;
        dst[i].advance = src[i].advance * scale_x;
    }
}

void fsl_ui_element_bake_func(fsl_ui_element *element)
{
    if (!ui_element_is_valid_internal(element))
        return;

    fsl_mem_handle_cache(&element->body);

    element->head.gen.transform_delta = element->head.gen.transform;
    if (element->parent)
        element->head.gen.self = element->parent->head.gen.attach;
    else
        element->head.gen.self = render_internal.size_gen;
    ++element->head.gen.attach;

    ui_element_bake_func_internal[element->head.type](element);
}

void ui_element_none_bake_func(fsl_ui_element *element)
{
    (void)element;
}

void ui_element_container_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_container *container = (fsl_ui_element_container*)element->body.p;
    v2i32 texture_size = {0};
    ui_element_transform_apply_internal(element);
    ui_element_quad_1_slice_make_internal(element, &container->quad, texture_size);
}

void ui_element_rectangle_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_rectangle *rectangle = (fsl_ui_element_rectangle*)element->body.p;
    ui_element_transform_apply_internal(element);
    ui_element_quad_1_slice_make_internal(element, &rectangle->quad,
            ui_texture_blank_internal.size);
}

void ui_element_sprite_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_sprite *sprite = (fsl_ui_element_sprite*)element->body.p;
    ui_element_transform_apply_internal(element);
    ui_element_quad_1_slice_make_internal(element, &sprite->quad, sprite->texture->size);
}

void ui_element_panel_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_panel *panel = (fsl_ui_element_panel*)element->body.p;
    ui_element_transform_apply_internal(element);
    ui_element_quad_9_slice_make_internal(element, &panel->quad, panel->texture->size);
}

void ui_element_button_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_button *button = (fsl_ui_element_button*)element->body.p;
    ui_element_transform_apply_internal(element);
    ui_element_quad_9_slice_make_internal(element, &button->quad, button->texture->size);
}

void ui_element_label_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_label *label = (fsl_ui_element_label*)element->body.p;
    fsl_font *font = label->font;
    str *text = label->text;
    u32 len = strlen(text);
    fsl_glyph *g_src = font->glyph;
    fsl_glyph_baked *g = NULL;
    v2f32 scale = {0};
    f32 descent = 0.0f;
    f32 advance = 0.0f;
    f32 advance_best = 0.0f;
    f32 line_height = 0.0f;
    f32 line_height_total = 0.0f;
    i32 indent_alignment = 0;
    v2f32 pos = {0};
    i64 cursor = 0;
    v2i32 texture_size = {0};
    u64 i = 0;
    ui_text_align_func align_x_func = ui_text_align_x_none_func;
    ui_text_align_func align_y_func = ui_text_align_y_none_func;
    b8 aligned_x = FALSE;

    if (!len || len > FSL_UI_LABEL_TEXT_CAP || !font)
        return;

    if (element->transform.align.x == 0)
        align_x_func = ui_text_align_x_center_func;
    else if (element->transform.align.x > 0)
        align_x_func = ui_text_align_x_right_func;

    if (element->transform.align.y == 0)
        align_y_func = ui_text_align_y_center_func;
    else if (element->transform.align.y > 0)
        align_y_func = ui_text_align_y_bottom_func;

    label->font_size_baked.x = (f32)label->font_size + (f32)label->font_size_scaled *
        element->transform.scale.x;
    label->font_size_baked.y = (f32)label->font_size + (f32)label->font_size_scaled *
        element->transform.scale.y;
    scale.x = (label->font_size_baked.x / font->fheight) * render_internal.ndc_scale.x;
    scale.y = (label->font_size_baked.y / font->fheight) * render_internal.ndc_scale.y;
    descent = (f32)font->descent * scale.y;
    line_height = (f32)font->line_height * scale.y;

    pos.x = element->transform.baked.pos.x * render_internal.ndc_scale.x;
    pos.y = element->transform.baked.pos.y * render_internal.ndc_scale.y;
    pos.y += (f32)font->scale.y * scale.y;

    ui_glyph_metrics_bake_internal(g_src, label->glyph, FSL_GLYPH_MAX, scale.x, scale.y);

    for (i = 0; i < len; ++i)
    {
        aligned_x = FALSE;
        g = &label->glyph[(u32)text[i]];

        if (text[i] == '\t')
        {
            indent_alignment = FSL_TEXT_TAB_SIZE - (i % FSL_TEXT_TAB_SIZE);
            advance += label->glyph[' '].advance * (f32)indent_alignment;
            continue;
        }
        else if (text[i] == '\n')
        {
            aligned_x = TRUE;
            align_x_func(text, label->buf, (i64)i, cursor, advance, 0.0f);
            line_height_total += line_height;
#ifndef FSL_PLATFORM_WIN
            advance = 0.0f;
#endif /* FSL_PLATFORM_WIN */
            continue;
        }
        else if (text[i] == '\r')
        {
            aligned_x = TRUE;
            align_x_func(text, label->buf, (i64)i, cursor, advance, 0.0f);
            advance = 0.0f;
            continue;
        }

        label->buf[cursor].pos.x = pos.x + advance + g->bearing.x;
        label->buf[cursor].pos.y = -pos.y - descent - line_height_total + g->bearing.y;
        label->buf[cursor].char_index = (u32)text[i];
        label->buf[cursor].color = fsl_color_v4_to_hex(
                label->tint.x, label->tint.y, label->tint.z, label->tint.w);
        ++cursor;
        advance += g->advance;

        if (advance > advance_best)
            advance_best = advance;
    }

    line_height_total += (f32)font->fheight * scale.y;

    if (!aligned_x)
        align_x_func(text, label->buf, (i64)i, cursor, advance, 0.0f);
    align_y_func(NULL, label->buf, (i64)i, cursor, 0.0f, line_height_total);

    label->label_size.x = label->font_size_baked.x * (advance_best / scale.x / font->fheight);
    label->label_size.y = line_height_total;
    ui_element_transform_apply_text_internal(element, label->label_size);
    ui_element_quad_1_slice_make_internal(element, &label->quad, texture_size);

    if (label->shadow.use)
    {
        label->shadow.distance_baked.x = (f32)label->shadow.distance.x +
                (f32)label->shadow.distance_scaled.x * element->transform.scale.x;
        label->shadow.distance_baked.y = (f32)label->shadow.distance.y +
                (f32)label->shadow.distance_scaled.y * element->transform.scale.y;
        label->shadow.distance_baked.x *= render_internal.ndc_scale.x;
        label->shadow.distance_baked.y *= render_internal.ndc_scale.y;
    }

    glBindBuffer(GL_ARRAY_BUFFER, label->vbo);
    glBufferData(GL_ARRAY_BUFFER, cursor * sizeof(fsl_glyph_render_data),
            label->buf, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void ui_element_custom_bake_func(fsl_ui_element *element)
{
    fsl_ui_element_custom *custom = (fsl_ui_element_custom*)element->body.p;
    v2i32 texture_size = {0};
    ui_element_transform_apply_internal(element);
    ui_element_quad_1_slice_make_internal(element, &custom->quad, texture_size);
}

void ui_element_quad_1_slice_make_internal(fsl_ui_element *element,
        fsl_ui_quad_1_slice *quad, v2i32 texture_size)
{
    fsl_ui_transform *t = &element->transform;
    v2f32 ndc_scale = render_internal.ndc_scale;
    v2f32 uv_scale = {1.0f, 1.0f};

    if (texture_size.x) uv_scale.x /= texture_size.x;
    if (texture_size.y) uv_scale.y /= texture_size.y;

    t->baked.uv_pos.x = t->uv_pos.x * uv_scale.x;
    t->baked.uv_pos.y = t->uv_pos.y * uv_scale.y;
    t->baked.uv_size.x = t->uv_size.x * uv_scale.x;
    t->baked.uv_size.y = t->uv_size.y * uv_scale.y;

    quad->quad.uv_pos.x = t->baked.uv_pos.x;
    quad->quad.uv_pos.y = t->baked.uv_pos.y;
    quad->quad.uv_size.x = t->baked.uv_size.x;
    quad->quad.uv_size.y = t->baked.uv_size.y;
    quad->quad.pos.x = t->baked.pos.x * ndc_scale.x;
    quad->quad.pos.y = t->baked.pos.y * ndc_scale.y;
    quad->quad.size.x = t->baked.size.x * ndc_scale.x;
    quad->quad.size.y = t->baked.size.y * ndc_scale.y;

    quad->quad.pos.x = quad->quad.pos.x - 1.0f;
    quad->quad.pos.y = 1.0f - quad->quad.pos.y;
}

void ui_element_quad_9_slice_make_internal(fsl_ui_element *element,
        fsl_ui_quad_9_slice *quad, v2i32 texture_size)
{
    fsl_ui_transform *t = &element->transform;
    f32 slice_size_f = (f32)quad->slice_size;
    v2f32 slice_size_scaled = {0};
    v2f32 ndc_scale = render_internal.ndc_scale;
    v2f32 uv_scale = {1.0f, 1.0f};
    v2f32 uv_pos_buf[3] = {0};
    v2f32 uv_size_buf[3] = {0};
    v2f32 pos = {0};
    v2f32 size = {0};
    v2f32 pos_buf[3] = {0};
    v2f32 size_buf[3] = {0};

    if (texture_size.x) uv_scale.x /= texture_size.x;
    if (texture_size.y) uv_scale.y /= texture_size.y;

    t->baked.uv_pos.x = t->uv_pos.x * uv_scale.x;
    t->baked.uv_pos.y = t->uv_pos.y * uv_scale.y;
    t->baked.uv_size.x = t->uv_size.x * uv_scale.x;
    t->baked.uv_size.y = t->uv_size.y * uv_scale.y;

    slice_size_scaled.x = slice_size_f * t->scale.x;
    slice_size_scaled.y = slice_size_f * t->scale.y;
    uv_pos_buf[0].x = t->baked.uv_pos.x;
    uv_pos_buf[0].y = t->baked.uv_pos.y;
    uv_pos_buf[1].x = uv_pos_buf[0].x + slice_size_f * uv_scale.x;
    uv_pos_buf[1].y = uv_pos_buf[0].y + slice_size_f * uv_scale.y;
    uv_pos_buf[2].x = uv_pos_buf[0].x + (t->uv_size.x - slice_size_f) * uv_scale.x;
    uv_pos_buf[2].y = uv_pos_buf[0].y + (t->uv_size.y - slice_size_f) * uv_scale.y;
    uv_size_buf[0].x = slice_size_f * uv_scale.x;
    uv_size_buf[0].y = slice_size_f * uv_scale.y;
    uv_size_buf[1].x = (t->uv_size.x - slice_size_f * 2.0f) * uv_scale.x;
    uv_size_buf[1].y = (t->uv_size.y - slice_size_f * 2.0f) * uv_scale.y;
    uv_size_buf[2].x = slice_size_f * uv_scale.x;
    uv_size_buf[2].y = slice_size_f * uv_scale.y;

    pos.x = t->baked.pos.x;
    pos.y = t->baked.pos.y;
    size.x = t->baked.size.x;
    size.y = t->baked.size.y;
    pos_buf[0].x = pos.x * ndc_scale.x - 1.0f;
    pos_buf[0].y = 1.0f - pos.y * ndc_scale.y;
    pos_buf[1].x = ((pos.x + slice_size_scaled.x) * ndc_scale.x) - 1.0f;
    pos_buf[1].y = 1.0f - (pos.y + slice_size_scaled.y) * ndc_scale.y;
    pos_buf[2].x = ((pos.x + size.x - slice_size_scaled.x) * ndc_scale.x) - 1.0f;
    pos_buf[2].y = 1.0f - (pos.y + size.y - slice_size_scaled.y) * ndc_scale.y;
    size_buf[0].x = slice_size_scaled.x * ndc_scale.x;
    size_buf[0].y = slice_size_scaled.y * ndc_scale.y;
    size_buf[1].x = (size.x - slice_size_scaled.x * 2.0f) * ndc_scale.x;
    size_buf[1].y = (size.y - slice_size_scaled.y * 2.0f) * ndc_scale.y;
    size_buf[2].x = slice_size_scaled.x * ndc_scale.x;
    size_buf[2].y = slice_size_scaled.y * ndc_scale.y;

    quad->quad[0].uv_pos.x = uv_pos_buf[0].x;
    quad->quad[0].uv_pos.y = uv_pos_buf[0].y;
    quad->quad[0].uv_size.x = uv_size_buf[0].x;
    quad->quad[0].uv_size.y = uv_size_buf[0].y;
    quad->quad[0].pos.x = pos_buf[0].x;
    quad->quad[0].pos.y = pos_buf[0].y;
    quad->quad[0].size.x = size_buf[0].x;
    quad->quad[0].size.y = size_buf[0].y;

    quad->quad[1].uv_pos.x = uv_pos_buf[1].x;
    quad->quad[1].uv_pos.y = uv_pos_buf[0].y;
    quad->quad[1].uv_size.x = uv_size_buf[1].x;
    quad->quad[1].uv_size.y = uv_size_buf[0].y;
    quad->quad[1].pos.x = pos_buf[1].x;
    quad->quad[1].pos.y = pos_buf[0].y;
    quad->quad[1].size.x = size_buf[1].x;
    quad->quad[1].size.y = size_buf[0].y;

    quad->quad[2].uv_pos.x = uv_pos_buf[2].x;
    quad->quad[2].uv_pos.y = uv_pos_buf[0].y;
    quad->quad[2].uv_size.x = uv_size_buf[2].x;
    quad->quad[2].uv_size.y = uv_size_buf[0].y;
    quad->quad[2].pos.x = pos_buf[2].x;
    quad->quad[2].pos.y = pos_buf[0].y;
    quad->quad[2].size.x = size_buf[2].x;
    quad->quad[2].size.y = size_buf[0].y;

    quad->quad[3].uv_pos.x = uv_pos_buf[0].x;
    quad->quad[3].uv_pos.y = uv_pos_buf[1].y;
    quad->quad[3].uv_size.x = uv_size_buf[0].x;
    quad->quad[3].uv_size.y = uv_size_buf[1].y;
    quad->quad[3].pos.x = pos_buf[0].x;
    quad->quad[3].pos.y = pos_buf[1].y;
    quad->quad[3].size.x = size_buf[0].x;
    quad->quad[3].size.y = size_buf[1].y;

    quad->quad[4].uv_pos.x = uv_pos_buf[1].x;
    quad->quad[4].uv_pos.y = uv_pos_buf[1].y;
    quad->quad[4].uv_size.x = uv_size_buf[1].x;
    quad->quad[4].uv_size.y = uv_size_buf[1].y;
    quad->quad[4].pos.x = pos_buf[1].x;
    quad->quad[4].pos.y = pos_buf[1].y;
    quad->quad[4].size.x = size_buf[1].x;
    quad->quad[4].size.y = size_buf[1].y;

    quad->quad[5].uv_pos.x = uv_pos_buf[2].x;
    quad->quad[5].uv_pos.y = uv_pos_buf[1].y;
    quad->quad[5].uv_size.x = uv_size_buf[2].x;
    quad->quad[5].uv_size.y = uv_size_buf[1].y;
    quad->quad[5].pos.x = pos_buf[2].x;
    quad->quad[5].pos.y = pos_buf[1].y;
    quad->quad[5].size.x = size_buf[2].x;
    quad->quad[5].size.y = size_buf[1].y;

    quad->quad[6].uv_pos.x = uv_pos_buf[0].x;
    quad->quad[6].uv_pos.y = uv_pos_buf[2].y;
    quad->quad[6].uv_size.x = uv_size_buf[0].x;
    quad->quad[6].uv_size.y = uv_size_buf[2].y;
    quad->quad[6].pos.x = pos_buf[0].x;
    quad->quad[6].pos.y = pos_buf[2].y;
    quad->quad[6].size.x = size_buf[0].x;
    quad->quad[6].size.y = size_buf[2].y;

    quad->quad[7].uv_pos.x = uv_pos_buf[1].x;
    quad->quad[7].uv_pos.y = uv_pos_buf[2].y;
    quad->quad[7].uv_size.x = uv_size_buf[1].x;
    quad->quad[7].uv_size.y = uv_size_buf[2].y;
    quad->quad[7].pos.x = pos_buf[1].x;
    quad->quad[7].pos.y = pos_buf[2].y;
    quad->quad[7].size.x = size_buf[1].x;
    quad->quad[7].size.y = size_buf[2].y;

    quad->quad[8].uv_pos.x = uv_pos_buf[2].x;
    quad->quad[8].uv_pos.y = uv_pos_buf[2].y;
    quad->quad[8].uv_size.x = uv_size_buf[2].x;
    quad->quad[8].uv_size.y = uv_size_buf[2].y;
    quad->quad[8].pos.x = pos_buf[2].x;
    quad->quad[8].pos.y = pos_buf[2].y;
    quad->quad[8].size.x = size_buf[2].x;
    quad->quad[8].size.y = size_buf[2].y;
}

void fsl_ui_element_draw_func(fsl_ui_element *element)
{
    if (!ui_element_is_valid_internal(element))
        return;

    if (element->head.flag & FSL_FLAG_UI_INACTIVE)
        return;

    if (ui_element_should_bake_internal(element))
        fsl_ui_element_bake(element);

    ui_element_listen_internal(element, render_internal.mouse_pos, render_internal.mouse_delta);

    glUniform4f(ui_core.uniform.ui.tint, 1.0f, 1.0f, 1.0f, 1.0f);
    ui_element_draw_func_internal[element->head.type](element);
}

void ui_element_none_draw_func(fsl_ui_element *element)
{
    (void)element;
}

void ui_element_container_draw_func(fsl_ui_element *element)
{
    (void)element;
}

void ui_element_rectangle_draw_func(fsl_ui_element *element)
{
    fsl_ui_element_rectangle *rectangle = (fsl_ui_element_rectangle*)element->body.p;
    u32 buf_size = sizeof(fsl_ui_quad);

    glUniform4f(ui_core.uniform.ui.tint,
            rectangle->tint.x,
            rectangle->tint.y,
            rectangle->tint.z,
            rectangle->tint.w);

    glBindBuffer(GL_ARRAY_BUFFER, ui_core.vertex_data_curr_quad);
    glBufferData(GL_ARRAY_BUFFER, buf_size, &rectangle->quad.quad, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(ui_core.vao);
    glBindTexture(GL_TEXTURE_2D, ui_texture_blank_internal.asset.id);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void ui_element_sprite_draw_func(fsl_ui_element *element)
{
    fsl_ui_element_sprite *sprite = (fsl_ui_element_sprite*)element->body.p;
    u32 buf_size = sizeof(fsl_ui_quad);

    if (sprite->texture)
    {
        glUniform4f(ui_core.uniform.ui.tint,
                sprite->tint.x,
                sprite->tint.y,
                sprite->tint.z,
                sprite->tint.w);

        glBindBuffer(GL_ARRAY_BUFFER, ui_core.vertex_data_curr_quad);
        glBufferData(GL_ARRAY_BUFFER, buf_size, &sprite->quad.quad, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glBindVertexArray(ui_core.vao);
        glBindTexture(GL_TEXTURE_2D, sprite->texture->asset.id);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
}

void ui_element_panel_draw_func(fsl_ui_element *element)
{
    fsl_ui_element_panel *panel = (fsl_ui_element_panel*)element->body.p;
    u32 instance_count = 9;
    u32 buf_size = sizeof(fsl_ui_quad) * instance_count;

    if (panel->texture)
    {
        glUniform4f(ui_core.uniform.ui.tint,
                panel->tint.x, panel->tint.y, panel->tint.z, panel->tint.w);

        glBindBuffer(GL_ARRAY_BUFFER, ui_core.vertex_data_curr_quad);
        glBufferData(GL_ARRAY_BUFFER, buf_size, panel->quad.quad, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glBindVertexArray(ui_core.vao);
        glBindTexture(GL_TEXTURE_2D, panel->texture->asset.id);
        glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, instance_count);
    }
}

void ui_element_button_draw_func(fsl_ui_element *element)
{
    fsl_ui_element_button *button = (fsl_ui_element_button*)element->body.p;
    u32 instance_count = 9;
    u32 buf_size = sizeof(fsl_ui_quad) * instance_count;

    if (button->texture)
    {
        glUniform4f(ui_core.uniform.ui.tint,
                button->tint.x,
                button->tint.y,
                button->tint.z,
                button->tint.w);

        glBindBuffer(GL_ARRAY_BUFFER, ui_core.vertex_data_curr_quad);
        glBufferData(GL_ARRAY_BUFFER, buf_size, button->quad.quad, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glBindVertexArray(ui_core.vao);
        glBindTexture(GL_TEXTURE_2D, button->texture->asset.id);
        glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, instance_count);
    }
}

void ui_element_label_draw_func(fsl_ui_element *element)
{
    fsl_ui_element_label *label = (fsl_ui_element_label*)element->body.p;
    u32 len = strlen(label->text);

    if (!len)
    {
        LOGERROR(FSL_ERR_BUFFER_EMPTY,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_ERROR("Draw Label", "`label->buf` Empty"));
        return;
    }

    glUseProgram(fsl_shader_buf[FSL_SHADER_INDEX_TEXT].asset.id);
    glUniform2f(ui_core.uniform.text.font_size,
            label->font_size_baked.x * render_internal.ndc_scale.x,
            label->font_size_baked.y * render_internal.ndc_scale.y);
    glActiveTexture(0);
    glBindTexture(GL_TEXTURE_2D, label->font->asset.id);
    glBindVertexArray(label->vao);

    if (label->shadow.use)
    {
        glUniform1i(ui_core.uniform.text.draw_shadow, TRUE);
        glUniform4fv(ui_core.uniform.text.shadow_color, 1,
                (GLfloat*)&label->shadow.tint);
        glUniform2fv(ui_core.uniform.text.shadow_offset, 1,
                (GLfloat*)&label->shadow.distance_baked);
        glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, len);
        glUniform1i(ui_core.uniform.text.draw_shadow, FALSE);
    }

    glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, 4, len);
}

void ui_element_custom_draw_func(fsl_ui_element *element)
{
    fsl_ui_element_custom *custom = (fsl_ui_element_custom*)element->body.p;
    if (custom->draw_func.func)
        custom->draw_func.func(element, custom->draw_func.data);
    fsl_ui_start(FALSE);
}

void fsl_ui_draw(fsl_texture *texture, i32 pos_x, i32 pos_y,
        i32 size_x, i32 size_y, u32 tint)
{
    fsl_ui_quad quad = {0};

    if (!size_x) size_x = texture->size.x;
    if (!size_y) size_y = texture->size.y;

    quad.uv_pos.x = 0.0f;
    quad.uv_pos.y = 0.0f;
    quad.uv_size.x = 1.0f;
    quad.uv_size.y = 1.0f;
    quad.pos.x = pos_x * render_internal.ndc_scale.x;
    quad.pos.y = pos_y * render_internal.ndc_scale.y;
    quad.size.x = size_x * render_internal.ndc_scale.x;
    quad.size.y = size_y * render_internal.ndc_scale.y;

    glBindBuffer(GL_ARRAY_BUFFER, ui_core.vertex_data_curr_quad);
    glBufferData(GL_ARRAY_BUFFER, sizeof(fsl_ui_quad), &quad, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glUniform4f(ui_core.uniform.ui.tint,
            (f32)((tint >> 0x18) & 0xff) / 0xff,
            (f32)((tint >> 0x10) & 0xff) / 0xff,
            (f32)((tint >> 0x08) & 0xff) / 0xff,
            (f32)((tint >> 0x00) & 0xff) / 0xff);

    glBindVertexArray(ui_core.vao);
    glBindTexture(GL_TEXTURE_2D, texture->asset.id);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}
