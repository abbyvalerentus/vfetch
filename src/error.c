/* SPDX-License-Identifier: Unlicense */

#include "error.h"

enum {
  K_EXIT_OK = 0,
  K_EXIT_USAGE = 64,
  K_EXIT_DATAERR = 65,
  K_EXIT_UNAVAILABLE = 69,
  K_EXIT_SOFTWARE = 70,
  K_EXIT_OSERR = 71,
  K_EXIT_IOERR = 74,
};

int result_exit_code(AppResult err) {
  switch (err) {
    case APP_SUCCESS:
    case APP_SUCCESS_EXIT_EARLY:
      return K_EXIT_OK;
    case APP_ERROR_INVALID_ARGUMENT:
      return K_EXIT_USAGE;
    case APP_ERROR_FILE_IO:
    case APP_ERROR_MKDIR_FAILED:
    case APP_ERROR_STAT_FAILED:
    case APP_ERROR_PATH_FAILED:
      return K_EXIT_IOERR;
    case APP_ERROR_VIDEO_OPEN_FAILED:
    case APP_ERROR_AV_STREAM_INFO:
    case APP_ERROR_MEDIA_STREAM_NOT_FOUND:
    case APP_ERROR_MEDIA_DECODE:
    case APP_ERROR_MEDIA_FILTER:
    case APP_ERROR_MEDIA_SEEK:
    case APP_ERROR_MEDIA_RESAMPLE:
    case APP_ERROR_CACHE_INVALID:
      return K_EXIT_DATAERR;
    case APP_ERROR_EXEC_FAILED:
    case APP_ERROR_COMMAND_FAILED:
    case APP_ERROR_AUDIO_DEVICE:
      return K_EXIT_UNAVAILABLE;
    case APP_ERROR_MEMORY_ALLOCATION:
    case APP_ERROR_PIPE_CREATION:
    case APP_ERROR_FORK_FAILED:
    case APP_ERROR_WAITPID_FAILED:
    case APP_ERROR_THREAD_CREATION:
    case APP_ERROR_MUTEX_INIT:
    case APP_ERROR_MMAP_FAILED:
      return K_EXIT_OSERR;
    case APP_ERROR_RENDER_CONFIG:
    default:
      return K_EXIT_SOFTWARE;
  }
}
