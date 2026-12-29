#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <errno.h>
static long long written;
static long long now_ms(void){return 0;}
static ssize_t sink(int fd,const void *data,size_t len){
    assert(fd==42 && len>0 && len<=1048576);
    const unsigned char *p=data;
    size_t take=len>400003?400003:len;
    assert(p[0]==(unsigned char)written && p[take-1]==(unsigned char)(written+take-1));
    written+=take;return take;
}
#define TEST7
#define slog(...) ((void)0)
#define write sink
#define lseek(...) (abort(),-1)
#include "../native/service/transfer7.h"
int main(void){
    static unsigned char input[65536],buf[BLOCK7];
    for(int i=0;i<65536;i++)input[i]=(unsigned char)i;
    meter7 m={.streams=1};
    writer7 w={.fd=42,.buf=buf,.pos=-1,.meter=&m};
    long long total=5391127559LL;
    while(m.bytes<total){
        long long rem=total-m.bytes;
        assert(store7(&w,(const char*)input,rem<65536?rem:65536));
    }
    assert(flush7(&w) && written==total && m.bytes==total && !w.used);
    puts("Sequential 5391127559 bytes, short writes, no seeks: OK");
}
