#include <fcntl.h>
#include <unistd.h>
int main(void) {
    static const char message[]="check24: main OK\n";
    int fd=open("/data/check24.txt", O_WRONLY|O_CREAT|O_APPEND|O_NOFOLLOW, 0600);
    int ok=0;
    if(fd>=0){
        ok=write(fd,message,sizeof message-1)==(ssize_t)(sizeof message-1);
        close(fd);
    }
    /* A short observation window even when file access is denied. */
    sleep(30);
    return ok?0:1;
}
