#include "modules.h"
#include <dirent.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static int compare_items(const void *a,const void *b) {
    const Item *x=a,*y=b;
    if(x->folder!=y->folder) return x->folder?-1:1;
    return strcasecmp(x->name,y->name);
}
void list_select(List *l,int i) {
    if(l->count==0){l->selected=l->scroll=0;return;}
    if(i<0)i=0;
    if(i>=l->count)i=l->count-1;
    l->selected=i;
    if(i<l->scroll)l->scroll=i;
    if(i>=l->scroll+VISIBLE_ITEMS)l->scroll=i-VISIBLE_ITEMS+1;
}
void list_files(List *l,const char *path,int filter) {
    char copy[WIZ_PATH]; snprintf(copy,sizeof(copy),"%s",path);
    memset(l,0,sizeof(*l)); snprintf(l->path,sizeof(l->path),"%s",copy);
    DIR *dir=opendir(copy);
    if(!dir){snprintf(l->status,sizeof(l->status),"Cannot read this SD folder");return;}
    struct dirent *entry;
    while((entry=readdir(dir))) {
        if(entry->d_name[0]=='.')continue;
        char full[WIZ_PATH]; struct stat st;
        if(!path_join(full,sizeof(full),copy,entry->d_name)||stat(full,&st))continue;
        bool folder=S_ISDIR(st.st_mode);
        if(!folder && ((filter==FILTER_HOMEBREW && !has_extension(entry->d_name,".3dsx")) ||
                       (filter==FILTER_DS && !has_extension(entry->d_name,".nds"))))continue;
        if(l->count==MAX_ITEMS){l->limited=true;break;}
        Item *it=&l->items[l->count++];
        snprintf(it->name,sizeof(it->name),"%s",entry->d_name);
        it->folder=folder;it->size=folder?0:(u64)st.st_size;
    }
    closedir(dir);
    qsort(l->items,l->count,sizeof(Item),compare_items);
    if(!l->count)snprintf(l->status,sizeof(l->status),"No %s here",filter==FILTER_HOMEBREW?"homebrew files":filter==FILTER_DS?"DS files":"visible files");
}
void list_titles(List *l) {
    memset(l,0,sizeof(*l));
    if(R_FAILED(amInit())){snprintf(l->status,sizeof(l->status),"Title service unavailable");return;}
    bool failed=false, ds_inserted=false;
    for(int m=MEDIATYPE_NAND;m<=MEDIATYPE_GAME_CARD;m++){
        if(m==MEDIATYPE_GAME_CARD){
            bool inserted=false; FS_CardType type;
            if(R_FAILED(FSUSER_CardSlotIsInserted(&inserted))||!inserted)continue;
            if(R_FAILED(FSUSER_GetCardType(&type)))continue;
            if(type==CARD_TWL){ds_inserted=true;continue;}
            if(type!=CARD_CTR)continue;
        }
        u32 count=0,read=0;
        if(R_FAILED(AM_GetTitleCount(m,&count))){failed=true;continue;}
        if(!count)continue;
        if(count>4096){failed=true;continue;}
        u64 *ids=malloc(count*sizeof(*ids));
        if(!ids){failed=true;continue;}
        if(R_FAILED(AM_GetTitleList(&read,m,count,ids))){failed=true;free(ids);continue;}
        if(read>count)read=count;
        for(u32 i=0;i<read;i++){
            u32 category=(u32)(ids[i]>>32);
            if(category!=0x00040000 && category!=0x00048004)continue;
            if(l->count==MAX_ITEMS){l->limited=true;break;}
            Item *it=&l->items[l->count++];
            it->id=ids[i];it->media=(u8)m;
            char product[17]={0};
            if(it->id==0x0004800453524C41ULL)snprintf(it->name,sizeof(it->name),"TWiLight Menu++");
            else if(category==0x00040000 && R_SUCCEEDED(AM_GetTitleProductCode(m,it->id,product)) && product[0]){
                product[16]=0;
                snprintf(it->name,sizeof(it->name),"%s",product);
            }else snprintf(it->name,sizeof(it->name),"%016llX",(unsigned long long)it->id);
        }
        free(ids);
    }
    amExit();
    if(ds_inserted && l->count<MAX_ITEMS){
        u8 media;
        if(twilight_find(&media)){
            Item *it=&l->items[l->count++];
            it->ds_card=true;it->id=0x0004800453524C41ULL;it->media=media;
            snprintf(it->name,sizeof(it->name),"DS cartridge");
        }else snprintf(l->status,sizeof(l->status),"DS card needs TWiLight Menu++");
    }
    qsort(l->items,l->count,sizeof(Item),compare_items);
    if(failed)snprintf(l->status,sizeof(l->status),"Some title sources unavailable");
    else if(!l->count && !l->status[0])snprintf(l->status,sizeof(l->status),"No supported installed titles found");
}
bool twilight_find(u8 *media) {
    if(R_FAILED(amInit()))return false;
    bool found=false;
    for(int m=MEDIATYPE_NAND;m<=MEDIATYPE_SD && !found;m++){
        u64 id=0x0004800453524C41ULL;
        AM_TitleInfo info={0};
        if(R_SUCCEEDED(AM_GetTitleInfo(m,1,&id,&info)) && info.titleID==id){*media=(u8)m;found=true;}
    }
    amExit();return found;
}
/* Luma Rosalina hb:ldr protocol verified against devkitPro/3ds-hbmenu,
   source/loaders/rosalina.c and menu.h. Send one argv entry, then select
   the target; if either IPC fails, stay in WizSystem and report it. */
