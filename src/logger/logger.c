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
 *  @file logger.c
 *
 *  @brief logger.
 */

#include "../common/diagnostics.h"
#include "../common/common_values.h"
#include "../common/config.h"
#include "../common/limits.h"
#include "../common/session.h"
#include "../common/types.h"

#include "../file_io/file_io.h"
#include "../memory/memory.h"

#include "logger.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <inttypes.h>
#include <time.h>

enum fsl_log_message_flag
{
    FSL_FLAG_LOG_TIMESTAMP =    0x0001,
    FSL_FLAG_LOG_DATE =         0x0002,
    FSL_FLAG_LOG_TIME =         0x0004,
    FSL_FLAG_LOG_DATE_TIME =    0x0006,
    FSL_FLAG_LOG_FULL_TIME =    0x0007,
    FSL_FLAG_LOG_TAG =          0x0008,
    FSL_FLAG_LOG_TERM_COLOR =   0x0010
}; /* fsl_log_message_flag */

/* ---- section: declarations ----------------------------------------------- */

fsl_logger_core fsl_log_core = {0};
u32 fsl_log_level_max = FSL_LOG_LEVEL_TRACE;

/**
 *  @brief each log level's log file name.
 *
 *  @internal
 *
 *  @remark initialized in @ref fsl_logger_init().
 */
static str LOG_FILE_NAME[FSL_LOG_LEVEL_COUNT][FSL_ID_CAP] = {0};

/**
 *  @internal
 */
static u32 log_color_tab[FSL_LOG_LEVEL_COUNT + 1] =
{
    FSL_DIAGNOSTIC_COLOR_FATAL,
    FSL_DIAGNOSTIC_COLOR_ERROR,
    FSL_DIAGNOSTIC_COLOR_WARNING,
    FSL_DIAGNOSTIC_COLOR_SUCCESS,
    FSL_DIAGNOSTIC_COLOR_INFO,
    FSL_DIAGNOSTIC_COLOR_DEBUG,
    FSL_DIAGNOSTIC_COLOR_TRACE
};

static str log_tag[][16] =
{
    "FATAL",
    "ERROR",
    "WARNING",
    "SUCCESS",
    "INFO",
    "DEBUG",
    "TRACE"
};

static str *esc_code_none = "";
static str *esc_code_nocolor = "\033[0m";
static str *esc_code_color[FSL_LOG_LEVEL_COUNT] =
{
    "\033[31m",
    "\033[91m",
    "\033[95m",
    "\033[32m",
    "\033[0m",
    "\033[0m",
    "\033[33m"
};

/* ---- section: signatures ------------------------------------------------- */

/**
 *  @internal
 */
static void log_str_get_internal(const str *str_in, str *str_out, u32 flags, b8 verbose,
        u8 level, u32 error_code, const str *src_file, u64 line);

/**
 *  @brief like @ref fsl_dir_is_exists(), but no logging on success, no writing
 *  to log file and no modifying @ref fsl_err. (used for logger dir checks)
 *
 *  @internal
 *
 *  @return non-zero on failure, error codes can be found in @ref diagnostics.h.
 */
static u32 dir_is_exists_internal(const fsl_fs_path *path);

/**
 *  @brief like @ref fsl_file_append(), but no logging on success and no
 *  modifying @ref fsl_err. (used for logger file writes)
 *
 *  @internal
 *
 *  @return non-zero on failure, error codes can be found in @ref diagnostics.h.
 */
static u32 file_append_internal(const fsl_fs_path *path, u64 size, void *buf);

/**
 *  @brief like @ref fsl_time_str_get(), but just for the logger.
 *
 *  @internal
 */
static void time_str_get_internal(str *dst, const str *format);

/**
 *  @internal
 */
static void logger_mem_arena_callback_remap_func(fsl_mem_arena *x, void *data);

/* ---- section: implementation --------------------------------------------- */

