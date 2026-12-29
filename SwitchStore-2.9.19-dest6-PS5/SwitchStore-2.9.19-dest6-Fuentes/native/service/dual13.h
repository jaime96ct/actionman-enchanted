// SPDX-License-Identifier: GPL-3.0-or-later
// Independent easy handles and independent file offsets. Never resume a sparse tail.
#include <pthread.h>
#include "queue14.h"
static pthread_mutex_t progress_lock13=PTHREAD_MUTEX_INITIALIZER;
typedef struct {
    range7 r;
    meter7 m;
    queue14 *queue;
    job_t *job;
    const char *url;
    int *stop;
    long long *received;
    int ok;
} lane13;

static int stop13(void *arg,curl_off_t a,curl_off_t b,curl_off_t c,curl_off_t d){
    (void)a;(void)b;(void)c;(void)d;
    lane13 *x=arg;
    return x->job->paused || x->job->cancel || __atomic_load_n(x->stop,__ATOMIC_RELAXED);
}
static size_t data13(char *p,size_t a,size_t b,void *arg){
    lane13 *x=arg;
    if(stop13(x,0,0,0,0))return 0;
    long long before=x->r.got;
    size_t n=body7(p,a,b,&x->r);
    if(x->received && x->r.got>before){
        __atomic_add_fetch(x->received,x->r.got-before,__ATOMIC_RELAXED);
    }
    return n;
}
static int progress13(void *arg,curl_off_t a,curl_off_t b,curl_off_t c,curl_off_t d){
    lane13 *x=arg;
    if(x->received){
        pthread_mutex_lock(&progress_lock13);
        x->job->got=__atomic_load_n(x->received,__ATOMIC_RELAXED);
        pthread_mutex_unlock(&progress_lock13);
    }
    return stop13(arg,a,b,c,d);
}
static void *run13(void *arg){
    lane13 *x=arg;range7 *r=&x->r;
    x->m=(meter7){.id=x->job->id,.streams=x->received?2:1,.lane=x->received?(r->lo?2:1):0,.start=now_ms()};
    x->m.last=x->m.start;
    int fd=r->w.fd;
    if(!setup7(r,x->url,fd,&x->m))goto done;
    if(x->queue){
        free(r->w.buf);r->w.buf=malloc(CHUNK14);
        if(!r->w.buf)goto done;
        r->w.capacity=CHUNK14;r->w.submit=enqueue14;r->w.ctx=x->queue;
    }
    CURL *c=r->easy;
#define OPT13(k,v) if(curl_easy_setopt(c,CURLOPT_##k,v)!=CURLE_OK)goto done
    OPT13(SOCKOPTFUNCTION,receive_buffer11);
    OPT13(NOPROGRESS,0L);
    OPT13(XFERINFOFUNCTION,progress13);
    OPT13(XFERINFODATA,x);
    OPT13(WRITEFUNCTION,data13);
    OPT13(WRITEDATA,x);
    if(!x->received){OPT13(TIMEOUT,12L);}
#ifndef FIXTURE13
    OPT13(REFERER,x->job->browser_url[0]?x->job->browser_url:"https://romslab.com/");
    cookies_apply_browser(c,x->url);
#endif
#undef OPT13
    x->ok=curl_easy_perform(c)==CURLE_OK && complete7(r);
done:
    if(!x->ok)__atomic_store_n(x->stop,1,__ATOMIC_RELAXED);
    if(x->received)tick7(&x->m,1);
    release7(r,NULL);
    return NULL;
}
static int parallel13(job_t *j,const char *url,const char *part,long long *total){
    char tmp[640];int stop=0,ok=0;long long received=0;
    if(strncasecmp(url,"https://",8) || j->paused || j->cancel)return 0;
    if(snprintf(tmp,sizeof tmp,"%s.dual13",part)>=(int)sizeof tmp)return 0;
    unlink(tmp);
    int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0)return 0;
    lane13 probe={.job=j,.url=url,.stop=&stop,.r={.w={.fd=fd}}};
    run13(&probe);
    long long size=probe.r.total;
    size_t len=strlen(probe.r.tag);
    if(!probe.ok || size<8LL*1024*1024 || (*total>0 && *total!=size) ||
       len<2 || probe.r.tag[0]!='"' || probe.r.tag[len-1]!='"'){
        slog("dual13 job=%d single: probe HTTP=%d valid=%d size=%lld strongTag=%d",j->id,probe.r.status,probe.r.valid,size,len>=2 && probe.r.tag[0]=='"');
        goto end;
    }
    int fd2=open(tmp,O_WRONLY);
    if(fd2<0)goto end;
    long long mid=size/2;
    lane13 x[2]={0};
    for(int i=0;i<2;i++){
        x[i]=(lane13){.job=j,.url=url,.stop=&stop,.received=&received,
            .r={.lo=i?mid:0,.hi=i?size-1:mid-1,.total=size,.expect=probe.r.tag,.w={.fd=i?fd2:fd}}};
    }
    queue14 q;
    if(!begin14(&q,j,&stop)){close(fd2);goto end;}
    x[0].queue=x[1].queue=&q;
    pthread_t th;
    if(pthread_create(&th,NULL,run13,&x[1])!=0){drain14(&q);close(fd2);goto end;}
    j->total=size;j->got=0;
    slog("dual13 job=%d streams=2 size=%lld",j->id,size);
    run13(&x[0]);
    pthread_join(th,NULL);
    drain14(&q);
    struct stat st;
    int second=close(fd2);
    ok=!q.error && !second && x[0].ok && x[1].ok && !j->cancel && !j->paused &&
        fstat(fd,&st)==0 && st.st_size==size && dl_file_magic_ok(tmp);
    slog("dual13 job=%d ok=%d first=%lld second=%lld",j->id,ok,x[0].r.got,x[1].r.got);
    if(!ok && j->paused && !j->cancel && q.prefix>0 && !q.error &&
       !ftruncate(fd,q.prefix) && dl_file_magic_ok(tmp) && !rename(tmp,part))
        j->got=q.prefix;
end:
    if(close(fd))ok=0;
    if(ok && !rename(tmp,part)){*total=size;j->got=size;return 1;}
    unlink(tmp);
    if(!j->paused)j->got=0;
    return 0;
}
