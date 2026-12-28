
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <assert.h>
#include "store/native/service/vendor/cjson/cJSON.h"
#include "store/native/src/json.h"
static char *mapped(const char *p){static char buf[500];snprintf(buf,sizeof buf,"scan-test%s",p);return buf;}
#define stat(p,s) stat(mapped(p),s)
static int denied;
#define TEST_DIRENTS
#define opendir(p) (denied?(errno=EPERM,(DIR *)NULL):opendir(mapped(p)))
#define SWITCHD_INPROC
#include "store/native/service/destinations.h"
#include "store/native/service/folder_scan.h"
typedef struct {char s1[8192],err[256];jval *folders;} job_t;
typedef struct {int status;char *body;} http_resp;
#define SERVICE_BASE ""
static int calls;
#define http_request(a,b,c,d,e,f,g) (calls++,r.status=404,r.body=NULL,0)
#define http_resp_free(x) ((void)0)
static void scan(job_t *j){http_resp r;char err[256];
        extern char *dest_scan_local(const char *,int *);
        const char *path=j->s1[0]?j->s1:"/";
        int code=0;
        char *raw=dest_scan_local(path,&code);
        if(raw){j->folders=json_parse(raw);free(raw);}
        // Local enumeration avoids any dependency on the service API.
        // On restricted mounts the service may see extra drives or folders.
        if(!j->folders || !jlen(j->folders) || !j->s1[0]) {
            int status=0;
            if (!http_request("POST", SERVICE_BASE "/api/dest-folders", NULL, path, &r, err, sizeof err)) {
                status=r.status;
                jval *remote=(status==200 && r.body)?json_parse(r.body):NULL;
                if(remote && remote->type==4 && (!j->folders || jlen(remote)>jlen(j->folders))){
                    if(j->folders)json_free(j->folders);
                    j->folders=remote;
                }else if(remote)json_free(remote);
                http_resp_free(&r);
            }
            if (!j->folders) snprintf(j->err,sizeof j->err,"Acceso local %d / servicio HTTP %d",code,status);
        }

}
static void check(const char *path,int expected,int n){
 job_t job={0};strcpy(job.s1,path);calls=0;scan(&job);
 assert(calls==n);
 if(expected<0){assert(!job.folders && strstr(job.err,"404"));return;}
 assert(job.folders && job.folders->type==4 && jlen(job.folders)==expected);
 json_free(job.folders);
}
int main(void){
 check("",2,1);check("/data",2,0);check("/data/mariachii",1,0);
 check("/data/mariachii/roms",0,1);check("/mnt/usb0",1,0);
 check("/mnt/usb0/eden",1,0);check("/data/Carpeta con espacios",0,1);
 check("/data/../mnt",-1,1);check("/mnt/usb1",-1,1);
 denied=1;
 check("/data",1,0);check("/data/mariachii",1,0);check("/data/mariachii/roms",0,1);
 check("/mnt/usb0",1,0);check("/mnt/usb0/eden",1,0);
 cJSON *out=cJSON_CreateArray();
 unsigned char buf[20]={1,0,0,0,20,0,4,9,'m','a','r','i','a','c','h','i','i',0};
 assert(dest_records(out,"/data",buf,20));assert(cJSON_GetArraySize(out)==1);
 assert(!dest_records(out,"/data",buf,15));buf[4]=0;assert(!dest_records(out,"/data",buf,20));cJSON_Delete(out);
 puts("OK: EPERM fallback and malformed records");
 puts("OK: 9 directory tests with HTTP 404, USB, nested, spaces and invalid path");
}