u32 fsl_logger_init(int argc, char **argv, u64 flags)
{
    str str_out[FSL_LOGGER_STRING_MAX] = {0};

    snprintf(fsl_log_core.log_dir, FSL_PATH_CAP, "%s%s/",
            FSL_DIR_NAME_LOGS, FSL_SESSION.str_timestamp);

    if (fsl_dir_is_exists(FSL_DIR_NAME_LOGS, FALSE) != FSL_ERR_SUCCESS)
    {
        if (fsl_dir_make(FSL_DIR_NAME_LOGS) != FSL_ERR_SUCCESS)
            return fsl_err;
    }
    if (fsl_dir_is_exists(fsl_log_core.log_dir, FALSE) != FSL_ERR_SUCCESS)
    {
        if (fsl_dir_make(fsl_log_core.log_dir) != FSL_ERR_SUCCESS)
            return fsl_err;
    }

    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_FATAL], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_ERROR);
    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_ERROR], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_ERROR);
    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_WARNING], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_ERROR);
    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_SUCCESS], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_INFO);
    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_INFO], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_INFO);
    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_DEBUG], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_EXTRA);
    snprintf(LOG_FILE_NAME[FSL_LOG_LEVEL_TRACE], FSL_ID_CAP, "%s_%s",
            FSL_SESSION.str_timestamp, FSL_FILE_NAME_LOG_EXTRA);

    if (flags & FSL_FLAG_RELEASE_BUILD)
        fsl_log_level_max = FSL_LOG_LEVEL_INFO;

    if (argc && argc > 2 && argv)
    {
        if (strncmp(argv[2], "logfatal", 8ul) == 0)         fsl_log_level_max = FSL_LOG_LEVEL_FATAL;
        else if (strncmp(argv[2], "logerror", 8ul) == 0)    fsl_log_level_max = FSL_LOG_LEVEL_ERROR;
        else if (strncmp(argv[2], "logwarn", 7ul) == 0)     fsl_log_level_max = FSL_LOG_LEVEL_WARNING;
        else if (strncmp(argv[2], "logsuccess", 7ul) == 0)  fsl_log_level_max = FSL_LOG_LEVEL_SUCCESS;
        else if (strncmp(argv[2], "loginfo", 7ul) == 0)     fsl_log_level_max = FSL_LOG_LEVEL_INFO;
        else if (strncmp(argv[2], "logdebug", 8ul) == 0)    fsl_log_level_max = FSL_LOG_LEVEL_DEBUG;
        else if (strncmp(argv[2], "logtrace", 8ul) == 0)    fsl_log_level_max = FSL_LOG_LEVEL_TRACE;
    }

    if (fsl_mem_arena_init(&fsl_log_core.arena,
                "fsl_logger_init().fsl_log_core.arena") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mem_arena_callback_remap_set(&fsl_log_core.arena,
                logger_mem_arena_callback_remap_func, NULL,
                "fsl_logger_init().fsl_log_core.arena") != FSL_ERR_SUCCESS)
        goto cleanup;

    if (fsl_mem_arena_push(&fsl_log_core.arena, &fsl_log_core.buf,
                FSL_LOGGER_HISTORY_MAX * sizeof(fsl_log_entry),
                "fsl_logger_init().fsl_log_core.buf") != FSL_ERR_SUCCESS)
        goto cleanup;

    fsl_log_core.flag.initialized = TRUE;
    fsl_log_core.flag.gui_open = TRUE;

    fsl_err = FSL_ERR_SUCCESS;
    return fsl_err;

cleanup:

    fsl_err = FSL_ERR_LOGGER_INIT_FAIL;
    log_str_get_internal("Failed to Initialize Logger, Process Aborted", str_out,
            FSL_FLAG_LOG_TAG | FSL_FLAG_LOG_TERM_COLOR,
            TRUE, FSL_LOG_LEVEL_FATAL, FSL_ERR_LOGGER_INIT_FAIL, __BASE_FILE__, __LINE__);
    fprintf(stderr, "%s\n", str_out);
    return fsl_err;
}

void fsl_logger_close(void)
{
    if (!fsl_log_core.flag.initialized)
        return;

    LOGTRACE(0, fsl_logger_stringf("%s\n", "Closing Logger.."));
    fsl_mem_arena_free(&fsl_log_core.arena, "fsl_logger_close().fsl_log_core.arena");

    fsl_log_core.flag.initialized = FALSE;
    fsl_log_core.flag.gui_open = FALSE;
}

void fsl_log_output_func(u32 error_code, u32 flags, const str *src_file, u64 line,
        u8 level, const str *message)
{
    str str_in[FSL_STRING_MAX] = {0};
    str str_out[FSL_LOGGER_STRING_MAX] = {0};
    str path_temp[FSL_PATH_CAP] = {0};
    b8 verbose =    !(flags & FSL_FLAG_LOG_NO_VERBOSE);
    b8 cmd =        (flags & FSL_FLAG_LOG_CMD);
    b8 write_file = !(flags & FSL_FLAG_LOG_NO_FILE);
    fsl_log_entry *log_entry = NULL;

    fsl_err = error_code;

    snprintf(str_in, FSL_STRING_MAX, "%s", message);
    log_str_get_internal(str_in, str_out, FSL_FLAG_LOG_TAG | FSL_FLAG_LOG_TERM_COLOR,
            verbose, level, error_code, src_file, line);
    fprintf(stderr, "%s", str_out);

    if (fsl_log_core.flag.gui_open)
    {
        if (cmd)
            log_str_get_internal(str_in, str_out, 0, FALSE, level, 0, src_file, line);
        else
            log_str_get_internal(str_in, str_out, FSL_FLAG_LOG_TAG | FSL_FLAG_LOG_DATE_TIME,
                    verbose, level, error_code, src_file, line);

        log_entry = &((fsl_log_entry*)fsl_log_core.buf.p)[fsl_log_core.cursor];
        snprintf(log_entry->message, strnlen(str_out, FSL_LOGGER_STRING_MAX), "%s", str_out);
        log_entry->color = log_color_tab[level];
        fsl_log_core.cursor = (fsl_log_core.cursor + 1) % FSL_LOGGER_HISTORY_MAX;
    }

    if (write_file && dir_is_exists_internal(fsl_log_core.log_dir) == FSL_ERR_SUCCESS)
    {
        log_str_get_internal(str_in, str_out, FSL_FLAG_LOG_TAG | FSL_FLAG_LOG_FULL_TIME,
                verbose, level, error_code, src_file, line);
        snprintf(path_temp, FSL_PATH_CAP, "%s%s", fsl_log_core.log_dir, LOG_FILE_NAME[level]);
        file_append_internal(path_temp, strnlen(str_out, FSL_LOGGER_STRING_MAX) * sizeof(str), str_out);
    }
}

