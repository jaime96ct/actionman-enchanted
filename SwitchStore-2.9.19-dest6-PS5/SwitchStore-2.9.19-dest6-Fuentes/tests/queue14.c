#define main fixture_main
#include "integration13.c"
#undef main
int main(void){
    job_t job={.id=14};
    int stop=0;
    queue14 q;
    meter7 m={.last=now_ms()};
    FILE *file=tmpfile();assert(file);
    int fd=fileno(file);
    writer7 w={.fd=fd,.pos=0,.capacity=CHUNK14,.buf=malloc(CHUNK14),
               .submit=enqueue14,.ctx=&q,.meter=&m};
    assert(w.buf && begin14(&q,&job,&stop));
    for(int i=0;i<20;i++){
        memset(w.buf,i,CHUNK14);
        w.used=CHUNK14;assert(flush7(&w));
    }
    drain14(&q);
    assert(!q.error && q.prefix==20LL*CHUNK14);
    for(int i=0;i<20;i++){
        assert(pread(fd,w.buf,CHUNK14,(off_t)i*CHUNK14)==CHUNK14);
        for(size_t k=0;k<CHUNK14;k++)assert(w.buf[k]==i);
    }
    for(int i=0;i<2;i++){
        job.paused=i==0;job.cancel=i==1;
        assert(begin14(&q,&job,&stop));w.used=4;w.error=0;
        assert(!flush7(&w));drain14(&q);assert(q.prefix==0);
    }
    job.cancel=job.paused=0;
    assert(begin14(&q,&job,&stop));
    w.fd=-1;w.error=0;w.used=8;assert(flush7(&w));drain14(&q);
    assert(stop && q.error && !q.prefix);
    free(w.buf);fclose(file);puts("queue14 OK");return 0;
}
