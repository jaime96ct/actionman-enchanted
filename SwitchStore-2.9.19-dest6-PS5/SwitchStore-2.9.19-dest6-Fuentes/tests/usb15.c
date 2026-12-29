#include <assert.h>
#include <stdlib.h>
#include <string.h>
static long long now_ms(void){return 123;}
#include "../native/service/usb15.h"
int main(void){
    char root[]="/tmp/usb16-XXXXXX",dir[256],file[512];
    assert(mkdtemp(root));
    snprintf(dir,sizeof dir,"%s/ActionMan-temp",root);
    assert(!usb16_check(root,dir,1));
    assert(!usb16_check(root,dir,2));
    snprintf(file,sizeof file,"%s/check16-3-123.tmp",dir);
    int fd=open(file,O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(fd>=0 && close(fd)==0);
    assert(!strcmp(usb16_check(root,dir,3),"crear prueba") && errno==EEXIST);
    assert(!unlink(file) && !rmdir(dir));
    assert(!symlink(root,dir));
    assert(!strcmp(usb16_check(root,dir,3),"tipo temporal"));
    assert(!unlink(dir) && !rmdir(root));
    assert(!strcmp(usb16_check(root,dir,4),"stat USB") && errno==ENOENT);
    assert(access(root,F_OK)!=0);
}
