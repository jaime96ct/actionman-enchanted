// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Shared by the native UI worker and the external service.
static cJSON *dest_scan_standard(const char *base) {
    cJSON *out=cJSON_CreateArray();
    if (!out) return NULL;
    if (!strcmp(base,"/")) {
        cJSON_AddItemToArray(out,cJSON_CreateString("/data"));
        for(int i=0;i<8;i++){
            char usb[32]; snprintf(usb,sizeof usb,"/mnt/usb%d",i);
            struct stat st;
            if(!stat(usb,&st) && S_ISDIR(st.st_mode)) cJSON_AddItemToArray(out,cJSON_CreateString(usb));
        }
        return out;
    }
    int root=!strcmp(base,"/data") || (strlen(base)==9 && !strncmp(base,"/mnt/usb",8) && base[8]>='0' && base[8]<='7');
    if (!root && !destination_ok(base)) { cJSON_Delete(out); errno=ENOENT; return NULL; }
    DIR *d=opendir(base);
    if(!d){int e=errno; cJSON_Delete(out); errno=e; return NULL;}
    int count=0;
    while(count<513){
        errno=0;
        struct dirent *ent=readdir(d);
        if(!ent) {
            int e=errno;
            if(e && count==0){closedir(d); cJSON_Delete(out); errno=e; return NULL;}
            break;
        }
        if(ent->d_name[0]=='.') continue;
        char sub[240];
        int len=snprintf(sub,sizeof sub,"%s/%s",base,ent->d_name);
        if(len>0 && len<(int)sizeof sub && destination_ok(sub)){
            cJSON_AddItemToArray(out,cJSON_CreateString(ent->d_name));count++;
        }
    }
    closedir(d);
    return out;
}

static void dest_candidate(cJSON *out,const char *base,const char *name){
    if(!*name || *name=='.' || strchr(name,'/'))return;
    char sub[240];int n=snprintf(sub,sizeof sub,"%s/%s",base,name);
    if(n>0 && n<(int)sizeof sub && destination_ok(sub))
        cJSON_AddItemToArray(out,cJSON_CreateString(name));
}
#if !defined(_WIN32) || defined(TEST_DIRENTS)
// FreeBSD dirent records used by the console SDK. Only read an open directory.
static int dest_records(cJSON *out,const char *base,const unsigned char *buf,size_t len){
    while(len){
        if(len<9)return 0;
        unsigned r=buf[4]+256u*buf[5],n=buf[7];
        if(r>len || r<9+n || buf[8+n]!=0 || memchr(buf+8,0,n))return 0;
        if(cJSON_GetArraySize(out)<513)dest_candidate(out,base,(const char*)buf+8);
        buf+=r;len-=r;
    }
    return 1;
}
#endif
static cJSON *dest_scan(const char *base){
    cJSON *out=dest_scan_standard(base);
    if(!strcmp(base,"/") || (out && cJSON_GetArraySize(out)))return out;
    int err=out?0:errno;
    int root=!strcmp(base,"/data") || (strlen(base)==9 && !strncmp(base,"/mnt/usb",8) && base[8]>='0' && base[8]<='7');
    if(!root && !destination_ok(base)){errno=ENOENT;return NULL;}
    if(!out)out=cJSON_CreateArray();
    if(!out)return NULL;
#ifndef _WIN32
    int fd=open(base,O_RDONLY|O_DIRECTORY);
    if(fd>=0){
        long off=0;unsigned char *buf=malloc(16384);
        while(buf && cJSON_GetArraySize(out)<513){
            int n=getdirentries(fd,(char*)buf,16384,&off);
            if(n<0 && errno==EINTR)continue;
            if(n<=0){if(!n)err=0;break;}
            if(!dest_records(out,base,buf,(size_t)n))break;
        }
        free(buf);close(fd);
        if(cJSON_GetArraySize(out))return out;
    }
#endif
    // Some volumes permit stat on individual folders but not enumeration.
    static const char *names[]={"mariachi","mariachii","prosperoeden","eden","eglantineps5","switch",
        "roms","rom","games","update","updates","dlc","dlcs","juegos","nsp","xci","emulators","emuladores",NULL};
    for(int i=0;names[i];i++)dest_candidate(out,base,names[i]);
    if(err && !cJSON_GetArraySize(out) && root){cJSON_Delete(out);errno=err;return NULL;}
    return out;
}
#ifdef SWITCHD_INPROC
char *dest_scan_local(const char *base, int *code) {
    cJSON *out=dest_scan(base);
    *code=out?0:errno;
    if(!out) return NULL;
    char *text=cJSON_PrintUnformatted(out);
    cJSON_Delete(out);
    return text;
}
#endif
