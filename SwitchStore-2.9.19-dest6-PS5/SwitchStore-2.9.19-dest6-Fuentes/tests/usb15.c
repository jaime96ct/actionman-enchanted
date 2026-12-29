#include <assert.h>
#include <stdlib.h>
#include <string.h>
static long long now_ms(void){return 123;}
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#define lstat(path,st) (errno=EPERM,-1)
#include "../native/service/usb15.h"
int main(void){
    char root[]="/tmp/usb17-XXXXXX",dir[256],file[512];
    assert(mkdtemp(root));
    snprintf(dir,sizeof dir,"%s/ActionMan-temp",root);
    assert(!usb17_check(root,dir,1));
    assert(!usb17_check(root,dir,2));
    snprintf(file,sizeof file,"%s/check17-3-123.tmp",dir);
    int fd=open(file,O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(fd>=0 && write(fd,"abc",3)==3 && close(fd)==0);
    struct stat st;
    assert(lstat(file,&st)<0 && errno==EPERM);
    assert(usb17_archive(file,&st) && st.st_size==3);
    char link[600];snprintf(link,sizeof link,"%s.link",file);
    assert(!symlink(file,link));assert(!usb17_archive(link,&st));assert(!unlink(link));
    assert(!strcmp(usb17_check(root,dir,3),"crear prueba") && errno==EEXIST);
    assert(!unlink(file) && !rmdir(dir));
    assert(!symlink(root,dir));
    assert(!strcmp(usb17_check(root,dir,3),"abrir carpeta temporal"));
    assert(!unlink(dir) && !rmdir(root));
    assert(!strcmp(usb17_check(root,dir,4),"stat USB") && errno==ENOENT);
    assert(access(root,F_OK)!=0);
}
