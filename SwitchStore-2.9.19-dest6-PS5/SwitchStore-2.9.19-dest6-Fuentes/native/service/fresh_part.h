/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef FRESH_PART_H
#define FRESH_PART_H
#include <unistd.h>
#include <errno.h>
/* Remove only the new worker's exact app-owned temporary path. A failure
   other than "not found" must stop that worker, never append to stale data. */
static int fresh_part(const char *path) {
    if (unlink(path) == 0) return 1;
    return errno == ENOENT ? 0 : -1;
}
#endif
