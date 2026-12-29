#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include "../native/service/vendor/cjson/cJSON.h"
#define DATA_ROOT "."
typedef struct {int id,wp_id,paused,restored24;char option_url[2400],title[200],host[40],kind[12],rom_dir[240],upd_dir[240],expected_filename[260];} job_t;
static job_t g_jobs[2];
static int ji(cJSON*o,const char*k,int d){cJSON*v=cJSON_GetObjectItemCaseSensitive(o,k);return cJSON_IsNumber(v)?v->valueint:d;}
static const char*js(cJSON*o,const char*k){const char *v=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(o,k));return v?v:"";}
static int url_is_http(const char*u){return !strncmp(u,"https://",8);}
#include "../native/service/queue24.h"
int main(void){
    char d[]="queue24-XXXXXX";assert(mkdtemp(d)&&!chdir(d));
    g_jobs[0]=(job_t){.id=73,.wp_id=99,.option_url="https://example.invalid/a",.title="demo",.kind="update",.host="direct",.rom_dir="/data/roms",.upd_dir="/data/update",.expected_filename="demo.nsp"};
    assert(save24(g_jobs));g_jobs[0].paused=1;assert(save24(g_jobs));
    memset(g_jobs,0,sizeof g_jobs);
    assert(read24(0,g_jobs)&&g_jobs[0].id==73&&g_jobs[0].paused&&g_jobs[0].restored24&&!strcmp(g_jobs[0].upd_dir,"/data/update"));
    assert(!read24(1,g_jobs+1));forget24(g_jobs);assert(!read24(0,g_jobs));
    FILE *p=fopen("pending24-0.json","wb");assert(p);fputs("{",p);fclose(p);assert(!read24(0,g_jobs));forget24(g_jobs);
    puts("OK: persist, restore, pause, independent slots, cancel, truncated record");
}
