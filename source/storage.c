#include "storage.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

/* Never overwrite an existing destination; remove incomplete output on error. */
bool copy_file_exclusive(const char *src,const char *dst) {
    int in=open(src,O_RDONLY);
    if(in<0)return false;
    int out=open(dst,O_WRONLY|O_CREAT|O_EXCL,0666);
    if(out<0){close(in);return false;}
    static char buffer[16384];
    bool ok=true;
    ssize_t n;
    while((n=read(in,buffer,sizeof(buffer)))>0){
        ssize_t offset=0;
        while(offset<n){
            ssize_t written=write(out,buffer+offset,(size_t)(n-offset));
            if(written<=0){ok=false;break;}
            offset+=written;
        }
        if(!ok)break;
    }
    if(n<0)ok=false;
    if(close(out))ok=false;
    close(in);
    if(!ok)unlink(dst);
    return ok;
}
