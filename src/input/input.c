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
 *  @file input.c
 *
 *  @brief keyboard and mouse input handling.
 */

#include "../common/diagnostics.h"
#include "../common/limits.h"
#include "../common/types.h"

#include "../engine/engine.h"
#include "../logger/logger.h"
#include "../logger/logger_messages_internal.h"
#include "../math/vector.h"
#include "../time/time.h"

#include "input.h"
#include "input_internal.h"

#include <stdio.h>

/**
 *  @internal
 */
static fsl_input_state input_state_internal[FSL_KEY_CODES_MAX] = {0};

fsl_key_bind fsl_key_bind_init(fsl_key_code code,
        fsl_mod_key shift, fsl_mod_key ctrl, fsl_mod_key alt, fsl_mod_key super)
{
    fsl_key_bind bind = {0};
    str str_bind[FSL_ID_CAP] = {0};
    str str_mod[4][FSL_ID_CAP] = {0};

    snprintf(str_bind, FSL_ID_CAP, "%u", code);
    if (code >= FSL_KEY_CODES_MAX)
    {
        LOGERROR(FSL_ERR_OUT_OF_BOUNDS,
                FSL_FLAG_LOG_NO_VERBOSE,
                MSG_ACTION_SUBJECT_REASON_ERROR("Initialize Key Bind", str_bind, "Out of Bounds"));
        return bind;
    }

    snprintf(str_bind, FSL_ID_CAP, "%s", key_code_name_internal[code]);

    bind.code = code;

    switch (shift)
    {
        case FSL_SHIFT_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_SHIFT;
            snprintf(str_mod[0], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_LEFT_SHIFT]);
            break;

        case FSL_SHIFT_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_SHIFT;
            snprintf(str_mod[0], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_RIGHT_SHIFT]);
            break;
    }

    switch (ctrl)
    {
        case FSL_CONTROL_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_CONTROL;
            snprintf(str_mod[1], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_LEFT_CONTROL]);
            break;

        case FSL_CONTROL_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_CONTROL;
            snprintf(str_mod[1], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_RIGHT_CONTROL]);
            break;
    }

    switch (alt)
    {
        case FSL_ALT_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_ALT;
            snprintf(str_mod[2], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_LEFT_ALT]);
            break;

        case FSL_ALT_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_ALT;
            snprintf(str_mod[2], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_RIGHT_ALT]);
            break;
    }

    switch (super)
    {
        case FSL_SUPER_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_SUPER;
            snprintf(str_mod[3], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_LEFT_SUPER]);
            break;

        case FSL_SUPER_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_SUPER;
            snprintf(str_mod[3], FSL_ID_CAP, " + %s", key_code_name_internal[FSL_KEY_RIGHT_SUPER]);
            break;
    }

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE,
            MSG_INPUT_KEY_BIND_INIT(str_bind, str_mod[0], str_mod[1], str_mod[2], str_mod[3]));

    return bind;
}

fsl_key_bind key_bind_init_internal(fsl_key_code code,
        fsl_mod_key shift, fsl_mod_key ctrl, fsl_mod_key alt, fsl_mod_key super)
{
    fsl_key_bind bind = {0};

    bind.code = code;

    switch (shift)
    {
        case FSL_SHIFT_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_SHIFT;
            break;

        case FSL_SHIFT_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_SHIFT;
            break;
    }

    switch (ctrl)
    {
        case FSL_CONTROL_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_CONTROL;
            break;

        case FSL_CONTROL_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_CONTROL;
            break;
    }

    switch (alt)
    {
        case FSL_ALT_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_ALT;
            break;

        case FSL_ALT_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_ALT;
            break;
    }

    switch (super)
    {
        case FSL_SUPER_LEFT:
            bind.mod |= FLAG_MOD_KEY_LEFT_SUPER;
            break;

        case FSL_SUPER_RIGHT:
            bind.mod |= FLAG_MOD_KEY_RIGHT_SUPER;
            break;
    }

    return bind;
}

b8 fsl_is_mouse_press(fsl_key_bind button)
{
    b8 result = input_state_internal[button.code] == STATE_INPUT_PRESS;
    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Mouse Button [%s][code: %u] Pressed\n", key_code_name_internal[button.code], key_code_tab_internal[button.code]));
    return result;
}

b8 fsl_is_mouse_hold(fsl_key_bind button)
{
    b8 result = input_state_internal[button.code] == STATE_INPUT_HOLD;
    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Mouse Button [%s][code: %u] Held\n", key_code_name_internal[button.code], key_code_tab_internal[button.code]));
    return result;
}

b8 fsl_is_mouse_release(fsl_key_bind button)
{
    b8 result = input_state_internal[button.code] == STATE_INPUT_RELEASE;
    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Mouse Button [%s][code: %u] Released\n", key_code_name_internal[button.code], key_code_tab_internal[button.code]));
    return result;
}

