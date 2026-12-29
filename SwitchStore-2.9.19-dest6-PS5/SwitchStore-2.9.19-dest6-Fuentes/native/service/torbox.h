// SPDX-License-Identifier: GPL-3.0-or-later
// Host candidates from the public TorBox list. Recheck status before submitting.
#define TB_GET cJSON_GetObjectItemCaseSensitive
static const char* tb_domain(const char *url) {
    static const char *names[]={"pixeldrain.com","pixeldrain.dev","mega.nz","mega.io","mega.co.nz",
        "mediafire.com","1fichier.com","gofile.io","datanodes.to","buzzheavier.com","bzzhr.to","bzzhr.co",
        "vikingfile.com","vikingf1le.us.to","vik1ngfile.site","datavaults.co","akirabox.to","akirabox.com",
        "megaup.net","archive.org","drive.google.com","drive.usercontent.google.com","dropbox.com",
        "krakenfiles.com","4shared.com","4s.io","send.cm","send.now","uploadhaven.com","filefactory.com",
        "qiwi.gg","swisstransfer.com","drop.download","sendspace.com","transfer.it","uploady.io","uploady.to",
        "hubdrive.space","hubdrive.tips","hubdrive.pics","driveseed.org","hubcloud.foo","hubcloud.cx","hubcloud.ist",NULL};
    if (!url || strpbrk(url,"\\\r\n\t ")) return NULL;
    const char *h=!strncasecmp(url,"https://",8)?url+8:!strncasecmp(url,"http://",7)?url+7:NULL;
    if(!h) return NULL;
    size_t n=strcspn(h,"/?#");
    if(!n || n>253 || h[n]!='/') return NULL;
    for(size_t k=0;k<n;k++) if(!isalnum((unsigned char)h[k]) && h[k]!='.' && h[k]!='-') return NULL;
    for(int i=0;names[i];i++){
        size_t z=strlen(names[i]);
        if(n>=z && (n==z || h[n-z-1]=='.') && !strncasecmp(h+n-z,names[i],z)) return names[i];
    }
    return NULL;
}
static int lab22(const char *u){
    return !strncasecmp(u,"https://romslab.com/",20)||!strncasecmp(u,"https://www.romslab.com/",24);
}
static int target22(const char *u){
    if(strncasecmp(u,"https://",8)||strpbrk(u,"\\\r\n\t "))return 0;
    return tb_domain(u)!=NULL || !strncasecmp(u,"https://filekeeper.net/",23) ||
           !strncasecmp(u,"https://www.filekeeper.net/",27) || !strncasecmp(u,"https://share.zip/",18);
}
static int decode23(const char *url,char *out,size_t cap){
    const char *q=strchr(url,'?');
    if(!q || strncasecmp(url,"https://",8))return 0;
    for(q++;*q;){
        size_t len=strcspn(q,"&#");
        const char *v=memchr(q,'=',len);
        if(v && ((v-q==3&&!strncasecmp(q,"url",3))||(v-q==4&&!strncasecmp(q,"link",4))||
                 (v-q==6&&!strncasecmp(q,"target",6))||(v-q==8&&!strncasecmp(q,"redirect",8))||(v-q==4&&!strncasecmp(q,"dest",4))||(v-q==2&&!strncasecmp(q,"to",2))||(v-q==1&&(*q=='u'||*q=='r'))||(v-q==11&&!strncasecmp(q,"destination",11)))){
            size_t j=0;
            for(v++;v<q+len;v++){
                unsigned char c=*v;
                if(c=='%'){
                    if(v+2>=q+len || !isxdigit((unsigned char)v[1]) || !isxdigit((unsigned char)v[2]))return 0;
                    char b[3]={v[1],v[2],0};c=(unsigned char)strtol(b,NULL,16);v+=2;
                }
                if(c<=32||c==127||j+1>=cap)return 0;
                out[j++]=(char)c;
            }
            out[j]=0;return 1;
        }
        if(q[len]!='&')break;
        q+=len+1;
    }
    return 0;
}
static int wrapped22(const char *url,char *out,size_t cap){
    return decode23(url,out,cap)&&target22(out);
}
#include "resolve23.h"
#ifndef TB_TEST
static int tb_cancel_check(void*,curl_off_t,curl_off_t,curl_off_t,curl_off_t);
/* Only inspect first-party redirects; never forward credentials or follow arbitrary URLs. */
static int redirect22(const char *u,char *out,size_t cap,int ms,volatile int *cancel){
    if(ms<100||strpbrk(u,"\\\r\n\t ")||(!lab22(u)&&strncasecmp(u,"https://datanodes.to/",21)&&strncasecmp(u,"https://www.datanodes.to/",25)))return 0;
    CURL *c=curl_new();if(!c)return 0;
    curl_common(c,3);
    curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L);
    curl_easy_setopt(c,CURLOPT_NOBODY,1L);
    curl_easy_setopt(c,CURLOPT_TIMEOUT_MS,(long)ms);
    curl_easy_setopt(c,CURLOPT_URL,u);
    if(cancel){
        curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
        curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,tb_cancel_check);
        curl_easy_setopt(c,CURLOPT_XFERINFODATA,(void*)cancel);
    }
    CURLcode rc=curl_easy_perform(c);
    long status=0;char *to=NULL;int ok=0;
    curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&status);
    curl_easy_getinfo(c,CURLINFO_REDIRECT_URL,&to);
    if(!rc && status>=300 && status<400 && to && strlen(to)<cap && target22(to) && strcmp(to,u)){
        if(lab22(u)||(tb_domain(to)&&!strcmp(tb_domain(to),"datanodes.to"))){
            strcpy(out,to);ok=1;
        }
    }
    slog("redirect22 source=%s http=%ld curl=%d accepted=%d",lab22(u)?"lab":"datanodes",status,(int)rc,ok);
    curl_easy_reset(c);curl_dispose(c);return ok;
}
#endif
static int tb_online(cJSON *list,const char *domain){
    cJSON *row,*d;
    if(!domain || !cJSON_IsArray(list)) return 0;
    cJSON_ArrayForEach(row,list) if(cJSON_IsTrue(TB_GET(row,"status"))){
        cJSON_ArrayForEach(d,TB_GET(row,"domains"))
            if(cJSON_IsString(d) && !strcasecmp(domain,d->valuestring))return 1;
    }
    return 0;
}
static void tb_choices(cJSON *arr,int enabled){
    for(int i=cJSON_GetArraySize(arr)-1;i>=0;i--){
        cJSON *o=cJSON_GetArrayItem(arr,i);
        const char *domain=enabled?tb_domain(js(o,"url")):NULL;
        if(domain){
            cJSON *alt=cJSON_Duplicate(o,1);
            if(alt){
                char host[40];snprintf(host,sizeof host,"TorBox %s",domain);
                cJSON_DeleteItemFromObjectCaseSensitive(alt,"host");
                if(!cJSON_AddStringToObject(alt,"host",host) || !cJSON_InsertItemInArray(arr,i+1,alt)) cJSON_Delete(alt);
            }
        }
        if(!host_console_ok(js(o,"host"))) cJSON_DeleteItemFromArray(arr,i);
    }
}
static void tb_clear(char *p,size_t n){volatile char *v=p;while(n--)*v++=0;}
static int tb_key(char *out){
    FILE *f=fopen(DATA_ROOT "/torbox.key","rb");
    if(!f)return 0;
    size_t n=fread(out,1,160,f);
    int ok=!ferror(f) && n<160;
    fclose(f);
    while(n && isspace((unsigned char)out[n-1]))n--;
    if(!ok || n<16 || n>128)return 0;
    out[n]=0;
    for(size_t i=0;i<n;i++)if(!isalnum((unsigned char)out[i]) && out[i]!='-' && out[i]!='_')return 0;
    return 1;
}
static int tb_enabled(void){char k[161];int ok=tb_key(k);tb_clear(k,sizeof k);return ok;}
typedef void (*tb_report_fn)(void *,const char *);
#ifndef TB_TEST
static int tb_cancel_check(void *arg,curl_off_t dt,curl_off_t dn,curl_off_t ut,curl_off_t un){
    (void)dt;(void)dn;(void)ut;(void)un;
    return *(volatile int *)arg != 0;
}
static cJSON *tb_once(long *status,const char *key,const char *path,const char *link,char *err,size_t cap,volatile int *cancel){
    char url[600],auth[192];
    snprintf(url,sizeof url,"https://api.torbox.app/v1/api/webdl/%s",path);
    snprintf(auth,sizeof auth,"Authorization: Bearer %s",key);
    CURL *c=curl_new();
    struct curl_slist *headers=curl_slist_append(NULL,auth);
    membuf_t m={0};m.max=2*1024*1024;
    char *form=NULL,*encoded=NULL;
    long http=0;cJSON *root=NULL;
    CURLcode code=CURLE_FAILED_INIT;
    if(c && headers){
        curl_common(c,link?45:18);
        curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L);
        curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
        curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,tb_cancel_check);
        curl_easy_setopt(c,CURLOPT_XFERINFODATA,(void *)cancel);
        curl_easy_setopt(c,CURLOPT_URL,url);
        if(*key)curl_easy_setopt(c,CURLOPT_HTTPHEADER,headers);
        curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,mem_write);
        curl_easy_setopt(c,CURLOPT_WRITEDATA,&m);
        if(link){
            encoded=curl_easy_escape(c,link,0);
            if(!encoded || !(form=malloc(strlen(encoded)+6)))goto finish;
            sprintf(form,"link=%s",encoded);
            curl_easy_setopt(c,CURLOPT_POSTFIELDS,form);
        }
        code=curl_easy_perform(c);
        curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&http);
        if(code==CURLE_OK){
            if(m.data)root=cJSON_ParseWithLength(m.data,m.len);
        }
    }
