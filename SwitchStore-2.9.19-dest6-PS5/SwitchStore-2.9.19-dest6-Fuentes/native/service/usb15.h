// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
// Never create the mount point. Require a separate device before touching it.
static int usb15_ready(const char *parent,const char *mount,const char *dir,int id){
    struct stat p,u,d;
    if(stat(parent,&p) || lstat(mount,&u) || !S_ISDIR(u.st_mode) || u.st_dev==p.st_dev)return 0;
    if(mkdir(dir,0700)!=0 && errno!=EEXIST)return 0;
    if(lstat(dir,&d) || !S_ISDIR(d.st_mode) || d.st_dev!=u.st_dev)return 0;
    char path[512];
    int len=snprintf(path,sizeof path,"%s/.check-%d-%lld",dir,id,(long long)now_ms());
    if(len<0 || (size_t)len>=sizeof path)return 0;
    int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0)return 0;
    int ok=write(fd,"1",1)==1;
    if(close(fd))ok=0;
    return unlink(path)==0 && ok;
}
