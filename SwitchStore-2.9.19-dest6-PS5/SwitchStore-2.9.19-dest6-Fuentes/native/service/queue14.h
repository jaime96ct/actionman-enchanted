// SPDX-License-Identifier: GPL-3.0-or-later
// One consumer, two producers. Count includes the block being written.
// Ownership is exchanged under lock, so curl can immediately refill a free buffer.
#define CHUNK14 (4u*1024u*1024u)
#define SLOTS14 8
typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t ready;
    pthread_t thread;
    writer7 slots[SLOTS14];
    int first,count,finish,error,peak;
    int *stop;
    job_t *job;
    long long prefix;
} queue14;

static void *disk14(void *arg){
    queue14 *q=arg;
    meter7 m={0};
    long long start=now_ms(),bytes=0,worst=0;
    pthread_mutex_lock(&q->lock);
    for(;;){
        while(!q->count && !q->finish)pthread_cond_wait(&q->ready,&q->lock);
        if(!q->count || q->job->cancel)break;
        writer7 *block=&q->slots[q->first];
        long long pos=block->pos,sz=block->used;
        block->meter=&m;
        pthread_mutex_unlock(&q->lock);
        long long time=now_ms();
        int ok=flush7(block);
        long long end=now_ms();
        pthread_mutex_lock(&q->lock);
        if(!ok){
            q->error=block->error?block->error:EIO;
            __atomic_store_n(q->stop,1,__ATOMIC_RELAXED);
            break;
        }
        if(pos==q->prefix)q->prefix+=sz;
        bytes+=sz;
        if(end-time>worst)worst=end-time;
        q->count--;q->first=(q->first+1)%SLOTS14;
        pthread_cond_broadcast(&q->ready);
        if(end-start>=10000 || (q->finish && !q->count)){
            int peak=q->peak;q->peak=q->count;
            pthread_mutex_unlock(&q->lock);
            slog("disk14 job=%d bytes=%lld dt_ms=%lld write_ms=%lld max_ms=%lld peak=%d",
                q->job->id,bytes,end-start,m.write_ms,worst,peak);
            pthread_mutex_lock(&q->lock);
            bytes=worst=m.write_ms=0;start=end;
        }
    }
    q->finish=1;
    pthread_cond_broadcast(&q->ready);
    pthread_mutex_unlock(&q->lock);
    return NULL;
}
static int enqueue14(writer7 *w){
    queue14 *q=w->ctx;
    long long start=now_ms();
    pthread_mutex_lock(&q->lock);
    while(q->count==SLOTS14 && !q->finish && !q->job->cancel && !q->job->paused &&
          !__atomic_load_n(q->stop,__ATOMIC_RELAXED))
        pthread_cond_wait(&q->ready,&q->lock);
    if(q->finish || q->job->cancel || q->job->paused || __atomic_load_n(q->stop,__ATOMIC_RELAXED)){
        w->error=q->error?q->error:EINTR;
        pthread_mutex_unlock(&q->lock);return 0;
    }
    writer7 *b=&q->slots[(q->first+q->count)%SLOTS14];
    unsigned char *spare=b->buf;
    *b=(writer7){.fd=w->fd,.buf=w->buf,.used=w->used,.pos=w->pos};
    w->buf=spare;w->pos+=w->used;w->used=0;
    if(++q->count>q->peak)q->peak=q->count;
    pthread_cond_broadcast(&q->ready);
    pthread_mutex_unlock(&q->lock);
    w->meter->write_ms+=now_ms()-start;
    return 1;
}
static void free14(queue14 *q){
    for(int i=0;i<SLOTS14;i++)free(q->slots[i].buf);
    pthread_cond_destroy(&q->ready);
    pthread_mutex_destroy(&q->lock);
}
static int begin14(queue14 *q,job_t *job,int *stop){
    memset(q,0,sizeof *q);q->job=job;q->stop=stop;
    if(pthread_mutex_init(&q->lock,NULL))return 0;
    if(pthread_cond_init(&q->ready,NULL)){pthread_mutex_destroy(&q->lock);return 0;}
    for(int i=0;i<SLOTS14;i++){
        q->slots[i].buf=malloc(CHUNK14);
        if(!q->slots[i].buf){free14(q);return 0;}
    }
    if(pthread_create(&q->thread,NULL,disk14,q)){free14(q);return 0;}
    return 1;
}
static void drain14(queue14 *q){
    pthread_mutex_lock(&q->lock);q->finish=1;
    pthread_cond_broadcast(&q->ready);pthread_mutex_unlock(&q->lock);
    pthread_join(q->thread,NULL);
    slog("disk14 end job=%d contiguous=%lld error=%d",q->job->id,q->prefix,q->error);
    free14(q);
}
