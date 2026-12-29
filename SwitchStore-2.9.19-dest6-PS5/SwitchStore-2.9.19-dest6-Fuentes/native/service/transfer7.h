// SPDX-License-Identifier: GPL-3.0-or-later
// One worker owns the output descriptor. curl_multi serializes all callbacks.
#define BLOCK7 1048576
typedef struct {long long start,last,bytes,previous,write_ms;int id,streams,lane;} meter7;
static void tick7(meter7 *m,int end){
    long long t=now_ms(),dt=t-m->last;
    if(!end && dt<10000)return;
    if(dt>0)slog("perf7 job=%d streams=%d rx_KiBs=%lld received=%lld dt_ms=%lld %s=%lld elapsed_ms=%lld lane=%d",
        m->id,m->streams,(m->bytes-m->previous)*1000/1024/dt,m->bytes,dt,m->lane?"queue_ms":"write_ms",m->write_ms,t-m->start,m->lane);
    m->last=t;m->write_ms=0;m->previous=m->bytes;
}
typedef struct writer7 {int fd,error;size_t capacity;void *ctx;int (*submit)(struct writer7 *);unsigned char *buf;size_t used;long long pos;meter7 *meter;} writer7;
static int flush7(writer7 *w){
    if(w->error)return 0;
    if(!w->used)return 1;
    if(w->submit)return w->submit(w);
    long long t=now_ms();
    if(w->pos>=0 && lseek(w->fd,w->pos,SEEK_SET)!=w->pos){w->error=errno?errno:EIO;return 0;}
    size_t off=0;
    while(off<w->used){
        ssize_t n=write(w->fd,w->buf+off,w->used-off);
        if(n<0 && errno==EINTR)continue;
        if(n<=0){w->error=errno?errno:EIO;return 0;}
        off+=(size_t)n;
    }
    if(w->pos>=0)w->pos+=off;
    w->used=0;w->meter->write_ms+=now_ms()-t;return 1;
}
static int store7(writer7 *w,const char *p,size_t n){
    while(n){
        size_t capacity=w->capacity?w->capacity:BLOCK7;
        size_t k=capacity-w->used;if(k>n)k=n;
        memcpy(w->buf+w->used,p,k);w->used+=k;p+=k;n-=k;
        w->meter->bytes+=k;
        if(w->used==capacity && !flush7(w))return 0;
    }
    tick7(w->meter,0);return 1;
}
typedef struct {
    writer7 w;long long lo,hi,total,got;int status,valid,bad;
    char tag[256];const char *expect;
#ifndef TEST7
    CURL *easy;int added;
#endif
} range7;
static size_t head7(char *p,size_t a,size_t b,void *arg){
    range7 *r=arg;size_t n=a*b;char line[512];
    if(n>=sizeof line){
        if(n>=5 && (!strncasecmp(p,"ETag:",5)||!strncasecmp(p,"Conte",5)))r->bad=1;
        return n;
    }
    memcpy(line,p,n);line[n]=0;
    line[strcspn(line,"\r\n")]=0;
    if(!strncmp(line,"HTTP/",5)){
        char *s=strchr(line,' ');r->status=s?atoi(s+1):0;
        r->valid=r->bad=0;r->tag[0]=0;
    }else if(!strncasecmp(line,"Content-Range:",14)){
        long long start,end,total;char junk;
        if(r->valid || sscanf(line+14," bytes %lld-%lld/%lld%c",&start,&end,&total,&junk)!=3 ||
           start!=r->lo || end!=r->hi || total<=end || (r->total && total!=r->total))r->bad=1;
        else {r->valid=1;r->total=total;}
    }else if(!strncasecmp(line,"ETag:",5)){
        char *s=line+5;while(*s==' '||*s=='\t')s++;
        if(strlen(s)>=sizeof r->tag)r->bad=1;
        else strcpy(r->tag,s);
    }else if(!strncasecmp(line,"Content-Encoding:",17) && !strstr(line,"identity"))r->bad=1;
    else if(!strncasecmp(line,"Content-Type:",13) && (strstr(line,"text/")||strstr(line,"json")))r->bad=1;
    return n;
}
static size_t body7(char *p,size_t a,size_t b,void *arg){
    range7 *r=arg;size_t n=a*b;
    if(r->status>=300 && r->status<400)return n;
    if(r->status!=206 || r->bad || !r->valid || (r->expect && strcmp(r->tag,r->expect)) ||
       (long long)n>r->hi-r->lo+1-r->got || !store7(&r->w,p,n))return 0;
    r->got+=n;return n;
}
static int complete7(range7 *r){
    return r->status==206 && r->valid && !r->bad && r->got==r->hi-r->lo+1 && flush7(&r->w);
}
#ifndef TEST7
static int setup7(range7 *r,const char *url,int fd,meter7 *m){
    r->w=(writer7){.fd=fd,.pos=r->lo,.buf=malloc(BLOCK7),.meter=m};
    CURL *c=r->easy=curl_new();if(!c||!r->w.buf)return 0;
    curl_common(c,0);
    char range[80];snprintf(range,sizeof range,"%lld-%lld",r->lo,r->hi);
#define SET7(k,v) if(curl_easy_setopt(c,CURLOPT_##k,v)!=CURLE_OK)return 0
    SET7(URL,url);SET7(RANGE,range);SET7(REDIR_PROTOCOLS_STR,"https");
    SET7(AUTOREFERER,0L);SET7(ACCEPT_ENCODING,"identity");
    SET7(HEADERFUNCTION,head7);SET7(HEADERDATA,r);
    SET7(WRITEFUNCTION,body7);SET7(WRITEDATA,r);
    SET7(LOW_SPEED_LIMIT,1024L);SET7(LOW_SPEED_TIME,30L);
    SET7(FRESH_CONNECT,1L);SET7(HTTP_VERSION,(long)CURL_HTTP_VERSION_1_1);
#undef SET7
    return 1;
}
static void release7(range7 *r,CURLM *multi){
    if(r->easy){
        if(r->added)curl_multi_remove_handle(multi,r->easy);
        curl_easy_reset(r->easy);curl_dispose(r->easy);
    }
    free(r->w.buf);
}
static int run7(job_t *j,range7 *r,int count,meter7 *m,char **cdn){
    CURLM *multi=curl_multi_init();if(!multi)return 0;
    int ok=0,live=0,done=0;
    for(int i=0;i<count;i++){
        if(curl_multi_add_handle(multi,r[i].easy)!=CURLM_OK)goto finish;
        r[i].added=1;
    }
    do{
        if(j->cancel || j->paused)goto finish;
        if(curl_multi_perform(multi,&live)!=CURLM_OK)goto finish;
        j->got=m->bytes;tick7(m,0);
        int q;CURLMsg *msg;
        while((msg=curl_multi_info_read(multi,&q))){
            if(msg->msg!=CURLMSG_DONE)continue;
            if(msg->data.result!=CURLE_OK){
                long http=0;curl_easy_getinfo(msg->easy_handle,CURLINFO_RESPONSE_CODE,&http);
                slog("perf7 range HTTP=%ld curl=%d",http,(int)msg->data.result);goto finish;
            }
            done++;
        }
        if(live && curl_multi_poll(multi,NULL,0,200,NULL)!=CURLM_OK)goto finish;
    }while(live);
    if(done!=count)goto finish;
    for(int i=0;i<count;i++)if(!complete7(r+i))goto finish;
    if(cdn){
        char *url=NULL;long hops=0;
        curl_easy_getinfo(r->easy,CURLINFO_REDIRECT_COUNT,&hops);
        curl_easy_getinfo(r->easy,CURLINFO_EFFECTIVE_URL,&url);
        if(hops<1 || !url || strncmp(url,"https://",8) || strlen(url)>16384)goto finish;
        *cdn=strdup(url);if(!*cdn)goto finish;
    }
    ok=1;
finish:
    for(int i=0;i<count;i++)if(r[i].added){curl_multi_remove_handle(multi,r[i].easy);r[i].added=0;}
    curl_multi_cleanup(multi);return ok;
}
static int parallel7(job_t *j,const char *ids,const char *part,long long *size){
    char request[512]={0},tmp[640];char *cdn=NULL;
    snprintf(tmp,sizeof tmp,"%s.ranges",part);
    int fd=open(tmp,O_CREAT|O_TRUNC|O_WRONLY,0600);if(fd<0)return 0;
    meter7 m={.id=j->id,.streams=1,.start=now_ms()};m.last=m.start;
    range7 probe={.hi=BLOCK7-1},ranges[8]={0};int ok=0;
    if(!tb_request_url(ids,request,sizeof request)||!setup7(&probe,request,fd,&m)||
       !run7(j,&probe,1,&m,&cdn)||probe.total<8LL*BLOCK7||probe.total>(1LL<<40)||!dl_file_magic_ok(tmp))goto end;
    long long remaining=probe.total-BLOCK7;
    int count=remaining>=256LL*BLOCK7?8:remaining>=64LL*BLOCK7?4:2;
    m.streams=count;j->total=probe.total;
    slog("perf7 job=%d valid range, streams=%d bytes=%lld",j->id,count,probe.total);
    for(int i=0;i<count;i++){
        range7 *r=ranges+i;
        r->lo=BLOCK7+remaining*i/count;r->hi=BLOCK7+remaining*(i+1)/count-1;
        r->total=probe.total;r->expect=*probe.tag?probe.tag:NULL;
        if(!setup7(r,cdn,fd,&m))goto end;
    }
    if(!run7(j,ranges,count,&m,NULL))goto end;
    struct stat st;
    if(!fstat(fd,&st) && st.st_size==probe.total && m.bytes==probe.total)ok=1;
end:
    tick7(&m,1);
    release7(&probe,NULL);
    for(int i=0;i<8;i++)release7(ranges+i,NULL);
    tb_clear(request,sizeof request);
    if(cdn){tb_clear(cdn,strlen(cdn));free(cdn);}
    if(close(fd))ok=0;
    if(ok && !j->cancel && !rename(tmp,part)){*size=probe.total;return 1;}
    unlink(tmp);j->got=j->total=0;
    slog("perf7 job=%d parallel stopped, %s",j->id,j->cancel?"cancelled":"single stream fallback");
    return 0;
}
#endif
