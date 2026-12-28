#ifndef WIZ_STORAGE_H
#define WIZ_STORAGE_H
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define WIZ_FILES "sdmc:/WizSystem"

#define WIZ_PATH 512
/* FAT paths are case-insensitive; only a complete directory prefix counts. */
static inline bool in_workspace(const char *path) {
    size_t n=sizeof(WIZ_FILES)-1;
    return !strncasecmp(path,WIZ_FILES,n) && (path[n]==0 || path[n]=='/');
}
static inline bool safe_name(const char *name) {
    size_t n=strlen(name);
    if(!n || n>255 || name[0]=='.' || name[n-1]==' ' || name[n-1]=='.')return false;
    for(size_t i=0;i<n;i++)if((unsigned char)name[i]<32 || strchr("/\\:*?\"<>|",name[i]))return false;
    return true;
}
bool copy_file_exclusive(const char *src,const char *dst);
static inline bool path_join(char *out,size_t cap,const char *base,const char *name) {
    if (!name[0] || strchr(name,'/') || !strcmp(name,".") || !strcmp(name,"..")) return false;
    size_t n=strlen(base);
    if(!n) return false;
    int count=snprintf(out,cap,"%s%s%s",base,base[n-1]=='/'?"":"/",name);
    return count>=0 && (size_t)count<cap;
}
static inline bool path_parent(char *path,const char *root) {
    size_t n=strlen(root);
    if(strlen(path)<=n || strncmp(path,root,n)!=0) return false;
    char *slash=strrchr(path,'/');
    if(!slash) return false;
    if((size_t)(slash-path)<n) path[n]=0;
    else *slash=0;
    return true;
}
static inline bool has_extension(const char *name,const char *extension) {
    const char *dot=strrchr(name,'.');
    return dot && !strcasecmp(dot,extension);
}
#endif
