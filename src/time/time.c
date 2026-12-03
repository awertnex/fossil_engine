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
 *  @file time.c
 *
 *  @brief limit framerate, set timer and get time window.
 */

#include "../common/config.h"

#include "../math/math.h"

#include "time.h"

b8 fsl_is_in_time_window(u64 *t, u64 interval, u64 curr)
{
    if (!*t || curr - *t >= interval)
    {
        *t = curr;
        return TRUE;
    }
    return FALSE;
}

b8 fsl_on_time_interval(u64 *t, u64 interval, u64 curr)
{
    i64 diff = 0;

    if (!interval)
        return TRUE;

    diff = (i64)(curr - *t);
    if (diff < (i64)interval)
        return FALSE;

    if (diff > (i64)(interval * 2))
        *t = curr;
    else
        *t += interval;

    return TRUE;
}

void fsl_framerate_limit(u64 target_fps, u64 curr)
{
    static u64 t = 0;

    if (!target_fps)
    {
        t = curr;
        return;
    }

    t += FSL_SEC2NSEC / fsl_clamp_u64(target_fps, FSL_TARGET_FPS_MIN, FSL_TARGET_FPS_MAX);

    if (curr < t)
        fsl_sleep_nsec(t - curr);
    else t = curr;
}
