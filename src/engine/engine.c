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
 *  @file engine.c
 *
 *  @brief engine init, running, close, windowing, opengl loading and default
 *  assets.
 */

#include "../common/engine_info.h"
#include "../common/common_values.h"
#include "../common/config.h"
#include "../common/diagnostics.h"
#include "../common/limits.h"
#include "../common/session.h"
#include "../common/types.h"

#include "../assets/assets.h"
#include "../assets/assets_internal.h"
#include "../file_io/file_io.h"
#include "../input/input_internal.h"
#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"
#include "../memory/memory.h"
#include "../math/math.h"
#include "../math/math_internal.h"
#include "../math/vector.h"
#include "../process/process.h"
#include "../shaders/shader_types.h"
#include "../time/time.h"
#include "../ui/ui.h"

#include "engine.h"
#include "engine_assets.h"

#include "../external/stb_image_write.h"

#include <stdio.h>
#include <sys/stat.h>
#include <inttypes.h>

/* ---- section: declarations ----------------------------------------------- */

struct /* fsl_core */
{
    struct /* request */
    {
        b8 mouse_delta_skip;
        b8 screenshot_take_internal;
        b8 engine_close;
    } request;

    struct /* flag */
    {
        b8 active;
        b8 glfw_initialized;
    } flag;

    /**
     *  @brief global FBO for rendering mostly UI elements.
     *
     *  @remark initialized in @ref fsl_engine_init().
     */
    fsl_fbo fbo;

    /**
     *  @brief global FBO for rendering mostly UI elements, multisampled.
     *
     *  @remark initialized in @ref fsl_engine_init().
     */
    fsl_fbo fbo_msaa;

    /**
     *  @brief function to bind a final framebuffer to draw to based on anti-aliasing setting.
     *
     *  @remark initialized in @ref fsl_engine_init().
     */
    void (*fbo_bind)(void);

    /**
     *  @brief function to draw onto a final framebuffer based on anti-aliasing setting.
     *
     * @remark initialized in @ref fsl_engine_init().
     */
    void (*fbo_blit)(GLuint fbo);

} fsl_core;

fsl_engine_session FSL_SESSION = {0};
u32 fsl_err = FSL_ERR_SUCCESS;
fsl_render render_internal = {0};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @brief engine's default error callback for 'GLFW'.
 */
static void glfw_callback_error(int error, const char* message)
{
    (void)error;
    LOGERROR(FSL_ERR_GLFW, 0, fsl_logger_stringf("GLFW: %s\n", message));
}

/**
 *  @internal
 */
static u32 engine_session_init_internal(fsl_engine_session *session);

/**
 *  @internal
 */
static void engine_session_close_internal(fsl_engine_session *session);

/**
 *  @brief take screenshot and save it into dir at `dir_screenshots`.
 *
 *  @internal
 *
 *  saves pixel data as RGB into @ref fsl_render.screen_buf.
 *
 *  @param dir_screenshots directory to save screenshot to.
 *
 *  @param special_text text appended to file name before file extension
 *  (usually level name), if provided, separated by an underscore (`_`).
 *
 *  @remark if directory not found, screenshot is still saved at
 *  @ref fsl_render.screen_buf of the currently bound `fsl_render` till next
 *  screenshot.
 *
 *  @return non-zero on failure and @ref fsl_err is set accordingly.
 */
static u32 screenshot_take_internal(const str *dir_screenshots, const str *special_text);

static void fbo_bind_func(void);
static void fbo_bind_msaa_func(void);
static void fbo_blit_func(GLuint fbo);
static void fbo_blit_msaa_func(GLuint fbo);

/* ---- section: implementation: init --------------------------------------- */

