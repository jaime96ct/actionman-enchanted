/* SPDX-License-Identifier: GPL-3.0-or-later
 * Host-only mock of the documented WFM IPC. No real downloads or tokens.
 */
#define WFM10_SOCKET "./wfm10.sock"
#include "../native/service/extract.c"
#include <assert.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdarg.h>

void slog(const char *fmt,...){(void)fmt;}
void mkdir_p(const char *p){if(mkdir(p,0777)!=0)assert(errno==EEXIST);}
long long now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (long long)t.tv_sec*1000+t.tv_nsec/1000000;}
int ends_ci(const char *s,const char *end){size_t n=strlen(s),m=strlen(end);return n>=m && !strcasecmp(s+n-m,end);}
int contains_ci(const char *s,const char *sub){return strcasestr(s,sub)!=NULL;}
void safe_filename(const char *s,char *out,size_t cap){const char *base=strrchr(s,'/');snprintf(out,cap,"%s",base?base+1:s);}
static void write_fixture(const char *p,const char *data){FILE *f=fopen(p,"wb");assert(f);assert(fputs(data,f)>=0);assert(fclose(f)==0);}
static void stage_path(extract_req_t *req,char *out,size_t cap){
    const char *root=req->default_update?req->update_dir:req->dest_dir;
    char identity[1800],hex[65];
    snprintf(identity,sizeof identity,"%zu:%s|%d|%zu:%s|%s",strlen(req->archive_path),req->archive_path,req->default_update,strlen(req->dest_dir),req->dest_dir,req->update_dir);
    ready10_hex(identity,hex);snprintf(out,cap,"%s/.am-extract-%s",root,hex);
}
enum {SUCCESS,FAILURE,INTERRUPT,ATTACH,LOST};
static void mock_server(int srv,extract_req_t *req,int mode){
    int fd=accept(srv,NULL,NULL);assert(fd>=0);
    unsigned char *body=malloc(W10_MAX);assert(body);
    unsigned type;uint64_t id;uint32_t n;
    assert(w10_read(fd,5000,&type,&id,body,&n)==1 && type==W10_PING && n==0);
    assert(w10_send(fd,W10_PONG,id,NULL,0)==0);
    assert(w10_read(fd,5000,&type,&id,body,&n)==1);
    char stage[700];stage_path(req,stage,sizeof stage);
    if(mode==LOST){
        assert(type==W10_ATTACH && n==0);
        const char *code="task_not_found";size_t z=strlen(code);
        w10_put32(body,(uint32_t)z);w10_put32(body+4,0);memcpy(body+8,code,z);
        assert(w10_send(fd,W10_ERROR,id,body,(uint32_t)(8+z))==0);
        assert(w10_read(fd,5000,&type,&id,body,&n)==1);
        mode=SUCCESS;
    }
    if(mode==ATTACH){
        assert(type==W10_ATTACH && n==0);
        size_t a=strlen(req->archive_path),b=strlen(stage),z=52+a+b;
        memset(body,0,z);w10_put32(body,2);w10_put32(body+4,1);w10_put32(body+12,1);
        w10_put64(body+16,20);w10_put64(body+24,20);
        w10_put32(body+44,(uint32_t)a);w10_put32(body+48,(uint32_t)b);
        memcpy(body+52,req->archive_path,a);memcpy(body+52+a,stage,b);
        assert(w10_send(fd,W10_SNAPSHOT,id,body,(uint32_t)z)==0);
    }else{
        assert(type==W10_EXTRACT && n>=24 && w10_get32(body+4)==0 && w10_get32(body+8)==1);
        uint32_t a=w10_get32(body+16),b=w10_get32(body+20);
        assert(n==24+a+b && a==strlen(req->archive_path) && b==strlen(stage));
        assert(!memcmp(body+24,req->archive_path,a) && !memcmp(body+24+a,stage,b));
        assert(w10_send(fd,W10_ACCEPTED,id,NULL,0)==0);
        if(mode==FAILURE){
            const char *code="archive_io_error";size_t z=strlen(code);
            w10_put32(body,(uint32_t)z);w10_put32(body+4,0);memcpy(body+8,code,z);
            assert(w10_send(fd,W10_ERROR,id,body,(uint32_t)(8+z))==0);
        }else{
            char f[900];snprintf(f,sizeof f,"%s/base.nsp",stage);write_fixture(f,"base");
            snprintf(f,sizeof f,"%s/update_v2.nsp",stage);write_fixture(f,"update");
            w10_put64(body,20);w10_put64(body+8,20);
            assert(w10_send(fd,W10_PROGRESS,id,body,16)==0);
            if(mode==INTERRUPT){free(body);close(fd);close(srv);_exit(0);}
            assert(w10_send(fd,W10_DONE,id,NULL,0)==0);
        }
    }
    assert(w10_read(fd,5000,&type,&id,body,&n)==1 && type==W10_ACK);
    assert(w10_send(fd,W10_DONE,id,NULL,0)==0);
    free(body);close(fd);close(srv);_exit(0);
}
static int with_mock(extract_req_t *req,int mode){
    int srv=socket(AF_UNIX,SOCK_STREAM,0);assert(srv>=0);
    struct sockaddr_un a;memset(&a,0,sizeof a);a.sun_family=AF_UNIX;
    snprintf(a.sun_path,sizeof a.sun_path,"%s",WFM10_SOCKET);
    assert(bind(srv,(struct sockaddr*)&a,sizeof a)==0);assert(listen(srv,1)==0);
    pid_t pid=fork();assert(pid>=0);if(!pid)mock_server(srv,req,mode);
    close(srv);int rc=extract_archive(req),status;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && WEXITSTATUS(status)==0);
    assert(unlink(WFM10_SOCKET)==0);return rc;
}
static void zip_fixture(const char *p){
    struct archive *a=archive_write_new();assert(a);
    assert(archive_write_set_format_zip(a)==ARCHIVE_OK);
    assert(archive_write_open_filename(a,p)==ARCHIVE_OK);
    struct archive_entry *x=archive_entry_new();archive_entry_set_pathname(x,"fallback.nsp");
    archive_entry_set_filetype(x,AE_IFREG);archive_entry_set_perm(x,0666);archive_entry_set_size(x,3);
    assert(archive_write_header(a,x)==ARCHIVE_OK);assert(archive_write_data(a,"zip",3)==3);
    archive_entry_free(x);assert(archive_write_close(a)==ARCHIVE_OK);archive_write_free(a);
}
int main(void){
    signal(SIGPIPE,SIG_IGN);
    char temp[]="wfm10-test-XXXXXX";assert(mkdtemp(temp));assert(chdir(temp)==0);
    mkdir_p("rom");mkdir_p("upd");char here[1024];assert(getcwd(here,sizeof here));
    char rom[1100],upd[1100],src[1100],stage[700],a[65],b[65],name[90];
    snprintf(rom,sizeof rom,"%s/rom",here);snprintf(upd,sizeof upd,"%s/upd",here);snprintf(src,sizeof src,"%s/ready.rar",here);
    long long done=0,total=0;volatile int cancel=0;
    extract_req_t req={.archive_path=src,.dest_dir=rom,.update_dir=upd,.default_update=1,.cancel=&cancel,.done_bytes=&done,.total_bytes=&total};
    ready10_key(1,"game","test","https://example.invalid/a",a);
    ready10_key(1,"update","test","https://example.invalid/a",b);assert(strcmp(a,b));ready10_name(a,".rar",name,sizeof name);assert(strlen(name)==74);
    write_fixture(src,"test only");assert(with_mock(&req,FAILURE)==-1 && access(src,F_OK)==0);stage_path(&req,stage,sizeof stage);assert(access(stage,F_OK)!=0);
    assert(with_mock(&req,INTERRUPT)==-1 && access(src,F_OK)==0 && access(stage,F_OK)==0);
    assert(with_mock(&req,ATTACH)==0 && access(src,F_OK)!=0 && access(stage,F_OK)!=0);
    assert(access("rom/base.nsp",F_OK)==0 && access("upd/update_v2.nsp",F_OK)==0 && done==20 && total==20);
    assert(unlink("rom/base.nsp")==0 && unlink("upd/update_v2.nsp")==0);
    write_fixture(src,"test only");assert(with_mock(&req,INTERRUPT)==-1 && access(src,F_OK)==0);
    assert(with_mock(&req,LOST)==0 && access(src,F_OK)!=0 && access(stage,F_OK)!=0);
    assert(unlink("rom/base.nsp")==0 && unlink("upd/update_v2.nsp")==0);
    write_fixture(src,"test only");assert(with_mock(&req,SUCCESS)==0 && access(src,F_OK)!=0);
    snprintf(src,sizeof src,"%s/fallback.zip",here);zip_fixture(src);
    assert(extract_archive(&req)==0 && access("upd/fallback.nsp",F_OK)==0 && access(src,F_OK)!=0);
    assert(unlink("upd/fallback.nsp")==0);
    zip_fixture(src);
    req.extract_mode=1;
    assert(extract_archive(&req)<0 && strstr(req.err,"WFM") && access(src,F_OK)==0);
    req.extract_mode=2;
    assert(extract_archive(&req)==0 && access("upd/fallback.nsp",F_OK)==0 && access(src,F_OK)!=0);
    puts("OK: strict WFM retention and explicit libarchive");
    puts("OK: archive identity, WFM progress, error retention, detach/reattach, destination routing, fallback ZIP");
}