static Result hb_request(Handle handle,u16 command,const void *data,u32 size,u8 buffer) {
    u32 *cmd=getThreadCommandBuffer();
    cmd[0]=IPC_MakeHeader(command,0,2);
    cmd[1]=IPC_Desc_StaticBuffer(size,buffer);
    cmd[2]=(u32)data;
    Result result=svcSendSyncRequest(handle);
    return R_FAILED(result)?result:(Result)cmd[1];
}
bool homebrew_launch(const char *path,Result *error) {
    *error=-1;
    if(!envIsHomebrew() || strncmp(path,"sdmc:/",6) || !has_extension(path,".3dsx") || strlen(path)>=WIZ_PATH)return false;
    FILE *f=fopen(path,"rb");if(!f)return false;
    char magic[4];bool valid=fread(magic,1,4,f)==4 && memcmp(magic,"3DSX",4)==0;
    fclose(f);if(!valid)return false;
    Handle handle;
    *error=svcConnectToPort(&handle,"hb:ldr");
    if(R_FAILED(*error))return false;
    u32 args[0x400/sizeof(u32)]={1};
    memcpy(&args[1],path,strlen(path)+1);
    *error=hb_request(handle,3,args,sizeof(args),1);
    if(R_SUCCEEDED(*error))*error=hb_request(handle,2,path+5,(u32)strlen(path+5)+1,0);
    svcCloseHandle(handle);
    if(R_FAILED(*error))return false;
    aptSetChainloaderToSelf();
    return true;
}
#define CFG_DIR "sdmc:/3ds/WizSystem"
#define CFG_FILE CFG_DIR "/appearance.cfg"
bool settings_load(void) {
    FILE *f=fopen(CFG_FILE,"rb");
    if(!f)return true;
    int c=fgetc(f);fclose(f);return c!='0';
}
bool settings_save(bool light) {
    mkdir("sdmc:/3ds",0777);mkdir(CFG_DIR,0777);
    FILE *f=fopen(CFG_FILE ".tmp","wb");if(!f)return false;
    bool ok=fputc(light?'1':'0',f)!=EOF;
    if(fclose(f))ok=false;
    if(ok)ok=rename(CFG_FILE ".tmp",CFG_FILE)==0;
    if(!ok)remove(CFG_FILE ".tmp");
    return ok;
}
bool battery_read(u8 *level,bool *charging) {
    if(R_FAILED(ptmuInit()))return false;
    u8 c=0;
    bool ok=R_SUCCEEDED(PTMU_GetBatteryLevel(level)) && R_SUCCEEDED(PTMU_GetBatteryChargeState(&c));
    ptmuExit();*charging=c!=0;return ok;
}
