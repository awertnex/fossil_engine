#include "deps/fossil/common/session.h"
#include "deps/fossil/common/limits.h"
#include "deps/fossil/assets/assets.h"
#include "deps/fossil/file_io/file_io.h"
#include "deps/fossil/logger/logger.h"
#include "deps/fossil/math/math.h"
#include "deps/fossil/memory/memory.h"
#include "deps/fossil/physics/transform.h"
#include "deps/fossil/string/string.h"
#include "deps/fossil/time/time.h"

#include "chunking/chunking.h"
#include "gui/gui_menus.h"
#include "terrain/terrain.h"

#include "h/config_internal.h"
#include "h/common.h"
#include "h/diagnostics.h"
#include "h/dir.h"
#include "h/main.h"
#include "h/world.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

world_info world = {0};

u32 world_init(str *name, u64 seed, hhc_player *p)
{
    if (core.flag.world_loaded)
        return *GAME_ERR;

    world_dir_init(name);
    if (*GAME_ERR != FSL_ERR_SUCCESS && *GAME_ERR != HHC_ERR_WORLD_EXISTS)
        return *GAME_ERR;

    if (world_load(&world, name, seed) != FSL_ERR_SUCCESS)
        return *GAME_ERR;

    if (chunking_init(&p->ch_delta) != FSL_ERR_SUCCESS)
        return *GAME_ERR;

    player_set_spawn(p, 8, 8, 8);
    player_spawn(p, TRUE);

    core.flag.hud = TRUE;
    core.flag.world_loaded = TRUE;
    gui_request_menu_open(MENU_ID_NONE);

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;
}

u32 world_dir_init(const str *world_name)
{
    str string[FSL_PATH_CAP] = {0};
    u32 i = 0;

    if (!strlen(world_name))
    {
        LOGERROR(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "World Name Cannot Be Empty\n");
        return *GAME_ERR;
    }

    if (!strlen(world_name))
    {
        *GAME_ERR = FSL_ERR_POINTER_NULL;
        return *GAME_ERR;
    }

    if (fsl_dir_is_exists(FSL_SESSION.bin_root, TRUE) != FSL_ERR_SUCCESS)
    {
        LOGERROR(HHC_ERR_WORLD_CREATION_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                fsl_logger_stringf("Failed to Create World '%s', Root Directory Not Found\n", world_name));
        return *GAME_ERR;
    }

    if (fsl_dir_is_exists(GAME_DIR_NAME_WORLDS, TRUE) != FSL_ERR_SUCCESS)
    {
        LOGERROR(HHC_ERR_WORLD_CREATION_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                fsl_logger_stringf("Failed to Create World '%s', World Directory Not Found\n", world_name));
        return *GAME_ERR;
    }

    snprintf(string, FSL_PATH_CAP, GAME_DIR_NAME_WORLDS"%s", world_name);
    fsl_slash_check(string);
    fsl_slash_posix(string);

    if (fsl_dir_is_exists(string, FALSE) == FSL_ERR_SUCCESS)
    {
        snprintf(world.path, FSL_PATH_CAP, "%s", string);
        *GAME_ERR = HHC_ERR_WORLD_EXISTS;
        return *GAME_ERR;
    }

    fsl_dir_make(string);
    snprintf(world.path, FSL_PATH_CAP, "%s", string);

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
            fsl_logger_stringf("Creating World Directories '%s'..\n", world.path));

    for (i = 0; i < DIR_WORLD_COUNT; ++i)
    {
        snprintf(string, FSL_PATH_CAP, "%s%s", world.path, DIR_WORLD[i]);
        fsl_dir_make(string);
        if (*GAME_ERR != FSL_ERR_SUCCESS && *GAME_ERR != FSL_ERR_DIR_EXISTS)
            return *GAME_ERR;
    }

    LOGDEBUG(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
            fsl_logger_stringf("World Created '%s'\n", world_name));

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;
}

