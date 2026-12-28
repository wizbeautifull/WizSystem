#ifndef WIZ_MODULES_H
#define WIZ_MODULES_H
#include <3ds.h>
#include "storage.h"
#define MAX_ITEMS 128
#define VISIBLE_ITEMS 3
typedef struct {
    char name[256];
    u64 size,id;
    u8 media;
    bool folder,ds_card;
} Item;
typedef struct {
    Item items[MAX_ITEMS];
    int count,selected,scroll;
    bool limited;
    char path[WIZ_PATH],status[96];
} List;
enum { FILTER_ALL, FILTER_HOMEBREW, FILTER_DS };
void list_files(List *list,const char *path,int filter);
void list_titles(List *list);
void list_select(List *list,int index);
bool twilight_find(u8 *media);
bool homebrew_launch(const char *path,Result *error);
bool settings_load(void);
bool settings_save(bool light);
bool battery_read(u8 *level,bool *charging);
#endif
