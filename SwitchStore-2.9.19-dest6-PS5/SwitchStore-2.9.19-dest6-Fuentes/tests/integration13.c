#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <curl/curl.h>


typedef struct {int id,cancel,paused;long long got,total;} job_t;
static long long now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return 1000LL*t.tv_sec+t.tv_nsec/1000000;}
#define slog(...) do{printf(__VA_ARGS__);puts("");}while(0)
#define curl_new curl_easy_init
#define curl_dispose curl_easy_cleanup
static void job_wait_if_paused(job_t *j){j->paused=0;}
static void curl_common(CURL *c,int t){
 curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,1L);
 curl_easy_setopt(c,CURLOPT_CAINFO,"ca7.crt");
 curl_easy_setopt(c,CURLOPT_NOPROXY,"*");
 curl_easy_setopt(c,CURLOPT_TIMEOUT,10L);
}
static int dl_file_magic_ok(const char *p){FILE *f=fopen(p,"rb");if(!f)return 0;int x=fgetc(f);fclose(f);return x==0;}
static int tb_request_url(const char *ids,char *r,size_t n){snprintf(r,n,"%s",ids);return 1;}
static void tb_clear(void *b,size_t n){memset(b,0,n);}
#include "../native/service/transfer7.h"
#define FIXTURE13
static int receive_buffer11(void *u,curl_socket_t s,curlsocktype t){return CURL_SOCKOPT_OK;}
#include "../native/service/dual13.h"
int main(int argc,char **argv){
 curl_global_init(CURL_GLOBAL_DEFAULT);
 job_t j={.id=2};long long size=0;
 int ok=parallel13(&j,argv[1],"result7.part",&size);
 printf("ok=%d size=%lld\n",ok,size);
 return ok!=atoi(argv[2]);
}