static void log_str_get_internal(const str *str_in, str *str_out, u32 flags, b8 verbose,
        u8 level, u32 error_code, const str *src_file, u64 line)
{
    str str_time[FSL_TIME_STRING_MAX] = {0};
    str str_timestamp[FSL_TIME_STRING_MAX] = {0};
    str str_time_full[FSL_TIME_STRING_MAX] = {0};
    str str_tag[24] = {0};
    str str_file[FSL_STRING_MAX] = {0};
    str *str_nocolor = esc_code_none;
    str *str_color = esc_code_none;
    str *trunc = NULL;
    int cursor = 0;

    if (flags & FSL_FLAG_LOG_FULL_TIME)
    {
        if ((flags & FSL_FLAG_LOG_DATE_TIME) == FSL_FLAG_LOG_DATE_TIME)
            time_str_get_internal(str_time, "[%F %T]");
        else if (flags & FSL_FLAG_LOG_DATE)
            time_str_get_internal(str_time, "[%F]");
        else if (flags & FSL_FLAG_LOG_TIME)
            time_str_get_internal(str_time, "[%T]");
        if (flags & FSL_FLAG_LOG_TIMESTAMP)
            snprintf(str_timestamp, FSL_TIME_STRING_MAX, "[%"PRIu64"]", FSL_SESSION.init_time);

        snprintf(str_time_full, FSL_TIME_STRING_MAX, "%s%s ", str_timestamp, str_time);
    }

    if (flags & FSL_FLAG_LOG_TERM_COLOR)
    {
        str_color = esc_code_color[level];
        str_nocolor = esc_code_nocolor;
    }

    if (level <= FSL_LOG_LEVEL_WARNING)
        snprintf(str_tag, 24, "[%s][%"PRIu32"] ", log_tag[level], error_code);
    else if (flags & FSL_FLAG_LOG_TAG)
        snprintf(str_tag, 24, "[%s] ", log_tag[level]);

    if (verbose)
        snprintf(str_file, FSL_STRING_MAX, "[%s:%"PRIu64"] ", src_file, line);

    cursor = snprintf(str_out, FSL_LOGGER_STRING_MAX, "%s%s%s%s%s%s",
            str_color, str_time_full, str_tag, str_file, str_in, str_nocolor);

    if (cursor >= FSL_LOGGER_STRING_MAX - 1)
    {
        trunc = str_out + FSL_LOGGER_STRING_MAX - 4;
        snprintf(trunc, 4, "...");
    }
}

str *fsl_logger_stringf(const str *format, ...)
{
    static str buf[FSL_STRINGF_BUFFERS_MAX][FSL_STRING_MAX] = {0};
    static u64 index = 0;
    str *string = buf[index];
    __builtin_va_list args = {0};

    va_start(args, format);
    vsnprintf(string, FSL_STRING_MAX, format, args);
    va_end(args);

    index = (index + 1) % FSL_STRINGF_BUFFERS_MAX;
    return string;
}

u32 dir_is_exists_internal(const fsl_fs_path *path)
{
    struct stat stats;
    if (stat(path, &stats) == 0)
    {
        if (S_ISDIR(stats.st_mode))
            return FSL_ERR_SUCCESS;
        else return FSL_ERR_IS_NOT_DIR;
    }
    return FSL_ERR_DIR_NOT_FOUND;
}

u32 file_append_internal(const fsl_fs_path *path, u64 size, void *buf)
{
    FILE *file = NULL;
    if ((file = fopen(path, "ab")) == NULL)
        return FSL_ERR_FILE_OPEN_FAIL;
    fwrite(buf, 1, size, file);
    fclose(file);
    return FSL_ERR_SUCCESS;
}

void time_str_get_internal(str *dst, const str *format)
{
    struct timespec ts;
    struct tm *time_metadata = {0};
    clock_gettime(CLOCK_REALTIME, &ts);
    time_metadata = localtime(&ts.tv_sec);
    strftime(dst, FSL_TIME_STRING_MAX, format, time_metadata);
}

static void logger_mem_arena_callback_remap_func(fsl_mem_arena *x, void *data)
{
    (void)x;
    (void)data;
    fsl_mem_handle_cache(&fsl_log_core.buf);
}
