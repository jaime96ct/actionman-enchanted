/* SPDX-License-Identifier: GPL-3.0-or-later
 * Local identity for completed archives. No credential or source URL on disk.
 */
#ifndef READY10_H
#define READY10_H
#include <openssl/sha.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
static void ready10_hex(const char *text, char out[65]) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char *)text, strlen(text), hash);
    for (unsigned i=0;i<sizeof hash;i++) snprintf(out+i*2,3,"%02x",hash[i]);
}
static void ready10_key(int wp,const char *kind,const char *host,const char *url,char out[65]) {
    char input[3000];
    snprintf(input,sizeof input,"%d|%zu:%s|%zu:%s|%zu:%s",wp,strlen(kind),kind,strlen(host),host,strlen(url),url);
    ready10_hex(input,out);
}
static const char *ready10_ext(const char *name) {
    size_t n=strlen(name);
    if(n>=4 && !strcasecmp(name+n-4,".rar")) return ".rar";
    if(n>=4 && !strcasecmp(name+n-4,".zip")) return ".zip";
    if(n>=3 && !strcasecmp(name+n-3,".7z")) return ".7z";
    return NULL;
}
static void ready10_name(const char *key,const char *ext,char *out,size_t cap) {
    snprintf(out,cap,"ready-%.64s%s",key,ext);
}
#endif
