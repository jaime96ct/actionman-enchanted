#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static long long now_ms(void){return 123;}
#include "../native/service/usb15.h"
int main(void){
    char root[]="/dev/shm/usb15-XXXXXX",dir[256];
    assert(mkdtemp(root));
    snprintf(dir,sizeof dir,"%s/ActionMan-temp",root);
    assert(!usb15_ready("/dev/shm",root,dir,1));
    assert(access(dir,F_OK)!=0);
    assert(usb15_ready("/tmp",root,dir,1));
    assert(usb15_ready("/tmp",root,dir,2));
    assert(!rmdir(dir));
    assert(!symlink(root,dir));
    assert(!usb15_ready("/tmp",root,dir,3));
    assert(!unlink(dir) && !rmdir(root));
    assert(!usb15_ready("/tmp",root,dir,4));
    assert(access(root,F_OK)!=0);
}
