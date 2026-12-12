/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__ARGS_H
#define SRC__ARGS_H

#include <stdio.h>
#include "config.h"
#include "error.h"

AppResult initialize_arguments(ProgramOptions *args, FILE *diagnostics);
void cleanup_arguments(ProgramOptions *args);
void print_usage(FILE *output, int argc, const char *argv[]);
AppResult parse_arguments(int argc, const char *argv[], ProgramOptions *args);

#endif /* SRC__ARGS_H */
