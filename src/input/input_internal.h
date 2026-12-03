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
 *  @file input_internal.h
 *
 *  @brief input module internal definitions.
 *
 *  @internal
 */

#ifndef FSL_INPUT_INTERNAL_H
#define FSL_INPUT_INTERNAL_H

#include "../common/types.h"

#include "input.h"

typedef enum fsl_input_state
{
    STATE_INPUT_IDLE,
    STATE_INPUT_PRESS,
    STATE_INPUT_HOLD,
    STATE_INPUT_RELEASE,
    STATE_INPUT_LISTEN_DOUBLE,
    STATE_INPUT_PRESS_DOUBLE,
    STATE_INPUT_HOLD_DOUBLE,
    STATE_INPUT_RELEASE_DOUBLE
} fsl_input_state;

enum mod_key_flag
{
    FLAG_MOD_KEY_LEFT_SHIFT = 0x01,
    FLAG_MOD_KEY_LEFT_CONTROL = 0x02,
    FLAG_MOD_KEY_LEFT_ALT = 0x04,
    FLAG_MOD_KEY_LEFT_SUPER = 0x08,
    FLAG_MOD_KEY_RIGHT_SHIFT = 0x10,
    FLAG_MOD_KEY_RIGHT_CONTROL = 0x20,
    FLAG_MOD_KEY_RIGHT_ALT = 0x40,
    FLAG_MOD_KEY_RIGHT_SUPER = 0x80
}; /* mod_key_flag */

extern u32 key_code_tab_internal[FSL_KEY_CODES_MAX];
extern str *key_code_name_internal[FSL_KEY_CODES_MAX];

/**
 *  @brief like @ref fsl_key_bind_init(), but quiet.
 *
 *  @internal
 *
 *  @param code a keyboard key or mouse button.
 *  @param shift left or right shift.
 *  @param ctrl left or right ctrl.
 *  @param alt left or right alt.
 *  @param super left or right super.
 */
fsl_key_bind key_bind_init_internal(fsl_key_code code,
        fsl_mod_key shift, fsl_mod_key ctrl, fsl_mod_key alt, fsl_mod_key super);

/**
 *  @brief update mouse movement.
 *
 *  @internal
 *
 *  updates parameters at @ref fsl_render.mouse_pos and
 *  @ref fsl_render.mouse_delta of the currently bound @ref fsl_render.
 *
 *  @remark called automatically from @ref fsl_engine_is_running().
 */
void input_mouse_movement_update_internal(void);

/**
 *  @brief update internal mouse and key events: press, double-press, hold and
 *  release.
 *
 *  @internal
 *
 *  @remark called automatically from @ref fsl_engine_is_running().
 */
void input_events_update_internal(void);

#endif /* FSL_INPUT_INTERNAL_H */
