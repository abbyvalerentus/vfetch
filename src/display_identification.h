/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_DISPLAY_IDENTIFICATION_H
#define SRC_DISPLAY_IDENTIFICATION_H

#include <stddef.h>
#include <stdint.h>
#include "support.h"

unsigned int read_display_identification(StringBuffer *name,
                                         const uint8_t *bytes,
                                         size_t length);

#endif /* SRC_DISPLAY_IDENTIFICATION_H */