b8 fsl_is_key_press(fsl_key_bind key)
{
    b8 result = TRUE;

    if (
            input_state_internal[key.code] != STATE_INPUT_PRESS &&
            input_state_internal[key.code] != STATE_INPUT_PRESS_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_SHIFT) &&
            input_state_internal[FSL_KEY_LEFT_SHIFT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_SHIFT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_CONTROL) &&
            input_state_internal[FSL_KEY_LEFT_CONTROL] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_CONTROL] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_ALT) &&
            input_state_internal[FSL_KEY_LEFT_ALT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_ALT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_SUPER) &&
            input_state_internal[FSL_KEY_LEFT_SUPER] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_SUPER] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_SHIFT) &&
            input_state_internal[FSL_KEY_RIGHT_SHIFT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_SHIFT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_CONTROL) &&
            input_state_internal[FSL_KEY_RIGHT_CONTROL] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_CONTROL] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_ALT) &&
            input_state_internal[FSL_KEY_RIGHT_ALT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_ALT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_SUPER) &&
            input_state_internal[FSL_KEY_RIGHT_SUPER] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_SUPER] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Keyboard Key [%s][code: %u] Pressed\n", key_code_name_internal[key.code], key_code_tab_internal[key.code]));
    return result;
}

b8 fsl_is_key_press_double(fsl_key_bind key)
{
    b8 result = input_state_internal[key.code] == STATE_INPUT_PRESS_DOUBLE;
    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Keyboard Key [%s][code: %u] Double-Pressed\n", key_code_name_internal[key.code], key_code_tab_internal[key.code]));
    return result;
}

b8 fsl_is_key_hold(fsl_key_bind key)
{
    b8 result = TRUE;

    if (
            input_state_internal[key.code] != STATE_INPUT_HOLD &&
            input_state_internal[key.code] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_SHIFT) &&
            input_state_internal[FSL_KEY_LEFT_SHIFT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_SHIFT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_CONTROL) &&
            input_state_internal[FSL_KEY_LEFT_CONTROL] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_CONTROL] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_ALT) &&
            input_state_internal[FSL_KEY_LEFT_ALT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_ALT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_LEFT_SUPER) &&
            input_state_internal[FSL_KEY_LEFT_SUPER] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_LEFT_SUPER] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_SHIFT) &&
            input_state_internal[FSL_KEY_RIGHT_SHIFT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_SHIFT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_CONTROL) &&
            input_state_internal[FSL_KEY_RIGHT_CONTROL] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_CONTROL] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_ALT) &&
            input_state_internal[FSL_KEY_RIGHT_ALT] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_ALT] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (
            (key.mod & FLAG_MOD_KEY_RIGHT_SUPER) &&
            input_state_internal[FSL_KEY_RIGHT_SUPER] != STATE_INPUT_HOLD &&
            input_state_internal[FSL_KEY_RIGHT_SUPER] != STATE_INPUT_HOLD_DOUBLE)
        result = FALSE;

    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Keyboard Key [%s][code: %u] Held\n", key_code_name_internal[key.code], key_code_tab_internal[key.code]));
    return result;
}

b8 fsl_is_key_release(fsl_key_bind key)
{
    b8 result =
        input_state_internal[key.code] == STATE_INPUT_RELEASE ||
        input_state_internal[key.code] == STATE_INPUT_RELEASE_DOUBLE;
    if (result)
        LOGTRACE(FSL_FLAG_LOG_NO_VERBOSE,
                fsl_logger_stringf("Keyboard Key [%s][code: %u] Released\n", key_code_name_internal[key.code], key_code_tab_internal[key.code]));
    return
        input_state_internal[key.code] == STATE_INPUT_RELEASE ||
        input_state_internal[key.code] == STATE_INPUT_RELEASE_DOUBLE;
}

void input_mouse_movement_update_internal(void)
{
    static v2f64 mouse_last = {0};

    glfwGetCursorPos(render_internal.window,
            &render_internal.mouse_pos.x, &render_internal.mouse_pos.y);
    render_internal.mouse_delta.x = render_internal.mouse_pos.x - mouse_last.x;
    render_internal.mouse_delta.y = render_internal.mouse_pos.y - mouse_last.y;
    mouse_last = render_internal.mouse_pos;
}