finish:
    if(c){curl_easy_reset(c);curl_dispose(c);}
    curl_slist_free_all(headers);curl_free(encoded);free(form);free(m.data);
    tb_clear(auth,sizeof auth);tb_clear(url,sizeof url);
    *status=http;
    if(*cancel){snprintf(err,cap,"cancelled");cJSON_Delete(root);return NULL;}
    if(code!=CURLE_OK || http<200 || http>=300 || !cJSON_IsTrue(TB_GET(root,"success"))){
        const char *reason=root?js(root,"error"):"";
        size_t z=strlen(reason);
        if(z<2 || z>56 || strspn(reason,"ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")!=z || (*key && strstr(reason,key)))reason="";
        const char *phase=link?"crear":!strcmp(path,"hosters")?"servidores":"estado";
        const char *hint=http==401||http==403?"acceso denegado":http==429?"limite temporal":http>=500?"error del servidor":!http?"sin respuesta":"peticion fallida";
        slog("TorBox API: HTTP %ld curl %d fase=%s error=%s",http,(int)code,phase,reason);
        snprintf(err,cap,"TorBox %s HTTP %ld: %s",phase,http,*reason?reason:hint);
        cJSON_Delete(root);return NULL;
    }
    return root;
}
/* Never replay a creation POST with uncertain outcome. myitem already retries. */
static cJSON *tb_api(const char *key,const char *path,const char *link,char *err,size_t cap,volatile int *cancel){
    for(int attempt=0;attempt<3 && !*cancel;attempt++){
        long status=0;
        cJSON *res=tb_once(&status,key,path,link,err,cap,cancel);
        if(res || link || strcmp(path,"hosters") || status<500 || status>=600 || attempt==2)return res;
        for(int tick=0;tick<(20<<attempt) && !*cancel;tick++)usleep(100000);
    }
    snprintf(err,cap,"cancelled");return NULL;
}
#endif
static long long tb_id(cJSON *obj,const char *field){
    cJSON *v=TB_GET(obj,field);
    if(cJSON_IsNumber(v) && v->valuedouble>=0 && v->valuedouble<9e15)return (long long)v->valuedouble;
    if(cJSON_IsString(v) && *v->valuestring && strlen(v->valuestring)<=15 && !v->valuestring[strspn(v->valuestring,"0123456789")])return strtoll(v->valuestring,NULL,10);
    return -1;
}
static int tb_resolve(const char *url,volatile int *cancel,char *out,size_t size,char *name,size_t namesize,char *err,size_t cap,tb_report_fn report,void *ctx){
    char key[161]={0},path[512]={0};
    const char *domain=tb_domain(url);
    cJSON *r=NULL,*data;int ok=0;
    snprintf(err,cap,"TorBox: revisa torbox.key o el enlace");
    if(!domain || !tb_key(key) || *cancel)goto done;
    if(report)report(ctx,"TorBox: comprobando servidor...");
    r=tb_api("","hosters",NULL,err,cap,cancel);
    if(!r)goto done;
    if(!tb_online(TB_GET(r,"data"),domain)){snprintf(err,cap,"TorBox: servidor no disponible");goto done;}
    cJSON_Delete(r);r=NULL;
    if(*cancel)goto done;
#ifndef TB_TEST
    char final22[2400];
    if(!strcmp(domain,"datanodes.to") && redirect22(url,final22,sizeof final22,2500,cancel))url=final22;
    if(*cancel)goto done;
#endif
    if(report)report(ctx,"TorBox: solicitando archivo...");
    r=tb_api(key,"createwebdownload",url,err,cap,cancel);
    long long id=-1;
    if(!r){
        if(*cancel || !strstr(err,"HTTP 5"))goto done;
        if(report)report(ctx,"TorBox: buscando el mismo enlace en tu cuenta...");
        char diagnostic[192]={0};
        r=tb_api(key,"mylist?limit=100&offset=0&bypass_cache=true",NULL,diagnostic,sizeof diagnostic,cancel);
        if(!r || *cancel)goto done;
        cJSON *item,*list=TB_GET(r,"data");
        if(!cJSON_IsArray(list))goto done;
        int rank=0;
        cJSON_ArrayForEach(item,list){
            if(strcmp(js(item,"original_url"),url))continue;
            const char *st=js(item,"download_state");
            if(!strncasecmp(st,"failed",6)||!strcasecmp(st,"expired")||!strcasecmp(st,"missing")||
               !strcasecmp(st,"error")||!strncasecmp(st,"cancel",6))continue;
            int score=(cJSON_IsTrue(TB_GET(item,"download_present"))||!strcasecmp(st,"cached")||!strcasecmp(st,"completed"))?2:
                (!strcasecmp(st,"downloading")||!strcasecmp(st,"queued")||!strcasecmp(st,"processing"))?1:0;
            long long candidate=tb_id(item,"id");
            if(candidate>=0 && score>rank){rank=score;id=candidate;}
        }
        if(id<0)goto done;
        err[0]=0;
        if(report)report(ctx,"TorBox: enlace recuperado sin duplicar la descarga");
    }
    data=TB_GET(r,"data");
    if(id<0)id=tb_id(data,"webdownload_id");
    if(id<0)id=tb_id(data,"web_id");
    if(id<0)id=tb_id(data,"id");
    if(id<0){snprintf(err,cap,"TorBox: falta identificador");goto done;}
    long long file=-1;
    int failures=0;
    long long started=now_ms();
    const char *phase="esperando respuesta";
    int percent=-1;
    for(int i=0;!*cancel && now_ms()-started<3600000LL;i++){
        cJSON_Delete(r);r=NULL;
        int ticks=(now_ms()-started<60000)?50:100;
        if(i)for(int j=0;j<ticks && !*cancel;j++)usleep(100000);
        if(*cancel)goto done;
        if(now_ms()-started>=3600000LL)break;
        if(report){
            char status[120],suffix[24]="";
            if(percent>=0)snprintf(suffix,sizeof suffix," %d%%",percent);
            snprintf(status,sizeof status,"TorBox: %s%s (%lld s)",phase,suffix,(now_ms()-started)/1000);
            report(ctx,status);
        }
        snprintf(path,sizeof path,"myitem?id=%lld&bypass_cache=true&files=true",id);
        r=tb_api(key,path,NULL,err,cap,cancel);
        if(!r){if(++failures>=3)goto done;continue;}
        failures=0;
        data=TB_GET(r,"data");
        if(cJSON_IsArray(data)){
            cJSON *item,*match=NULL;
            cJSON_ArrayForEach(item,data)if(tb_id(item,"id")==id){match=item;break;}
            data=match;
        }
        if(tb_id(data,"id")!=id){phase="sin datos del archivo";percent=-1;continue;}
        const char *state=js(data,"download_state");
        phase=!strcasecmp(state,"queued")?"en cola":
              !strcasecmp(state,"downloading")?"descargando en TorBox":
              !strcasecmp(state,"processing")?"procesando":"preparando archivo";
        cJSON *progress=TB_GET(data,"progress");
        percent=cJSON_IsNumber(progress) && progress->valuedouble>=0 && progress->valuedouble<=1?
            (int)(100*progress->valuedouble):-1;
        if(!strcasecmp(state,"cancelled") || !strcasecmp(state,"canceled")){
            snprintf(err,cap,"TorBox: cancelado en origen");goto done;
        }
        if(!strcasecmp(state,"error") || !strncasecmp(state,"failed",6) || !strcasecmp(state,"expired") || !strcasecmp(state,"missing")){snprintf(err,cap,"TorBox: fallo en origen");goto done;}
        if(!cJSON_IsTrue(TB_GET(data,"download_present")) && !cJSON_IsTrue(TB_GET(data,"download_finished")) && strcasecmp(state,"completed") && strcasecmp(state,"cached"))continue;
        phase="esperando ID de archivo";
        cJSON *files=TB_GET(data,"files");
        if(cJSON_GetArraySize(files)>1){snprintf(err,cap,"TorBox: elige un enlace de un solo archivo");goto done;}
        cJSON *f=cJSON_GetArrayItem(files,0);
        file=tb_id(f,"id");
        if(file>=0){
            if(*js(f,"name"))snprintf(name,namesize,"%s",js(f,"name"));
            break;
        }
    }
    if(file<0 || *cancel){snprintf(err,cap,"TorBox: pendiente tras 60 min (%s)",phase);goto done;}
    if(report)report(ctx,"TorBox: archivo preparado, iniciando transferencia...");
    cJSON_Delete(r);
    r=NULL;
    // Keep only numeric IDs in the job. The key is used only on the API request.
    int n=snprintf(out,size,"web_id=%lld&file_id=%lld",id,file);
    ok=n>0 && (size_t)n<size;
done:
    if(*cancel){ok=0;snprintf(err,cap,"cancelled");}
    cJSON_Delete(r);tb_clear(key,sizeof key);tb_clear(path,sizeof path);return ok;
}

static int tb_request_url(const char *ids,char *out,size_t cap){
    char k[161]={0};int n=-1;
    if(tb_key(k))n=snprintf(out,cap,"https://api.torbox.app/v1/api/webdl/requestdl?token=%s&%s&redirect=true",k,ids);
    tb_clear(k,sizeof k);
    return n>0 && (size_t)n<cap;
}
