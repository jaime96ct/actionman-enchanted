#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdlib.h>
#include <assert.h>
#include "native/service/vendor/cjson/cJSON.h"
#define TB_TEST
#define DATA_ROOT "./tb-fixture"
#include "native/service/fresh_part.h"
static long long fake_ms;
static long long now_ms(void){return fake_ms;}
#define usleep(n) ((void)(fake_ms+=(n)/1000))
static int reports;
static void report(void *ctx,const char *msg){(void)ctx;assert(strstr(msg,"TorBox:"));reports++;}
static const char *js(cJSON *o,const char *k){cJSON *v=cJSON_GetObjectItemCaseSensitive(o,k);return cJSON_IsString(v)?v->valuestring:"";}
static int host_console_ok(const char *v){return !strcmp(v,"pixeldrain")|| !strcmp(v,"filekeeper");}
static int mode,calls,polls;
static cJSON *tb_api(const char *key,const char *path,const char *link,char *err,size_t cap,volatile int *cancel){
    (void)err;(void)cap;assert(!*cancel);
    calls++;
    if(!strcmp(path,"hosters"))return cJSON_Parse(mode==1?"{\"data\":[]}":"{\"data\":[{\"status\":true,\"domains\":[\"gofile.io\"]}]}");
    assert(!strcmp(key,"test-only-test-only"));
    if(mode>=8 && !strcmp(path,"createwebdownload")){snprintf(err,cap,"TorBox crear HTTP 500: DOWNLOAD_SERVER_ERROR");return NULL;}
    if(mode>=8 && strstr(path,"mylist?")){
        return cJSON_Parse(mode==8?"{\"data\":[{\"id\":7,\"original_url\":\"https://gofile.io/d/demo2\",\"download_state\":\"completed\"},{\"id\":42,\"original_url\":\"https://gofile.io/d/demo\",\"download_state\":\"downloading\"}]}":"{\"data\":[{\"id\":42,\"original_url\":\"https://gofile.io/d/demo\",\"download_state\":\"failed (host)\"},{\"id\":77,\"original_url\":\"https://gofile.io/d/demo2\",\"download_state\":\"completed\"}]}");
    }
    if(!strcmp(path,"createwebdownload")){assert(link);return cJSON_Parse("{\"data\":{\"webdownload_id\":\"42\"}}");}
    if(strstr(path,"myitem?")){polls++;if(mode==5){*cancel=1;return NULL;}if(mode==6 || (mode==7 && fake_ms<720000))return cJSON_Parse("{\"data\":{\"id\":42,\"download_state\":\"downloading\"}}");}
    if(mode==3)return cJSON_Parse("{\"data\":{\"id\":42,\"download_state\":\"failed\"}}");
    if(strstr(path,"myitem?id=42&"))return cJSON_Parse(mode==2?"{\"data\":{\"id\":42,\"download_finished\":true,\"files\":[{},{}]}}":"{\"data\":{\"id\":42,\"download_present\":true,\"files\":[{\"id\":0,\"name\":\"fixture.zip\"}]}}");
    assert(strstr(path,"web_id=42&file_id=0&redirect=false"));
    return cJSON_Parse(mode==3?"{\"data\":\"http://example.org/a\"}":"{\"data\":\"https://example.org/a\"}");
}
#include "native/service/torbox.h"
int main(void){
    assert(tb_enabled());
    char target[512];
    assert(wrapped22("https://romslab.com/go?x=1&url=https%3A%2F%2Ffilekeeper.net%2Fdemo",target,sizeof target));
    assert(!strcmp(target,"https://filekeeper.net/demo"));
    assert(!wrapped22("https://romslab.com/go?url=https://filekeeper.net.evil.org/demo",target,sizeof target));
    assert(!wrapped22("https://romslab.com/go?url=https://filekeeper.net/%00abc",target,sizeof target));
    assert(!target22("https://localhost/a"));
    assert(!target22("https://filekeeper.net@evil.org/a"));
    assert(target22("https://datanodes.to/example"));
    assert(!tb_domain("https://gofile.io.evil.org/a"));
    assert(!tb_domain("https://bad@gofile.io/a"));
    assert(!tb_domain("https://filekeeper.net/a"));
    assert(tb_domain("https://www.mediafire.com/a"));
    cJSON *a=cJSON_Parse("[{\"host\":\"pixeldrain\",\"url\":\"https://pixeldrain.com/u/demo\"},{\"host\":\"gofile.io\",\"url\":\"https://gofile.io/d/demo\",\"kind\":\"dlc\"},{\"host\":\"filekeeper\",\"url\":\"https://filekeeper.net/demo\"}]");
    cJSON *b=cJSON_Duplicate(a,1);
    tb_choices(a,0);assert(cJSON_GetArraySize(a)==2);
    tb_choices(b,1);assert(cJSON_GetArraySize(b)==4);
    assert(!strcmp(js(cJSON_GetArrayItem(b,1),"host"),"TorBox pixeldrain.com"));
    assert(!strcmp(js(cJSON_GetArrayItem(b,2),"kind"),"dlc"));
    cJSON_Delete(a);cJSON_Delete(b);
    for(mode=0;mode<8;mode++){
        volatile int cancel=mode==4;char url[256]={0},file[100]={0},err[120]={0};calls=polls=reports=0;fake_ms=0;
        int ok=tb_resolve("https://gofile.io/d/demo",&cancel,url,sizeof url,file,sizeof file,err,sizeof err,report,NULL);
        assert(ok==(mode==0 || mode==7));
        if(ok){
            assert(!strcmp(file,"fixture.zip")&&calls==polls+2&&reports==polls+3);
            assert(!strcmp(url,"web_id=42&file_id=0"));
            char req[512];assert(tb_request_url(url,req,sizeof req));
            assert(!strcmp(req,"https://api.torbox.app/v1/api/webdl/requestdl?token=test-only-test-only&web_id=42&file_id=0&redirect=true"));
            assert(!tb_request_url(url,req,12));
        }
        if(mode==7)assert(fake_ms==720000 && !strcmp(url,"web_id=42&file_id=0") && calls==polls+2);
        if(mode==1)assert(calls==1);
        if(mode==4)assert(!calls && !reports);
        if(mode==5)assert(cancel && !strcmp(err,"cancelled") && polls==1);
        if(mode==6)assert(polls==366 && strstr(err,"pendiente") && fake_ms==3600000);
    }
    for(mode=8;mode<=9;mode++){
        volatile int cancel=0;char url[256]={0},file[100]={0},err[120]={0};calls=polls=reports=0;
        int ok=tb_resolve("https://gofile.io/d/demo",&cancel,url,sizeof url,file,sizeof file,err,sizeof err,report,NULL);
        assert(calls==3+polls);
        if(mode==8)assert(ok && !strcmp(url,"web_id=42&file_id=0"));
        else assert(!ok && !polls && strstr(err,"DOWNLOAD_SERVER_ERROR"));
    }
    puts("OK: 500 recovery only on exact URL, no duplicate creation");
    const char *old=DATA_ROOT "/job1.part", *other=DATA_ROOT "/job2.part";
    FILE *f=fopen(old,"wb");assert(f);fputs("old download bytes",f);fclose(f);
    f=fopen(other,"wb");assert(f);fputs("another active file",f);fclose(f);
    assert(fresh_part(old)==1);
    assert(fresh_part(old)==0);
    assert(access(other,F_OK)==0);
    assert(fresh_part(DATA_ROOT)==-1);
    assert(unlink(other)==0);
    puts("OK: stale partial collision, independent job retained, cleanup failure");
    puts("OK: domain filters, direct and TorBox rows, DLC, mock API, offline, multi-file, failed item, HTTPS redirect URL, cancel");
}
