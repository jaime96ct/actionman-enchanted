// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
// Probe the console's existing USB path directly. Never create /mnt/usb0.
// A successful probe demonstrates write access, not the physical device identity.
static const char *usb17_check(const char *mount,const char *dir,int id){
    struct stat st;
    if(stat(mount,&st)!=0)return "stat USB";
    if(!S_ISDIR(st.st_mode)){errno=ENOTDIR;return "tipo USB";}
    // Some console builds deny lstat even on a writable USB.
    // Create only the leaf, then open without following a symlink.
    int made=mkdir(dir,0755)==0;
    int mkerr=made?0:errno;
    int dfd=open(dir,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
    if(dfd<0){
        if(!made && mkerr!=EEXIST && errno==ENOENT){errno=mkerr;return "mkdir temporal";}
        return "abrir carpeta temporal";
    }
    if(close(dfd)!=0)return "cerrar carpeta temporal";
    char path[512];
    int len=snprintf(path,sizeof path,"%s/check17-%d-%lld.tmp",dir,id,(long long)now_ms());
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

static int usb17_archive(const char *path,struct stat *st){
    int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0)return 0;
    int ok=fstat(fd,st)==0 && S_ISREG(st->st_mode) && st->st_size>0;
    close(fd);
    return ok;
}
