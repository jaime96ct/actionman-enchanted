// SPDX-License-Identifier: GPL-3.0-or-later
// Only existing folders below the internal data or USB mount, never their roots.
#pragma once
static int destination_ok(const char *path) {
    if (!path || strlen(path) >= 240) return 0;
    const char *part;
    if (!strncmp(path, "/data/", 6)) part = path + 6;
    else if (!strncmp(path, "/mnt/usb", 8) && path[8] >= '0' && path[8] <= '7' && path[9] == '/')
        part = path + 10;
    else return 0;
    while (part) {
        if (!*part || *part == '.' || *part == '/') return 0;
        const char *end = strchr(part, '/');
        for (const char *c=part; *c && c!=end; c++)
            if (*c=='\\' || (unsigned char)*c<32) return 0;
        part=end ? end+1 : NULL;
    }
    struct stat st;
    return stat(path,&st)==0 && S_ISDIR(st.st_mode);
}
