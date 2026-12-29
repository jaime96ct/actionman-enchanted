/* SPDX-License-Identifier: GPL-3.0-or-later
 * Stage a helper extraction in a private directory on the selected volume.
 * Publish only the application's normal supported output file types.
 */
#include "wfm_ipc10.h"
#include "ready10.h"
#include <dirent.h>
#include <pthread.h>
#include <limits.h>
static pthread_mutex_t w10_publish_lock=PTHREAD_MUTEX_INITIALIZER;

static int w10_remove_stage(const char *path,int depth) {
    if(depth>32)return -1;
    struct stat st;if(lstat(path,&st)!=0)return errno==ENOENT?0:-1;
    if(!S_ISDIR(st.st_mode))return unlink(path);
    DIR *d=opendir(path);if(!d)return -1;
    struct dirent *entry;int rc=0;
    while((entry=readdir(d))){
        if(!strcmp(entry->d_name,".")||!strcmp(entry->d_name,".."))continue;
        char child[2048];
        int n=snprintf(child,sizeof child,"%s/%s",path,entry->d_name);
        if(n<0||(size_t)n>=sizeof child||w10_remove_stage(child,depth+1)!=0){rc=-1;break;}
    }
    closedir(d);if(!rc)rc=rmdir(path);return rc;
}
/* Do not overwrite any existing completed output. For different volumes,
   publish a completed copy only after all writes succeeded. */
static int w10_publish(const char *source,const char *target,volatile int *cancel) {
    struct stat st;
    if(lstat(target,&st)==0 || errno!=ENOENT){errno=EEXIST;return -1;}
    if(rename(source,target)==0)return 0;
    if(errno!=EXDEV)return -1;
    int in=open(source,O_RDONLY|O_NOFOLLOW);if(in<0)return -1;
    char tmp[900];int n=snprintf(tmp,sizeof tmp,"%s.am-copy-XXXXXX",target);
    if(n<0||(size_t)n>=sizeof tmp){close(in);return -1;}
    int out=mkstemp(tmp);if(out<0){close(in);return -1;}
    unsigned char *buf=malloc(1024*1024);int ok=buf!=NULL;
    while(ok){
        if(cancel && *cancel){ok=0;break;}
        ssize_t got=read(in,buf,1024*1024);
        if(got<0 && errno==EINTR)continue;
        if(got<0){ok=0;break;}
        if(!got)break;
        for(ssize_t off=0;off<got;){
            ssize_t w=write(out,buf+off,(size_t)(got-off));
            if(w<0 && errno==EINTR)continue;
            if(w<=0){ok=0;break;}
            off+=w;
        }
    }
    free(buf);close(in);
    if(ok && (fchmod(out,0666)!=0 || fsync(out)!=0))ok=0;
    if(close(out)!=0)ok=0;
    if(ok && (lstat(target,&st)==0 || errno!=ENOENT))ok=0;
    if(ok && rename(tmp,target)==0){if(unlink(source)!=0)slog("WFM10: staged source retained after copy");return 0;}
    unlink(tmp);return -1;
}
static int w10_route(extract_req_t *req,const char *root,const char *rel,int level,int *count) {
    if(level>32 || (req->cancel && *req->cancel))return -1;
    char path[2048];int n=snprintf(path,sizeof path,"%s%s%s",root,*rel?"/":"",rel);
    if(n<0||(size_t)n>=sizeof path)return -1;
    struct stat st;if(lstat(path,&st)!=0)return -1;
    if(S_ISDIR(st.st_mode)){
        DIR *d=opendir(path);if(!d)return -1;
        struct dirent *entry;int rc=0;
        while((entry=readdir(d))){
            if(!strcmp(entry->d_name,".")||!strcmp(entry->d_name,".."))continue;
            char child[1800];n=snprintf(child,sizeof child,"%s%s%s",rel,*rel?"/":"",entry->d_name);
            if(n<0||(size_t)n>=sizeof child||w10_route(req,root,child,level+1,count)!=0){rc=-1;break;}
        }
        closedir(d);return rc;
    }
    if(!S_ISREG(st.st_mode) || !wanted_file(rel))return 0;
    char base[300];safe_filename(rel,base,sizeof base);
    if(!wanted_file(base))return -1;
    int cls=rom_path_classify(rel),upd=cls>=0?cls:req->default_update;
    const char *target=upd && req->update_dir && *req->update_dir?req->update_dir:req->dest_dir;
    char dest[760];n=snprintf(dest,sizeof dest,"%s/%s",target,base);
    if(n<0||(size_t)n>=sizeof dest)return -1;
    pthread_mutex_lock(&w10_publish_lock);
    int rc=w10_publish(path,dest,req->cancel);
    pthread_mutex_unlock(&w10_publish_lock);
    if(rc!=0){slog("WFM10: cannot publish %.120s, errno=%d",base,errno);return -1;}
    ++*count;slog("WFM10: published %s (%lld bytes)",base,(long long)st.st_size);return 0;
}
static void w10_ack_terminal(int fd,uint64_t id,unsigned char *body) {
    unsigned type;uint64_t reply;uint32_t n;
    if(w10_send(fd,W10_ACK,id,NULL,0)==0)(void)w10_read(fd,1000,&type,&reply,body,&n);
}
static void w10_progress(extract_req_t *req,uint64_t total,uint64_t done) {
    if(total>LLONG_MAX||done>LLONG_MAX)return;
    if(req->total_bytes)*req->total_bytes=(long long)total;
    if(req->done_bytes)*req->done_bytes=(long long)done;
}
/* 0 = success, 1 = safe to use libarchive, -1 = preserve archive and stage.
   A dropped connection never causes a second extraction to start blindly. */
