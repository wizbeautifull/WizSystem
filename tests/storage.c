#include <assert.h>
#include <unistd.h>
#include "../source/storage.h"
int main(void){
    char p[WIZ_PATH];
    assert(path_join(p,sizeof(p),"sdmc:/","3ds"));
    assert(!strcmp(p,"sdmc:/3ds"));
    assert(path_join(p,sizeof(p),"sdmc:/3ds","app"));
    assert(path_parent(p,"sdmc:/3ds"));
    assert(!strcmp(p,"sdmc:/3ds"));
    assert(!path_parent(p,"sdmc:/3ds"));
    assert(path_parent(p,"sdmc:/"));
    assert(!strcmp(p,"sdmc:/"));
    assert(!path_join(p,sizeof(p),"sdmc:/",".."));
    assert(!path_join(p,4,"sdmc:/","abc"));
    assert(has_extension("Test.3DSX",".3dsx"));
    assert(!has_extension("Test.3dsx.bak",".3dsx"));
    assert(in_workspace("sdmc:/WizSystem"));
    assert(in_workspace("sdmc:/wizsystem/Nested"));
    assert(!in_workspace("sdmc:/WizSystemBackup"));
    assert(!in_workspace("sdmc:/"));
    assert(safe_name("my game.nds"));
    assert(!safe_name(".."));
    assert(!safe_name("x/y"));
    assert(!safe_name("x\\y"));
    assert(!safe_name("name."));
    const char *src="build/storage-test-src", *dst="build/storage-test-dst";
    unlink(src);unlink(dst);
    FILE *f=fopen(src,"wb");assert(f);assert(fputs("WizSystem",f)>=0);assert(!fclose(f));
    assert(copy_file_exclusive(src,dst));
    assert(!copy_file_exclusive(src,dst));
    f=fopen(dst,"rb");assert(f);char data[10]={0};
    assert(fread(data,1,9,f)==9);assert(!strcmp(data,"WizSystem"));fclose(f);
    unlink(src);unlink(dst);
    assert(!copy_file_exclusive(src,dst));
    return 0;
}
