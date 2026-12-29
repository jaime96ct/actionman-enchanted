/* SPDX-License-Identifier: GPL-3.0-or-later
 * Independent client for the published WFM helper local IPC.
 * https://github.com/owendswang/wfm-7zip-helper
 * The helper is an optional separate user-installed program, not bundled.
 */
#ifndef WFM_IPC10_H
#define WFM_IPC10_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/time.h>
#ifndef WFM10_SOCKET
#define WFM10_SOCKET "/system_tmp/wfm-7zip-helper.sock"
#endif
#define W10_MAX (1024U*1024U)
enum {W10_PING=1,W10_PONG=2,W10_EXTRACT=10,W10_CANCEL=11,W10_ATTACH=14,W10_ACK=15,
    W10_ACCEPTED=20,W10_PROGRESS=21,W10_FILE=22,W10_PASSWORD=23,W10_DONE=24,W10_ERROR=25,W10_SNAPSHOT=26};
static void w10_put32(unsigned char *p,uint32_t v) {
    for(int i=3;i>=0;i--){p[i]=(unsigned char)v;v>>=8;}
}
static uint32_t w10_get32(const unsigned char *p) {
    uint32_t v=0;for(int i=0;i<4;i++)v=(v<<8)|p[i];return v;
}
static void w10_put64(unsigned char*p,uint64_t v) {
    for(int i=7;i>=0;i--){p[i]=(unsigned char)v;v>>=8;}
}
static uint64_t w10_get64(const unsigned char*p) {
    uint64_t v=0;for(int i=0;i<8;i++)v=(v<<8)|p[i];return v;
}
static int w10_io(int fd,void *buf,size_t n,int writing) {
    unsigned char *p=buf;
    while(n){
        ssize_t r=writing?send(fd,p,n,0):recv(fd,p,n,0);
        if(r<0 && errno==EINTR)continue;
        if(r<=0)return -1;
        p+=r;n-=(size_t)r;
    }
    return 0;
}
static int w10_send(int fd,unsigned type,uint64_t id,const void *payload,uint32_t n) {
    unsigned char h[20]={ 'W','7','H','P',0,0,0,0 };
    h[4]=(unsigned char)(type>>8);h[5]=(unsigned char)type;
    w10_put32(h+8,n);w10_put64(h+12,id);
    if(n>W10_MAX || w10_io(fd,h,sizeof h,1)<0)return -1;
    return n?w10_io(fd,(void*)payload,n,1):0;
}
static int w10_read(int fd,int timeout,unsigned *type,uint64_t *id,unsigned char *body,uint32_t *n) {
    struct pollfd p={.fd=fd,.events=POLLIN};int r;
    do r=poll(&p,1,timeout);while(r<0 && errno==EINTR);
    if(r==0)return 0;
    if(r<0 || !(p.revents&POLLIN))return -1;
    unsigned char h[20];
    if(w10_io(fd,h,sizeof h,0)<0 || memcmp(h,"W7HP",4) || h[6] || h[7])return -1;
    *type=((unsigned)h[4]<<8)|h[5];*n=w10_get32(h+8);*id=w10_get64(h+12);
    if(*n>W10_MAX || (*n && w10_io(fd,body,*n,0)<0))return -1;
    return 1;
}
static int w10_connect_diag(unsigned char *body,char *msg,size_t cap) {
    if(msg)snprintf(msg,cap,"WFM: error al crear socket");
    int fd=socket(AF_UNIX,SOCK_STREAM,0);
    if(fd<0)return -1;
    struct sockaddr_un a;memset(&a,0,sizeof a);a.sun_family=AF_UNIX;
#ifdef __FreeBSD__
    a.sun_len=sizeof a;
#endif
    if(strlen(WFM10_SOCKET)>=sizeof a.sun_path){close(fd);return -1;}
    snprintf(a.sun_path,sizeof a.sun_path,"%s",WFM10_SOCKET);
    struct timeval t={.tv_sec=5,.tv_usec=0};
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
    unsigned type;uint64_t id;uint32_t n;
    if(connect(fd,(struct sockaddr*)&a,sizeof a)!=0){
        int e=errno;
        if(msg)snprintf(msg,cap,"WFM: conexion fallida (errno %d). Comprueba wfm-7zip-helper.elf",e);
    }else if(w10_send(fd,W10_PING,1,NULL,0)<0){
        if(msg)snprintf(msg,cap,"WFM: fallo al enviar PING");
    }else if(w10_read(fd,3000,&type,&id,body,&n)!=1){
        if(msg)snprintf(msg,cap,"WFM: helper sin respuesta al PING");
    }else if(type!=W10_PONG || id!=1 || n!=0){
        if(msg)snprintf(msg,cap,"WFM: respuesta PONG incompatible");
    }else {if(msg)msg[0]=0;return fd;}
    close(fd);return -1;
}
static int w10_connect(unsigned char *body){return w10_connect_diag(body,NULL,0);}
static int w10_submit(int fd,uint64_t id,const char *source,const char *stage,const char *password) {
    size_t a=strlen(source),b=strlen(stage),c=strlen(password),n=24+a+b+c;
    if(!a || !b || n>W10_MAX || a>262144 || b>262144 || c>262144)return -1;
    unsigned char *p=calloc(1,n);if(!p)return -1;
    w10_put32(p+4,(uint32_t)c);w10_put32(p+8,1);
    memcpy(p+16,password,c);w10_put32(p+16+c,(uint32_t)a);w10_put32(p+20+c,(uint32_t)b);
    memcpy(p+24+c,source,a);memcpy(p+24+c+a,stage,b);
    int rc=w10_send(fd,W10_EXTRACT,id,p,(uint32_t)n);
    memset(p,0,n);free(p);return rc;
}
static int w10_error_code(const unsigned char *p,uint32_t n,const char *code) {
    if(n<8)return 0;
    uint32_t a=w10_get32(p),b=w10_get32(p+4);
    return (uint64_t)a+b+8<=n && a==strlen(code) && !memcmp(p+8,code,a);
}
/* Verify a recovered task really belongs to this archive and exact stage.
   Only one item is submitted by ActionMan. */
static int w10_snapshot(const unsigned char *p,uint32_t n,const char *source,const char *stage) {
    if(n<44 || w10_get32(p+4)!=1)return 0;
    uint64_t at=44ULL+w10_get32(p+32)+w10_get32(p+36)+w10_get32(p+40);
    if(at+8>n)return 0;
    uint32_t a=w10_get32(p+at),b=w10_get32(p+at+4);at+=8;
    if(at+(uint64_t)a+b>n || a!=strlen(source) || b!=strlen(stage))return 0;
    if(memcmp(p+at,source,a)||memcmp(p+at+a,stage,b))return 0;
    unsigned state=w10_get32(p);
    return state>=1 && state<=4?(int)state:0;
}
#endif