static int w10_owned_stage(const char *stage,const char *hex,int create) {
    char marker[900];int n=snprintf(marker,sizeof marker,"%s/.am-stage-owner",stage);
    if(n<0||(size_t)n>=sizeof marker)return 0;
    if(create){
        int fd=open(marker,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
        if(fd<0)return 0;
        ssize_t got=write(fd,hex,64);int ok=got==64 && fsync(fd)==0;close(fd);
        return ok;
    }
    int fd=open(marker,O_RDONLY|O_NOFOLLOW);
    if(fd<0)return 0;
    char data[65];ssize_t got=read(fd,data,sizeof data);close(fd);
    return got==64 && !memcmp(data,hex,64);
}
static int w10_extract(extract_req_t *req) {
    if(!ready10_ext(req->archive_path))return 1;
    const char *root=req->default_update && req->update_dir && *req->update_dir?req->update_dir:req->dest_dir;
    char identity[1800],hex[65],stage[700];
    int n=snprintf(identity,sizeof identity,"%zu:%s|%d|%zu:%s|%s",strlen(req->archive_path),req->archive_path,req->default_update,strlen(req->dest_dir),req->dest_dir,req->update_dir?req->update_dir:"");
    if(n<0||(size_t)n>=sizeof identity)return 1;
    ready10_hex(identity,hex);
    n=snprintf(stage,sizeof stage,"%s/.am-extract-%s",root,hex);
    if(n<0||(size_t)n>=sizeof stage)return 1;
    uint64_t id=UINT64_C(0xa100000000000000);
    for(int i=0;i<14;i++){unsigned v=(unsigned)(hex[i]<='9'?hex[i]-'0':hex[i]-'a'+10);id|=(uint64_t)v<<(52-i*4);}
    struct stat st;int recovering=lstat(stage,&st)==0;
    if(recovering && !S_ISDIR(st.st_mode)){snprintf(req->err,sizeof req->err,"WFM: ruta temporal no valida");return -1;}
    unsigned char *body=malloc(W10_MAX);
    if(!body){snprintf(req->err,sizeof req->err,"WFM: memoria insuficiente");return recovering?-1:1;}
    int fd=w10_connect_diag(body,req->err,sizeof req->err);
    if(fd<0){
        free(body);
        if(recovering){snprintf(req->err,sizeof req->err,"WFM: extraccion anterior pendiente; inicia el helper");return -1;}
        slog("WFM10: %s",req->err);
        return 1;
    }
    if(!recovering){
        if(mkdir(stage,0777)!=0){snprintf(req->err,sizeof req->err,"WFM: crear carpeta temporal (errno %d)",errno);close(fd);free(body);return 1;}
        if(!w10_owned_stage(stage,hex,1)){snprintf(req->err,sizeof req->err,"WFM: fallo al marcar carpeta temporal");w10_remove_stage(stage,0);close(fd);free(body);return 1;}
    }
    if(req->done_bytes)*req->done_bytes=0;
    if(req->total_bytes)*req->total_bytes=0;
    int rc=-1,terminal=0,accepted=recovering,pass_error=0,was_cancelled=0,sent_cancel=0;
    uint64_t rid;unsigned type;uint32_t count;
    long long t=now_ms(),last=t,last_log=t,cancel_at=0;
    slog("WFM10: %s stage %s",recovering?"reattach":"start",stage);
    if(req->report)req->report(req->report_ctx,recovering?"WFM 7-Zip: recuperando extraccion":"WFM 7-Zip: extrayendo archivo");
    if((recovering?w10_send(fd,W10_ATTACH,id,NULL,0):w10_submit(fd,id,req->archive_path,stage,""))<0)goto finish;
    for(;;){
        if(req->cancel && *req->cancel && !sent_cancel){
            if(w10_send(fd,W10_CANCEL,id,NULL,0)<0)break;
            sent_cancel=1;cancel_at=now_ms();
        }
        int got=w10_read(fd,1000,&type,&rid,body,&count);
        if(got<0)break;
        long long now=now_ms();
        if(sent_cancel && now-cancel_at>30000)break;
        if(!got){if(now-last>600000)break;continue;}
        if(rid!=id)continue;
        last=now;
        if(type==W10_ACCEPTED){accepted=1;continue;}
        if(type==W10_PROGRESS && count>=16){
            w10_progress(req,w10_get64(body),w10_get64(body+8));
            if(now-last_log>=10000){
                slog("WFM10: progress %llu/%llu elapsed=%lldms",(unsigned long long)w10_get64(body+8),(unsigned long long)w10_get64(body),now-t);
                last_log=now;
            }
            continue;
        }
        if(type==W10_SNAPSHOT){
            int state=w10_snapshot(body,count,req->archive_path,stage);
            if(!state)break;
            accepted=1;w10_progress(req,w10_get64(body+16),w10_get64(body+24));
            if(state==1)continue;
            terminal=1;rc=state==2?0:-1;was_cancelled=state==4;break;
        }
        if(type==W10_DONE && accepted){rc=0;terminal=1;break;}
        if(type==W10_ERROR){
            if(w10_error_code(body,count,"task_not_found") && recovering){
                /* Only remove a stage we created, after the helper explicitly
                   says there is no such task. The source archive is untouched. */
                if(!sent_cancel && w10_owned_stage(stage,hex,0) && w10_remove_stage(stage,0)==0 &&
                    mkdir(stage,0777)==0 && w10_owned_stage(stage,hex,1)){
                    recovering=accepted=0;
                    slog("WFM10: previous helper task absent; re-extracting retained archive");
                    if(req->report)req->report(req->report_ctx,"WFM 7-Zip: recuperando archivo guardado");
                    if(w10_submit(fd,id,req->archive_path,stage,"")==0)continue;
                }
                snprintf(req->err,sizeof req->err,"WFM: tarea perdida; archivo conservado");
                break;
            }
            if(accepted){
                terminal=1;
                pass_error=w10_error_code(body,count,"archive_password_required")||w10_error_code(body,count,"archive_bad_password");
                was_cancelled=w10_error_code(body,count,"canceled");
            }
            if(!accepted && !w10_error_code(body,count,"duplicate_task_id") && w10_owned_stage(stage,hex,0))
                (void)w10_remove_stage(stage,0);
            if(count>=8){uint32_t a=w10_get32(body),b=w10_get32(body+4);
                if((uint64_t)a+b+8<=count)snprintf(req->err,sizeof req->err,"WFM: %.*s",(int)(a>120?120:a),(char*)body+8);
            }
            break;
        }
    }
finish:
    if(rc==0 && terminal){
        if(req->cancel && *req->cancel){rc=-1;was_cancelled=1;}
        else{
            int files=0;
            if(req->report)req->report(req->report_ctx,"WFM 7-Zip: guardando archivos");
            if(w10_route(req,stage,"",0,&files)!=0 || !files){
                rc=-1;snprintf(req->err,sizeof req->err,"WFM: no se pudo colocar el archivo; revisa la carpeta temporal");
                slog("WFM10: output retained in %s",stage);
                /* Leave terminal task attached for inspection / a later retry. */
                terminal=0;
            }else{
                slog("WFM10: extracted %d file(s), elapsed=%lldms",files,now_ms()-t);
                if(w10_remove_stage(stage,0)!=0)slog("WFM10: staging cleanup incomplete: %s",stage);
                unlink(req->archive_path);
            }
        }
    }
    if(terminal){
        w10_ack_terminal(fd,id,body);
        if(rc<0 && w10_remove_stage(stage,0)==0 && pass_error && !sent_cancel)rc=1;
    }
    if(rc<0 && !req->err[0])snprintf(req->err,sizeof req->err,"%s",was_cancelled?"cancelled":"WFM: tarea interrumpida; archivo conservado");
    close(fd);free(body);
    return rc;
}
