/* HTTPS intermediaries only. Never hand a wrapper to the download engine. */
static int public23(unsigned long ip){
    unsigned long a=ip>>24,b=(ip>>16)&255,c=(ip>>8)&255;
    return a>0 && a<224 && a!=10 && a!=127 && !(a==100&&b>=64&&b<=127) &&
        !(a==169&&b==254) && !(a==172&&b>=16&&b<=31) &&
        !(a==192&&(b==168||(b==0&&(c==0||c==2))||(b==88&&c==99))) &&
        !(a==198&&(b==18||b==19||(b==51&&c==100))) && !(a==203&&b==0&&c==113);
}
static int safe23(const char *u){
    if(strncasecmp(u,"https://",8)||strlen(u)>=2399)return 0;
    const char *h=u+8;
    size_t n=strcspn(h,"/?#");
    if(n<4||n>253||!isalpha((unsigned char)h[n-1])||!memchr(h,'.',n))return 0;
    for(size_t i=0;i<n;i++){
        unsigned char c=h[i];
        if(!isalnum(c)&&c!='-'&&c!='.')return 0;
        if(c=='.'&&(!i||h[i-1]=='.'))return 0;
    }
    for(;*u;u++)if((unsigned char)*u<=32||*u==127||*u=='\\')return 0;
    return 1;
}
typedef int (*step23)(const char*,char*,void*);
static int resolve23(const char *start,char *out,step23 probe,void *ctx){
    if(!safe23(start))return 0;
    char (*path)[2400]=calloc(6,2400);
    if(!path)return 0;
    int ok=0;
    strcpy(path[0],start);
    for(int i=0;i<6;i++){
        char *u=path[i];
        if(!safe23(u))break;
        for(int k=0;k<i;k++)if(!strcmp(path[k],u))goto finish23;
        if(target22(u)){strcpy(out,u);ok=1;break;}
        if(i==5)break;
        if(!decode23(u,path[i+1],2400)&&(!probe||!probe(u,path[i+1],ctx)))break;
    }
finish23:
    free(path);return ok;
}
#ifndef TB_TEST
typedef struct {long long until;int left;} budget23;
static curl_socket_t open23(void *ctx,curlsocktype purpose,struct curl_sockaddr *addr){
    (void)ctx;
    if(purpose!=CURLSOCKTYPE_IPCXN||addr->family!=AF_INET||addr->addrlen<sizeof(struct sockaddr_in))return CURL_SOCKET_BAD;
    struct sockaddr_in sa;memcpy(&sa,&addr->addr,sizeof sa);
    if(ntohs(sa.sin_port)!=443||!public23(ntohl(sa.sin_addr.s_addr)))return CURL_SOCKET_BAD;
    return socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
}
static int probe23(const char *u,char *out,void *ctx){
    budget23 *b=ctx;
    long long ms=b->until-now_ms();
    if(ms<100||b->left<=0)return 0;
    b->left--;
    CURL *c=curl_new();if(!c)return 0;
    curl_common(c,2);
    int ok=0;long status=0;char *to=NULL;
    if(curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L)||
       curl_easy_setopt(c,CURLOPT_FRESH_CONNECT,1L)||
       curl_easy_setopt(c,CURLOPT_FORBID_REUSE,1L)||
       curl_easy_setopt(c,CURLOPT_PROXY,"")||
       curl_easy_setopt(c,CURLOPT_IPRESOLVE,CURL_IPRESOLVE_V4)||
       curl_easy_setopt(c,CURLOPT_OPENSOCKETFUNCTION,open23)||
       curl_easy_setopt(c,CURLOPT_NOBODY,1L)||
       curl_easy_setopt(c,CURLOPT_TIMEOUT_MS,(long)(ms>1700?1700:ms))||
       curl_easy_setopt(c,CURLOPT_URL,u))goto end23;
    if(curl_easy_perform(c)==CURLE_OK){
        curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&status);
        curl_easy_getinfo(c,CURLINFO_REDIRECT_URL,&to);
        if(status>=300&&status<400&&to&&safe23(to)){strcpy(out,to);ok=1;}
    }
end23:
    slog("resolve23 http=%ld redirect=%d",status,ok);
    curl_easy_reset(c);curl_dispose(c);
    return ok;
}
#endif