void input_events_update_internal(void)
{
    u64 time_start = render_internal.time;
    static u64 double_press_time_interval = (u64)(FSL_DOUBLE_PRESS_TIME_INTERVAL * FSL_SEC2NSEC);
    static u64 input_code_time_start[FSL_KEY_CODES_MAX] = {0};
    b8 key_press = FALSE;
    b8 key_release = FALSE;
    b8 mouse_press = FALSE;
    b8 mouse_release = FALSE;
    u32 i = 0;
    u32 end_keyboard_key = FSL_KEYBOARD_KEYS_MAX;
    u32 end_mouse_button = FSL_KEYBOARD_KEYS_MAX + FSL_MOUSE_BUTTONS_MAX;

    /* ---- listen keyboard input ------------------------------------------- */

    for (; i < end_keyboard_key; ++i)
    {
        key_press = glfwGetKey(render_internal.window, key_code_tab_internal[i]) == GLFW_PRESS;
        key_release = glfwGetKey(render_internal.window, key_code_tab_internal[i]) == GLFW_RELEASE;

        if (key_press)
        {
            if (input_state_internal[i] == STATE_INPUT_IDLE)
            {
                input_state_internal[i] = STATE_INPUT_PRESS;
                input_code_time_start[i] = time_start;
                continue;
            }
            else if (input_state_internal[i] == STATE_INPUT_LISTEN_DOUBLE)
            {
                if (time_start - input_code_time_start[i] <= double_press_time_interval)
                    input_state_internal[i] = STATE_INPUT_PRESS_DOUBLE;
                else
                {
                    input_state_internal[i] = STATE_INPUT_PRESS;
                    input_code_time_start[i] = time_start;
                }
                continue;
            }
        }
        else if (key_release)
        {
            if (input_state_internal[i] == STATE_INPUT_PRESS ||
                    input_state_internal[i] == STATE_INPUT_HOLD)
            {
                input_state_internal[i] = STATE_INPUT_RELEASE;
                continue;
            }
            else if (input_state_internal[i] == STATE_INPUT_PRESS_DOUBLE ||
                    input_state_internal[i] == STATE_INPUT_HOLD_DOUBLE)
            {
                input_state_internal[i] = STATE_INPUT_RELEASE_DOUBLE;
                continue;
            }
        }

        if (input_state_internal[i] == STATE_INPUT_PRESS)
            input_state_internal[i] = STATE_INPUT_HOLD;
        else if (input_state_internal[i] == STATE_INPUT_RELEASE)
            input_state_internal[i] = STATE_INPUT_LISTEN_DOUBLE;

        if (input_state_internal[i] == STATE_INPUT_PRESS_DOUBLE)
            input_state_internal[i] = STATE_INPUT_HOLD_DOUBLE;
        else if (input_state_internal[i] == STATE_INPUT_RELEASE_DOUBLE)
            input_state_internal[i] = STATE_INPUT_IDLE;
    }

    /* ---- listen mouse input ---------------------------------------------- */

    for (; i < end_mouse_button; ++i)
    {
        mouse_press = glfwGetMouseButton(render_internal.window, key_code_tab_internal[i]) == GLFW_PRESS;
        mouse_release = glfwGetMouseButton(render_internal.window, key_code_tab_internal[i]) == GLFW_RELEASE;
        if (mouse_press)
        {
            if (input_state_internal[i] == STATE_INPUT_IDLE)
            {
                input_state_internal[i] = STATE_INPUT_PRESS;
                input_code_time_start[i] = time_start;
                continue;
            }
            else if (input_state_internal[i] == STATE_INPUT_LISTEN_DOUBLE)
            {
                if (time_start - input_code_time_start[i] <= double_press_time_interval)
                    input_state_internal[i] = STATE_INPUT_PRESS_DOUBLE;
                else
                {
                    input_state_internal[i] = STATE_INPUT_PRESS;
                    input_code_time_start[i] = time_start;
                }
                continue;
            }
        }
        else if (mouse_release)
        {
            if (input_state_internal[i] == STATE_INPUT_PRESS ||
                    input_state_internal[i] == STATE_INPUT_HOLD)
            {
                input_state_internal[i] = STATE_INPUT_RELEASE;
                continue;
            }
            else if (input_state_internal[i] == STATE_INPUT_PRESS_DOUBLE ||
                    input_state_internal[i] == STATE_INPUT_HOLD_DOUBLE)
            {
                input_state_internal[i] = STATE_INPUT_RELEASE_DOUBLE;
                continue;
            }
        }

        if (input_state_internal[i] == STATE_INPUT_PRESS)
            input_state_internal[i] = STATE_INPUT_HOLD;
        else if (input_state_internal[i] == STATE_INPUT_RELEASE)
            input_state_internal[i] = STATE_INPUT_LISTEN_DOUBLE;

        if (input_state_internal[i] == STATE_INPUT_PRESS_DOUBLE)
            input_state_internal[i] = STATE_INPUT_HOLD_DOUBLE;
        else if (input_state_internal[i] == STATE_INPUT_RELEASE_DOUBLE)
            input_state_internal[i] = STATE_INPUT_IDLE;
    }
}
