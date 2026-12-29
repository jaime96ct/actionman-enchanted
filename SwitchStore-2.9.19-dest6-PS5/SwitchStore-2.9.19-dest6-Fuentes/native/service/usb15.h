// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
// Probe the console's existing USB path directly. Never create /mnt/usb0.
// A successful probe demonstrates write access, not the physical device identity.
static const char *usb16_check(const char *mount,const char *dir,int id){
    struct stat st;
    if(stat(mount,&st)!=0)return "stat USB";
    if(!S_ISDIR(st.st_mode)){errno=ENOTDIR;return "tipo USB";}
    if(lstat(dir,&st)!=0){
        if(errno!=ENOENT)return "lstat temporal";
        if(mkdir(dir,0755)!=0 && errno!=EEXIST)return "mkdir temporal";
        if(lstat(dir,&st)!=0)return "lstat tras mkdir";
    }
    if(!S_ISDIR(st.st_mode)){errno=ENOTDIR;return "tipo temporal";}
    char path[512];
    int len=snprintf(path,sizeof path,"%s/check16-%d-%lld.tmp",dir,id,(long long)now_ms());
    if(len<0 || (size_t)len>=sizeof path){errno=ENAMETOOLONG;return "ruta";}
    int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0)return "crear prueba";
    ssize_t n=write(fd,"1",1);
    int e=n<0?errno:EIO;
    int rc=close(fd),ce=errno;
    int removed=unlink(path);
    if(n!=1){errno=e;return "escribir prueba";}
    if(rc){errno=ce;return "cerrar prueba";}
    if(removed)return "borrar prueba";
    return NULL;
}