u32 world_load(world_info *world, const str *world_name, u64 seed)
{
    str string[2][FSL_PATH_CAP] = {0};
    str *file_contents = NULL;
    u64 file_len = 0;

    if (!strlen(world_name))
    {
        LOGERROR(FSL_ERR_POINTER_NULL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                "Failed to Load World, World Name Empty\n");
        return *GAME_ERR;
    }

    if (fsl_dir_is_exists(FSL_SESSION.bin_root, TRUE) != FSL_ERR_SUCCESS)
    {
        LOGERROR(HHC_ERR_WORLD_CREATION_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                fsl_logger_stringf("Failed to Load World '%s', Root Directory Not Found\n", world_name));
        return *GAME_ERR;
    }

    if (fsl_dir_is_exists(GAME_DIR_NAME_WORLDS, TRUE) != FSL_ERR_SUCCESS)
    {
        LOGERROR(HHC_ERR_WORLD_CREATION_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                fsl_logger_stringf("Failed to Load World '%s', Directory '"GAME_DIR_NAME_WORLDS"' Not Found\n", world_name));
        return *GAME_ERR;
    }

    snprintf(string[0], FSL_PATH_CAP, GAME_DIR_NAME_WORLDS"%s", world_name);
    if (fsl_dir_is_exists(string[0], TRUE) != FSL_ERR_SUCCESS)
    {
        LOGERROR(HHC_ERR_WORLD_CREATION_FAIL,
                FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
                fsl_logger_stringf("Failed to Load World '%s', World Not Found\n", world_name));
        return *GAME_ERR;
    }

    terrain_init();

    /* ---- metadata i'll get back to, TODO: load other world metadata ------ */

    world->id = 0;

    snprintf(world->name, FSL_ID_CAP, "%s", world_name);

    world->type = 0;

    /* ---- world seed ------------------------------------------------------ */

    snprintf(string[0], FSL_PATH_CAP, GAME_DIR_NAME_WORLDS"%s/"GAME_FILE_NAME_WORLD_METADATA,
            world_name);
    if (fsl_file_is_exists(string[0], FALSE) == FSL_ERR_SUCCESS)
    {
        file_len = fsl_file_contents_get(string[0], (void*)&file_contents, TRUE);
        if (*GAME_ERR != FSL_ERR_SUCCESS || !file_contents)
            return *GAME_ERR;
        fsl_str_to_u64(file_contents, &seed);
        fsl_mem_free((void*)&file_contents, file_len, "world_load().file_contents");
    }
    else
    {
        if (!seed)
            seed = fsl_rand_u64(fsl_time_raw_nsec_get());

        fsl_u64_to_str(string[1], FSL_ID_CAP, seed);
        if (fsl_file_write(string[0], strlen(string[1]),
                    &string[1], TRUE, TRUE) != FSL_ERR_SUCCESS)
            return *GAME_ERR;
    }

    world->seed = seed;

    /* ---- TODO: load the rest of world metadata --------------------------- */

    world->tick_start = 12000;
    world->days = 0;

    world->physics_material = fsl_physics_material_init(0.0, 0.0, 0.0,
                WORLD_DRAG_AIR, WORLD_DRAG_AIR, WORLD_DRAG_AIR, 0.0);
    world->gravity.z = -FSL_GRAVITY;

    /* ---- other stuff ----------------------------------------------------- */

    LOGINFO(FSL_FLAG_LOG_NO_VERBOSE | FSL_FLAG_LOG_CMD,
            fsl_logger_stringf("World Loaded '%s'\n", world_name));

    *GAME_ERR = FSL_ERR_SUCCESS;
    return *GAME_ERR;
}

void world_update(hhc_player *p)
{
    /* player camera shouldn't move when a menu is open,
     * so we pass this to the camera function.
     */
    b8 should_the_mouse_move_the_3d_camera = !gui_menu_id_get() && !core.flag.super_debug && !(p->flag & FLAG_PLAYER_DEAD);

    world.tick = world.tick_start + (u64)((f64)render->time * FSL_NSEC2SEC * WORLD_TICK_SPEED);
    world.days = world.tick / SET_DAY_TICKS_MAX;

    player_update(p, 1.0 - exp(-1.0 * render->time_delta_f));
    player_camera_movement_update(p, render->mouse_delta, should_the_mouse_move_the_3d_camera);

    if (MODE_INTERNAL_LOAD_CHUNKS &&
            fsl_dir_is_exists(fsl_stringf("%s"GAME_DIR_WORLD_NAME_CHUNKS,
                    world.path), TRUE) == FSL_ERR_SUCCESS)
        chunking_update(p->ch, &p->ch_delta, p->hit);
    player_target_update(p);

    fsl_projection_perspective_update(p->camera_hud, &p->camera_hud.projection, FALSE);
    fsl_projection_perspective_update(p->camera_ui, &p->camera_ui.projection, FALSE);
}
