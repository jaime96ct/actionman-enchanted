/* One atomic record per slot. Never persist API keys, cookies or resolved URLs. */
static void path24(int i,char *path,size_t cap){
    snprintf(path,cap,DATA_ROOT "/pending24-%d.json",i);
}
static void forget24(job_t *j){
    char path[512];path24((int)(j-g_jobs),path,sizeof path);unlink(path);
}
static int save24(job_t *j){
    char path[512],tmp[540];path24((int)(j-g_jobs),path,sizeof path);
    snprintf(tmp,sizeof tmp,"%s.new",path);
    cJSON *o=cJSON_CreateObject();if(!o)return 0;
    int valid=cJSON_AddNumberToObject(o,"id",j->id)&&cJSON_AddNumberToObject(o,"wp",j->wp_id)&&
        cJSON_AddNumberToObject(o,"paused",!!j->paused)&&cJSON_AddStringToObject(o,"url",j->option_url)&&
        cJSON_AddStringToObject(o,"title",j->title)&&cJSON_AddStringToObject(o,"host",j->host)&&
        cJSON_AddStringToObject(o,"kind",j->kind)&&cJSON_AddStringToObject(o,"rom",j->rom_dir)&&
        cJSON_AddStringToObject(o,"upd",j->upd_dir)&&cJSON_AddStringToObject(o,"filename",j->expected_filename);
    char *data=valid?cJSON_PrintUnformatted(o):NULL;cJSON_Delete(o);
    if(!data)return 0;
    unlink(tmp);
    int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL,0600);
    int ok=0;
    if(fd>=0){
        size_t n=strlen(data);
        ok=write(fd,data,n)==(ssize_t)n;
        if(close(fd)!=0)ok=0;
        if(ok)ok=rename(tmp,path)==0;
        if(!ok)unlink(tmp);
    }
    free(data);return ok;
}
static int read24(int i,job_t *j){
    char path[512],buf[12288];path24(i,path,sizeof path);
    FILE *fp=fopen(path,"rb");if(!fp)return 0;
    size_t n=fread(buf,1,sizeof buf,fp);int bad=ferror(fp);fclose(fp);
    if(!n||bad||n==sizeof buf)return 0;
    cJSON *o=cJSON_ParseWithLength(buf,n);if(!o)return 0;
    int id=ji(o,"id",0),wp=ji(o,"wp",0),ok=0;
    if(id<=0||id>1000000000||wp<=0||!url_is_http(js(o,"url")))goto end;
#define READ24(field,k) do {const char *v=js(o,k);if(strlen(v)>=sizeof j->field)goto end;strcpy(j->field,v);}while(0)
    READ24(title,"title");READ24(host,"host");READ24(kind,"kind");READ24(option_url,"url");
    READ24(rom_dir,"rom");READ24(upd_dir,"upd");READ24(expected_filename,"filename");
#undef READ24
    if(!*j->host || !*j->rom_dir || !*j->upd_dir || strpbrk(j->expected_filename,"/\\") ||
        strpbrk(j->option_url,"\r\n"))goto end;
    j->id=id;j->wp_id=wp;j->paused=!!ji(o,"paused",0);j->restored24=1;ok=1;
end:
    cJSON_Delete(o);return ok;
}
