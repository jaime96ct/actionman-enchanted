#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdlib.h>
#include <assert.h>
#include "store/native/service/vendor/cjson/cJSON.h"
#define TB_TEST
#define DATA_ROOT "./tb-fixture"
#define usleep(n) ((void)0)
static const char *js(cJSON *o,const char *k){cJSON *v=cJSON_GetObjectItemCaseSensitive(o,k);return cJSON_IsString(v)?v->valuestring:"";}
static int host_console_ok(const char *v){return !strcmp(v,"pixeldrain")|| !strcmp(v,"filekeeper");}
static int mode,calls;
static cJSON *tb_api(const char *key,const char *path,const char *link,char *err,size_t cap){
    calls++;
    if(!strcmp(path,"hosters"))return cJSON_Parse(mode==1?"{\"data\":[]}":"{\"data\":[{\"status\":true,\"domains\":[\"gofile.io\"]}]}");
    assert(!strcmp(key,"test-only-test-only"));
    if(!strcmp(path,"createwebdownload")){assert(link);return cJSON_Parse("{\"data\":{\"webdownload_id\":\"42\"}}");}
    if(mode==3)return cJSON_Parse("{\"data\":{\"id\":42,\"download_state\":\"failed\"}}");
    if(strstr(path,"myitem?id=42&"))return cJSON_Parse(mode==2?"{\"data\":{\"id\":42,\"download_finished\":true,\"files\":[{},{}]}}":"{\"data\":{\"id\":42,\"download_present\":true,\"files\":[{\"id\":0,\"name\":\"fixture.zip\"}]}}");
    assert(strstr(path,"web_id=42&file_id=0&redirect=false"));
    return cJSON_Parse(mode==3?"{\"data\":\"http://example.org/a\"}":"{\"data\":\"https://example.org/a\"}");
}
#include "store/native/service/torbox.h"
int main(void){
    assert(tb_enabled());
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
    for(mode=0;mode<5;mode++){
        volatile int cancel=mode==4;char url[256]={0},file[100]={0},err[120]={0};calls=0;
        int ok=tb_resolve("https://gofile.io/d/demo",&cancel,url,sizeof url,file,sizeof file,err,sizeof err);
        assert(ok==(mode==0));
        if(ok){
            assert(!strcmp(file,"fixture.zip")&&calls==3);
            assert(!strcmp(url,"web_id=42&file_id=0"));
            char req[512];assert(tb_request_url(url,req,sizeof req));
            assert(!strcmp(req,"https://api.torbox.app/v1/api/webdl/requestdl?token=test-only-test-only&web_id=42&file_id=0&redirect=true"));
            assert(!tb_request_url(url,req,12));
        }
        if(mode==1)assert(calls==1);
        if(mode==4)assert(!calls);
    }
    puts("OK: domain filters, direct and TorBox rows, DLC, mock API, offline, multi-file, failed item, HTTPS redirect URL, cancel");
}
