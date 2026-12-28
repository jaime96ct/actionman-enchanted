#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include "store/native/src/json.h"
#define EGL_ROMS "/data/eglantineps5/roms"
#define EGL_UPD "/data/eglantineps5/updates"
#define ui_rect(...)
#define ui_text(...)
#define ui_text_clip(...)
enum{PB_A,PB_B,PB_Y,PB_UP,PB_DOWN,PB_LEFT,PB_RIGHT,PB_X,PB_L1,PB_R1,J_FOLDERS};
static int g_hits[16];
static struct {int detail_id,opt_sel,start_dl_queued;} app;
typedef struct {int kind; char err[256],s1[8192]; jval* folders;}job_t;
static job_t *g_job;
static int start_job(job_t*j){g_job=j;return 1;}
#include "store/native/src/destinations.h"
static int simulate_stat(const char *path,struct stat *st){st->st_mode=S_IFDIR;return strcmp(path,"/mnt/usb3/missing")==0?-1:0;}
#define stat(p,s) simulate_stat(p,s)
#include "store/native/service/destinations.h"
static void key(int b){g_hits[b]=1;dest_input();g_hits[b]=0;}
static void list(const char *response){dest_request();assert(g_job);g_job->folders=json_parse(response);dest_result(g_job);free(g_job);g_job=NULL;}
int main(void){
dest_open();assert(!strcmp(picker.draft[1],"/data/prosperoeden/updates"));
key(PB_A);list("[\"/data\"]");key(PB_A);list("{}");assert(picker.error);
key(PB_B);key(PB_B);key(PB_RIGHT);assert(!strcmp(picker.draft[0],"/mnt/usb0/prosperoeden/roms"));
key(PB_LEFT);key(PB_DOWN);key(PB_X);key(PB_R1);
for(const char *c="/mnt/usb1/My Eden/updates";*c;++c){
 picker.upper=(*c=='M'||*c=='E');picker.key=strchr(keys,picker.upper?*c+32:*c)-keys;key(PB_A);
}
key(PB_Y);assert(!strcmp(picker.draft[1],"/mnt/usb1/My Eden/updates"));
key(PB_B);assert(!strcmp(chosen[1],"/data/prosperoeden/updates"));
puts("OK: failed listing, quick selection, manual path and cancellation");
dest_open(); key(PB_B);assert(!picker.open&&!app.start_dl_queued);
dest_open(); key(PB_A);list("[\"/mnt/usb0\",\"/data\"]");key(PB_A);list("[\"prosperoeden\"]");key(PB_Y);assert(picker.browsing);
key(PB_A);list("[\"roms\"]");key(PB_A);list("[]");key(PB_Y);assert(!strcmp(picker.draft[0],"/data/prosperoeden/roms"));
key(PB_DOWN);key(PB_A);list("[\"/mnt/usb0\"]");key(PB_A);list("[\"eden\"]");key(PB_A);list("[\"updates\"]");key(PB_A);list("[]");key(PB_Y);key(PB_DOWN);assert(!app.start_dl_queued);key(PB_A);
assert(app.start_dl_queued&&!picker.open&&!strcmp(chosen[1],"/mnt/usb0/eden/updates"));
assert(destination_ok(chosen[0])&&destination_ok(chosen[1]));
assert(!destination_ok("/data/../test")&&!destination_ok("/data/")&&!destination_ok("/mnt/usb0")&&!destination_ok("/mnt/usb3/missing")&&!destination_ok("/system/roms"));
app.start_dl_queued=0; dest_open();key(PB_A);list("[\"/data\"]");key(PB_A);list("[\"test\"]");key(PB_B);list("[]");assert(!picker.path[0]);key(PB_B);key(PB_B);assert(!app.start_dl_queued&&!picker.open);
puts("OK: cancel, back, internal, USB, empty folder, two separate targets, confirmation, invalid routes, missing drive");
}