u32 fsl_engine_init(int argc, char **argv, const str *title,
        i32 size_x, i32 size_y, u64 flags)
{
    b8 is_release = flags & FSL_FLAG_RELEASE_BUILD;

    fsl_core.flag.active = TRUE;

    if (engine_session_init_internal(&FSL_SESSION) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_logger_init(argc, argv, is_release) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (
            fsl_mem_arena_init(&mem_arena_assets_internal,
                "fsl_engine_init().mem_arena_assets_internal") != FSL_ERR_SUCCESS ||
            fsl_mem_arena_init(&mem_arena_sub_data_internal,
                "fsl_engine_init().mem_arena_sub_data_internal") != FSL_ERR_SUCCESS ||
            fsl_mem_arena_init(&mem_arena_name_internal,
                "fsl_engine_init().mem_arena_name_internal") != FSL_ERR_SUCCESS ||
            fsl_mem_arena_init(&mem_arena_name_id_internal,
                "fsl_engine_init().mem_arena_name_id_internal") != FSL_ERR_SUCCESS ||
            fsl_mem_arena_init(&mem_arena_file_internal,
                "fsl_engine_init().mem_arena_file_internal") != FSL_ERR_SUCCESS ||
            fsl_mem_arena_init(&mem_arena_path_internal,
                "fsl_engine_init().mem_arena_path_internal") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (
            fsl_glfw_init(flags & FSL_FLAG_MULTISAMPLE) != FSL_ERR_SUCCESS ||
            fsl_window_init(title, size_x, size_y) != FSL_ERR_SUCCESS ||
            fsl_glad_init() != FSL_ERR_SUCCESS ||
            engine_assets_init_internal() != FSL_ERR_SUCCESS)
        goto cleanup;

    /* ---- engine render settings ------------------------------------------ */

    glfwSwapInterval(0);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    glFrontFace(GL_CCW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_CLAMP); /* remove near-plane clipping */

    /* ---- engine framebuffers --------------------------------------------- */

    if (fsl_fbo_init(&fsl_core.fbo, render_internal.size.x, render_internal.size.y,
                &fsl_mesh_unit_quad, FALSE, 4) != FSL_ERR_SUCCESS)
        goto cleanup;
    if (fsl_fbo_init(&fsl_core.fbo_msaa, render_internal.size.x, render_internal.size.y,
                NULL, TRUE, 4) != FSL_ERR_SUCCESS)
        goto cleanup;

    if (flags & FSL_FLAG_MULTISAMPLE)
    {
        fsl_core.fbo_bind = &fbo_bind_msaa_func;
        fsl_core.fbo_blit = &fbo_blit_msaa_func;
    }
    else
    {
        fsl_core.fbo_bind = &fbo_bind_func;
        fsl_core.fbo_blit = &fbo_blit_func;
    }

    if (noise_init_internal() != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_ui_init() != FSL_ERR_SUCCESS)
        goto cleanup;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;

cleanup:

    fsl_engine_close();
    return fsl_err;
}

static u32 engine_session_init_internal(fsl_engine_session *session)
{
    u32 fsl_err_cache = 0;

    if (!session)
    {
        LOGFATAL(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_REASON_FATAL("Initialize Engine Session", "Pointer `NULL`"));
        return fsl_err;
    }

    if (!session->init_time)
    {
        session->init_time = fsl_time_raw_usec_get();
        fsl_time_nsec_get(); /* initialize start time */
        fsl_time_nsecf_get(); /* initialize start time */
    }

    if (session->str_timestamp == NULL)
    {
        if (fsl_mem_alloc((void*)&session->str_timestamp, FSL_TIME_STRING_MAX,
                    "engine_session_init_internal().session->str_timestamp") != FSL_ERR_SUCCESS)
            return fsl_err;
        fsl_time_str_get(session->str_timestamp, "%Y%m%d_%H%M%S");
    }

    if (session->bin_root == NULL)
    {
        if (fsl_path_bin_root_get(&session->bin_root) != FSL_ERR_SUCCESS)
        {
            fsl_err_cache = fsl_err;
            goto cleanup;
        }
        fsl_dir_change(session->bin_root);
    }

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;

cleanup:

    fsl_mem_free((void*)&session->str_timestamp, FSL_TIME_STRING_MAX,
            "engine_session_init_internal().session->str_timestamp");
    fsl_err = fsl_err_cache;
    return fsl_err;
}

static void engine_session_close_internal(fsl_engine_session *session)
{
    fsl_engine_session nosession = {0};

    if (!session)
        return;

    fsl_mem_free((void*)&session->str_timestamp, FSL_TIME_STRING_MAX,
            "engine_session_close_internal().session->str_timestamp");
    fsl_mem_free((void*)&FSL_SESSION.bin_root, FSL_PATH_CAP,
            "engine_session_close_internal().session->bin_root");
    *session = nosession;
}

b8 fsl_engine_is_running(void (*callback_framebuffer_size)(i32 size_x, i32 size_y))
{
    static u64 time_last = 0;
    if (fsl_core.flag.active == FALSE ||
            fsl_core.request.engine_close == TRUE ||
            glfwWindowShouldClose(render_internal.window))
        return FALSE;

    if (fsl_render_settings_update(callback_framebuffer_size) != FSL_ERR_SUCCESS)
    {
        LOGWARNING(fsl_err, 0,
                MSG_UPDATE_RENDER_SETTINGS_FAIL);
    }

    render_internal.time = fsl_time_nsec_get();
    if (!time_last)
        time_last = render_internal.time;
    render_internal.time_delta = render_internal.time - time_last;
    render_internal.time_delta_f = (f64)render_internal.time_delta * FSL_NSEC2SEC;
    time_last = render_internal.time;

    glfwSwapBuffers(render_internal.window);
    glfwPollEvents();

    input_mouse_movement_update_internal();
    if (fsl_core.request.mouse_delta_skip)
    {
        fsl_core.request.mouse_delta_skip = FALSE;
        render_internal.mouse_delta.x = 0.0;
        render_internal.mouse_delta.y = 0.0;
    }

    input_events_update_internal();

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return TRUE;
}

u32 fsl_render_settings_update(void (*callback_framebuffer_size)(i32 size_x, i32 size_y))
{
    v2i32 size = {0};

    glfwGetFramebufferSize(render_internal.window, &size.x, &size.y);

    if (size.x != render_internal.size.x || size.y != render_internal.size.y)
    {
        fsl_request_mouse_delta_skip();

        glViewport(0, 0, size.x, size.y);
        render_internal.size = size;
        render_internal.ndc_scale.x = 2.0f / size.x;
        render_internal.ndc_scale.y = 2.0f / size.y;
        ++render_internal.size_gen;

        if (fsl_mem_realloc((void*)&render_internal.screen_buf, size.x * size.y * FSL_COLOR_CHANNELS_RGB,
                    "fsl_render_settings_update().render_internal.screen_buf") != FSL_ERR_SUCCESS)
            return fsl_err;

        fsl_fbo_realloc(&fsl_core.fbo, render_internal.size.x, render_internal.size.y);
        fsl_fbo_realloc(&fsl_core.fbo_msaa, render_internal.size.x, render_internal.size.y);

        if (callback_framebuffer_size)
            callback_framebuffer_size(size.x, size.y);
    }

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

void fsl_request_engine_close(void)
{
    fsl_core.request.engine_close = TRUE;

    if (render_internal.window)
        glfwSetWindowShouldClose(render_internal.window, GL_TRUE);
}

void fsl_engine_close(void)
{
    u32 fsl_err_temp = fsl_err;

    if (fsl_core.flag.active == FALSE)
        return;

    fsl_core.flag.active = FALSE;

    noise_free_internal();
    fsl_ui_free();
    engine_assets_free_internal();

    fsl_fbo_free(&fsl_core.fbo);
    fsl_fbo_free(&fsl_core.fbo_msaa);

    if (render_internal.window)
        glfwDestroyWindow(render_internal.window);

    if (fsl_core.flag.glfw_initialized)
    {
        fsl_core.flag.glfw_initialized = 0;
        glfwTerminate();
    }

    fsl_mem_arena_free(&mem_arena_path_internal,
            "fsl_engine_close().mem_arena_path_internal");
    fsl_mem_arena_free(&mem_arena_file_internal,
            "fsl_engine_close().mem_arena_file_internal");
    fsl_mem_arena_free(&mem_arena_name_id_internal,
            "fsl_engine_close().mem_arena_name_id_internal");
    fsl_mem_arena_free(&mem_arena_name_internal,
            "fsl_engine_close().mem_arena_name_internal");
    fsl_mem_free((void*)&render_internal.screen_buf,
            render_internal.size.x * render_internal.size.y * FSL_COLOR_CHANNELS_RGB,
            "fsl_engine_close().render_internal.screen_buf");
    fsl_mem_arena_free(&mem_arena_sub_data_internal,
            "fsl_engine_close().mem_arena_sub_data_internal");
    fsl_mem_arena_free(&mem_arena_assets_internal,
            "fsl_engine_close().mem_arena_assets_internal");

    fsl_logger_close();
    engine_session_close_internal(&FSL_SESSION);
    fsl_err = fsl_err_temp;
}

u32 fsl_engine_string_get(str *dst, enum fsl_engine_string_index type)
{
    if (!dst)
    {
        LOGERROR(FSL_ERR_POINTER_NULL, 0,
                MSG_POINTER_NULL_ACTION("Get Engine String"));
        return fsl_err;
    }

    switch(type)
    {
        case FSL_ENGINE_STR_INDEX_TITLE:
            snprintf(dst, FSL_ID_CAP, FSL_ENGINE_NAME": %u.%u.%u%s",
                    FSL_ENGINE_VERSION_MAJOR,
                    FSL_ENGINE_VERSION_MINOR,
                    FSL_ENGINE_VERSION_PATCH,
                    FSL_ENGINE_VERSION_BUILD);
            break;

        case FSL_ENGINE_STR_INDEX_VERSION:
            snprintf(dst, FSL_ID_CAP, "%u.%u.%u%s",
                    FSL_ENGINE_VERSION_MAJOR,
                    FSL_ENGINE_VERSION_MINOR,
                    FSL_ENGINE_VERSION_PATCH,
                    FSL_ENGINE_VERSION_BUILD);
            break;

        default:
            fsl_err = FSL_ERR_OUT_OF_BOUNDS;
            break;
    }

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_glfw_init(b8 multisample)
{
    glfwSetErrorCallback(glfw_callback_error);

    if (!glfwInit())
    {
        LOGFATAL(FSL_ERR_GLFW_INIT_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_FATAL("Initialize GLFW"));
        return fsl_err;
    }

    fsl_core.flag.glfw_initialized = 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    if (multisample)
        glfwWindowHint(GLFW_SAMPLES, 4);

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_window_init(const str *title, i32 size_x, i32 size_y)
{
    if (title)
        snprintf(render_internal.title, FSL_ID_CAP, "%s", title);
    else
        fsl_engine_string_get(render_internal.title, FSL_ENGINE_STR_INDEX_TITLE);

    if (size_x)
        render_internal.size.x = fsl_clamp_i32(size_x, FSL_RENDER_WIDTH_MIN, FSL_RENDER_WIDTH_MAX);
    else
        render_internal.size.x = FSL_RENDER_WIDTH_DEFAULT;

    if (size_y)
        render_internal.size.y = fsl_clamp_i32(size_y, FSL_RENDER_HEIGHT_MIN, FSL_RENDER_HEIGHT_MAX);
    else
        render_internal.size.y = FSL_RENDER_HEIGHT_DEFAULT;

    render_internal.window = glfwCreateWindow(render_internal.size.x, render_internal.size.y,
                render_internal.title, NULL, NULL);

    if (!render_internal.window)
    {
        LOGFATAL(FSL_ERR_WINDOW_INIT_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_FATAL("Initialize Window or OpenGL Context"));
        return fsl_err;
    }

    glfwMakeContextCurrent(render_internal.window);
    glfwSetWindowSizeLimits(render_internal.window,
            FSL_RENDER_WIDTH_MIN, FSL_RENDER_HEIGHT_MIN,
            FSL_RENDER_WIDTH_MAX, FSL_RENDER_HEIGHT_MAX);

    if (render_internal.size.x && render_internal.size.y)
    {
        render_internal.ndc_scale.x = 2.0f / render_internal.size.x;
        render_internal.ndc_scale.y = 2.0f / render_internal.size.y;
    }

    if (fsl_mem_alloc((void*)&render_internal.screen_buf,
                render_internal.size.x * render_internal.size.y * FSL_COLOR_CHANNELS_RGB,
                "fsl_window_init().render_internal.screen_buf") != FSL_ERR_SUCCESS)
        return fsl_err;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

u32 fsl_glad_init(void)
{
    str str_engine_version[FSL_ID_CAP] = {0};
    int gl_version = gladLoadGL(glfwGetProcAddress);
    int gl_version_major = 0;
    int gl_version_minor = 0;

    fsl_engine_string_get(str_engine_version, FSL_ENGINE_STR_INDEX_VERSION);

    if (!gl_version)
    {
        LOGFATAL(FSL_ERR_GLAD_INIT_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_FATAL("Initialize GLAD"));
        return fsl_err;
    }

    gl_version_major = GLAD_VERSION_MAJOR(gl_version);
    gl_version_minor = GLAD_VERSION_MINOR(gl_version);

    if (!GLAD_GL_VERSION_4_3)
    {
        LOGFATAL(FSL_ERR_GL_VERSION_NOT_SUPPORT,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_GL_VERSION_NOT_SUPPORT(gl_version_major, gl_version_minor));
        return fsl_err;
    }

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            fsl_logger_stringf(FSL_ENGINE_NAME ":  %s\n", str_engine_version));

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            fsl_logger_stringf("OpenGL:         %s\n", glGetString(GL_VERSION)));

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            fsl_logger_stringf("GLSL:           %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION)));

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            fsl_logger_stringf("Vendor:         %s\n", glGetString(GL_VENDOR)));

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            fsl_logger_stringf("Renderer:       %s\n", glGetString(GL_RENDERER)));

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;
}

fsl_render *fsl_render_get(void)
{
    return &render_internal;
}

void fsl_request_mouse_delta_skip(void)
{
    fsl_core.request.mouse_delta_skip = TRUE;
}

void fsl_request_screenshot(void)
{
    fsl_core.request.screenshot_take_internal = TRUE;
}

u32 fsl_screenshot_request_respond(const str *dir_screenshots, const str *special_text)
{
    if (fsl_core.request.screenshot_take_internal)
    {
        fsl_core.request.screenshot_take_internal = FALSE;
        return screenshot_take_internal(dir_screenshots, special_text);
    }
    return FSL_ERR_SUCCESS;
}

static u32 screenshot_take_internal(const str *dir_screenshots, const str *special_text)
{
    u64 i = 0;
    str str_time[FSL_TIME_STRING_MAX] = {0};
    str str_special_text[FSL_ID_CAP] = {0};
    str file_name[FSL_PATH_CAP] = {0};
    str file_name_full[FSL_PATH_CAP] = {0};
    str str_dir_screenshots[FSL_PATH_CAP] = {0};

    if (fsl_dir_is_exists(dir_screenshots, FALSE) != FSL_ERR_SUCCESS)
    {
        LOGERROR(FSL_ERR_SCREENSHOT_FAIL,
                FSL_FLAG_LOG_CMD,
                MSG_DIR_NOT_FOUND_ACTION("Take Screenshot", dir_screenshots));
        return fsl_err;
    }

    snprintf(str_dir_screenshots, FSL_PATH_CAP, "%s", dir_screenshots);
    fsl_slash_check(str_dir_screenshots);
    fsl_slash_posix(str_dir_screenshots);

    fsl_time_str_get(str_time, "%F_%H-%M-%S");

    if (special_text[0])
        snprintf(str_special_text, FSL_ID_CAP, "_%s", special_text);

    snprintf(file_name, FSL_PATH_CAP, "%s%s", str_dir_screenshots, str_time);

    for (i = 0; i < FSL_SCREENSHOT_RATE_MAX; ++i)
    {
        snprintf(file_name_full, FSL_PATH_CAP, "%s_%"PRIu64"%s.png", file_name, i, str_special_text);
        if (fsl_file_is_exists(file_name_full, FALSE) != FSL_ERR_SUCCESS)
        {
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, render_internal.size.x, render_internal.size.y,
                    GL_RGB, GL_UNSIGNED_BYTE, render_internal.screen_buf);

            stbi_flip_vertically_on_write(TRUE);
            LOGINFO(FSL_FLAG_LOG_CMD,
                    fsl_logger_stringf("Screenshot: %s\n", file_name_full));

            stbi_write_png(file_name_full, render_internal.size.x, render_internal.size.y, FSL_COLOR_CHANNELS_RGB,
                    render_internal.screen_buf, render_internal.size.x * FSL_COLOR_CHANNELS_RGB);

            fsl_err = FSL_ERR_SUCCESS;
            return fsl_err;
        }
    }

    LOGERROR(FSL_ERR_SCREENSHOT_FAIL,
            FSL_FLAG_LOG_CMD,
            MSG_RATE_LIMIT_EXCEED_ACTION("Take Screenshot"));
    return fsl_err;
}

void fsl_fbo_bind(void)
{
    fsl_core.fbo_bind();
}

static void fbo_bind_func(void)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fsl_core.fbo.fbo);
}

static void fbo_bind_msaa_func(void)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fsl_core.fbo_msaa.fbo);
}

void fsl_fbo_blit(GLuint fbo)
{
    fsl_core.fbo_blit(fbo);
}

static void fbo_blit_func(GLuint fbo)
{
    glUseProgram(fsl_shader_buf[FSL_SHADER_INDEX_UNIT_QUAD].asset.id);
    glBindVertexArray(fsl_mesh_unit_quad.vao);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glBindTexture(GL_TEXTURE_2D, fsl_core.fbo.color_buf);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

static void fbo_blit_msaa_func(GLuint fbo)
{
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fsl_core.fbo_msaa.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fsl_core.fbo.fbo);
    glBlitFramebuffer(0, 0, render_internal.size.x, render_internal.size.y, 0, 0,
            render_internal.size.x, render_internal.size.y, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    glUseProgram(fsl_shader_buf[FSL_SHADER_INDEX_UNIT_QUAD].asset.id);
    glBindVertexArray(fsl_mesh_unit_quad.vao);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glBindTexture(GL_TEXTURE_2D, fsl_core.fbo.color_buf);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}
