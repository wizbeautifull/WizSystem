#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include "navigation.h"
#include "modules.h"

#define RGB(r,g,b) C2D_Color32(r,g,b,255)
#define RGBA(r,g,b,a) C2D_Color32(r,g,b,a)

static const char *names[] = {"Games", "Homebrew", "Files", "Settings", "System apps", "Widgets"};
static const char *details[] = {
    "Nintendo 3DS / DS / DSi", "Community applications", "SD card storage",
    "Appearance and preferences", "WizSystem applications", "Clock and system info"
};

typedef struct {
    u32 bg, sky, ground, aura, glassTop, glassBottom, tileTop, tileBottom;
    u32 edge, accent, text, muted, iconTop, iconBottom, ink;
} Theme;

static u32 mix(u32 a, u32 b, float t) {
    u32 c=0;
    for (int i=0;i<32;i+=8) {
        float x=(float)((a>>i)&255), y=(float)((b>>i)&255);
        c |= (u32)(x+(y-x)*t+0.5f)<<i;
    }
    return c;
}

static Theme palette(float light) {
    const Theme dark={
        RGB(12,9,24),RGB(43,19,76),RGB(9,12,32),RGB(97,47,173),
        RGB(58,38,96),RGB(26,21,50),RGB(51,37,84),RGB(27,24,52),
        RGB(105,79,156),RGB(205,174,255),RGB(250,246,255),RGB(195,182,224),
        RGB(204,186,255),RGB(102,61,195),RGB(22,16,51)
    };
    const Theme aero={
        RGB(135,191,230),RGB(49,135,205),RGB(98,174,79),RGB(163,221,255),
        RGB(242,255,255),RGB(176,222,235),RGB(223,249,255),RGB(159,211,228),
        RGB(163,222,238),RGB(42,112,178),RGB(13,49,76),RGB(37,76,100),
        RGB(229,253,255),RGB(82,159,208),RGB(23,54,93)
    };
    return (Theme){
        mix(dark.bg,aero.bg,light), mix(dark.sky,aero.sky,light),
        mix(dark.ground,aero.ground,light), mix(dark.aura,aero.aura,light),
        mix(dark.glassTop,aero.glassTop,light), mix(dark.glassBottom,aero.glassBottom,light),
        mix(dark.tileTop,aero.tileTop,light), mix(dark.tileBottom,aero.tileBottom,light),
        mix(dark.edge,aero.edge,light), mix(dark.accent,aero.accent,light),
        mix(dark.text,aero.text,light), mix(dark.muted,aero.muted,light),
        mix(dark.iconTop,aero.iconTop,light), mix(dark.iconBottom,aero.iconBottom,light),
        mix(dark.ink,aero.ink,light)
    };
}

extern const unsigned char aero_wallpaper_t3x[];
extern const unsigned int aero_wallpaper_t3x_size;
extern const unsigned char aero_icons_t3x[];
extern const unsigned int aero_icons_t3x_size;
static C2D_SpriteSheet wallpaper_sheet, icon_sheet;
static int screen_width;
static float wallpaper_light;
static C2D_TextBuf textbuf;
static List listing;
static bool item_open, pending_launch, delete_confirm, saved=true, save_attempted;
static bool battery_ok, charging, storage_ok;
static u8 battery_level;
static u64 sd_free;
static bool stopwatch_running, timer_page, timer_running;
static unsigned timer_minutes=5;
static u64 timer_started, timer_left=5ULL*60*SYSCLOCK_ARM11;
static u64 stopwatch_started, stopwatch_elapsed;
static bool quit_for_launch;
static bool twilight_available, ds_browser;
static u8 twilight_media;

static void text_aligned(float x,float y,float scale,u32 color,const char *value,int align) {
    C2D_Text t;
    C2D_TextParse(&t,textbuf,value);
    C2D_TextOptimize(&t);
    if (align) {
        float width;
        C2D_TextGetDimensions(&t,scale,scale,&width,NULL);
        x -= width*(align==1?0.5f:1.0f);
    }
    C2D_DrawText(&t,C2D_WithColor,x,y,0.8f,scale,scale,color);
}
#define text(x,y,s,c,v) text_aligned(x,y,s,c,v,0)
#define centered(x,y,s,c,v) text_aligned(x,y,s,c,v,1)
#define right(x,y,s,c,v) text_aligned(x,y,s,c,v,2)

static void rect(float x,float y,float w,float h,u32 c) {
    C2D_DrawRectSolid(x,y,0.3f,w,h,c);
}
static void grad(float x,float y,float w,float h,u32 top,u32 bottom) {
    C2D_DrawRectangle(x,y,0.3f,w,h,top,top,bottom,bottom);
}
static void line(float x,float y,float u,float v,float width,u32 color) {
    C2D_DrawLine(x,y,color,u,v,color,width,0.5f);
}

/* Three segments per quarter-circle: no expensive ellipse-mode switches
   in each tile. At these display sizes the corners are only 4–12 pixels. */
static void rounded(float x,float y,float w,float h,float r,u32 top,u32 bottom) {
    if (r>w*0.5f) r=w*0.5f;
    if (r>h*0.5f) r=h*0.5f;
    grad(x+r,y,w-2*r,h,top,bottom);
    u32 a=mix(top,bottom,r/h), b=mix(top,bottom,1-r/h);
    grad(x,y+r,r,h-2*r,a,b);
    grad(x+w-r,y+r,r,h-2*r,a,b);
    const float cosines[]={1,0.8660254f,0.5f,0};
    const float sines[]={0,0.5f,0.8660254f,1};
    for (int corner=0;corner<4;corner++) {
        float sx=(corner&1)?1:-1, sy=(corner&2)?1:-1;
        float cx=x+((corner&1)?w-r:r), cy=y+((corner&2)?h-r:r);
        u32 center=mix(top,bottom,(cy-y)/h);
        for (int i=0;i<3;i++) {
            float px=cx+sx*r*cosines[i], py=cy+sy*r*sines[i];
            float qx=cx+sx*r*cosines[i+1], qy=cy+sy*r*sines[i+1];
            C2D_DrawTriangle(cx,cy,center,px,py,mix(top,bottom,(py-y)/h),
                qx,qy,mix(top,bottom,(qy-y)/h),0.3f);
        }
    }
}
static u32 alpha(u32 color, unsigned opacity) {
    return (color & 0x00ffffff) | ((u32)opacity << 24);
}

/* Sample a displaced horizontal slice of the static backdrop at the
   optical rim. ponytail: no full-screen render-to-texture or dynamic blur. */
static void rim(float x,float y,float w,float yoffset) {
    if (!wallpaper_sheet || wallpaper_light<0.05f || w<1) return;
    C2D_Image bg=C2D_SpriteSheetGetImage(wallpaper_sheet,0);
    const Tex3DS_SubTexture *src=bg.subtex;
    float left=x+(400-screen_width)*0.5f;
    float top=y+yoffset;
    Tex3DS_SubTexture slice={
        (u16)w,2,
        src->left+(src->right-src->left)*left/400,
        src->top+(src->bottom-src->top)*top/240,
        src->left+(src->right-src->left)*(left+w)/400,
        src->top+(src->bottom-src->top)*(top+2)/240
    };
    C2D_Image crop={bg.tex,&slice};
    C2D_ImageTint tint; C2D_AlphaImageTint(&tint,0.42f*wallpaper_light);
    C2D_DrawImageAt(crop,x,y,0.35f,&tint,1,1);
}
static void glass(float x,float y,float w,float h,float radius,Theme t,float selected) {
    u32 border=mix(t.edge,t.accent,selected*0.65f);
    u32 upper=mix(t.tileTop,t.glassTop,selected);
    u32 lower=mix(t.tileBottom,t.glassBottom,selected);
    rounded(x,y+3,w,h,radius,RGBA(0,20,45,24),RGBA(0,15,34,65));
    rounded(x,y,w,h,radius,alpha(border,95),RGBA(255,255,255,80));
    rounded(x+1.5f,y+1.5f,w-3,h-3,radius-1.5f,alpha(upper,228),alpha(lower,205));
    rim(x+radius,y+2,w-2*radius,3);
    rim(x+radius,y+h-4,w-2*radius,-4);
    C2D_DrawRectangle(x+radius,y+2,0.36f,w-2*radius,2,
                      RGBA(255,255,255,160),RGBA(255,255,255,70),
                      RGBA(255,255,255,15),RGBA(255,255,255,8));
}

/* The static wallpaper is re-sampled inside
   the curved glass silhouette, magnifying the scene and bending the rim.
   No framebuffer capture or per-frame texture upload on Old 3DS. */
static void liquid_surface(float x,float y,float w,float h,float radius,Theme t,bool regular) {
    glass(x,y,w,h,radius,t,0.2f);
    if (!wallpaper_sheet || wallpaper_light<0.05f) return;
    C2D_Image bg=C2D_SpriteSheetGetImage(wallpaper_sheet,0);
    const Tex3DS_SubTexture *src=bg.subtex;
    const float r=radius-2, inner=h-4;
    const int step=regular?4:2;
    for (int row=0; row<(int)inner; row+=step) {
        float bh=inner-row<step?inner-row:step;
        float middle=row+bh*0.5f;
        float corner=middle<inner*0.5f?middle:inner-middle;
        /* Match the rounded silhouette with progressively narrower bands. */
        float edge=corner<r?r-corner:0;
        float inset=edge>0?r-sqrtf(r*r-edge*edge):0;
        float dx=x+2+inset, dw=w-4-2*inset;
        float sx=x+w*0.5f+(dx-x-w*0.5f)*0.95f+(400-screen_width)*0.5f;
        float sy=y+h*0.5f+(middle-inner*0.5f)*0.79f;
        float sh=bh*0.79f;
        Tex3DS_SubTexture slice={
            (u16)dw,(u16)bh,
            src->left+(src->right-src->left)*sx/400,
            src->top+(src->bottom-src->top)*(sy-sh*0.5f)/240,
            src->left+(src->right-src->left)*(sx+dw*0.95f)/400,
            src->top+(src->bottom-src->top)*(sy+sh*0.5f)/240
        };
        C2D_Image crop={bg.tex,&slice};
        C2D_ImageTint tint;
        float sheen=(regular?0.57f:0.36f)+0.15f*(1-middle/inner);
        C2D_PlainImageTint(&tint,RGBA(234,255,248,(u8)(255*wallpaper_light)),sheen);
        C2D_DrawImageAt(crop,dx,y+2+row,0.30f,&tint,dw/slice.width,bh/slice.height);
    }
    /* Directional optical edge: stronger white on the lit upper rim. */
    C2D_DrawRectangle(x+15,y+2,0.40f,w-30,2,
        RGBA(255,255,255,225),RGBA(255,255,255,105),
        RGBA(255,255,255,50),RGBA(255,255,255,15));
    C2D_DrawRectangle(x+15,y+h-4,0.40f,w-30,2,
        RGBA(255,255,255,15),RGBA(255,255,255,15),
        RGBA(255,255,255,125),RGBA(255,255,255,105));
}

static void wallpaper(int width,Theme t,float light) {
    screen_width=width; wallpaper_light=light;
    C2D_DrawRectangle(0,0,0,width,240,t.sky,t.aura,t.ground,t.ground);
    C2D_DrawEllipse(-125,-112,0.02f,width+72,278,
        RGBA(204,230,255,18),RGBA(255,255,255,100),RGBA(110,187,234,5),RGBA(146,220,255,25));
    C2D_DrawEllipse(width-180,-95,0.03f,286,225,
        RGBA(180,219,255,75),RGBA(245,255,255,145),RGBA(107,173,213,6),RGBA(163,219,255,20));
    C2D_DrawEllipse(-90,147,0.04f,width+180,225,
        alpha(mix(t.sky,t.ground,0.6f),220),alpha(t.ground,245),alpha(t.ground,245),alpha(t.ground,245));
    C2D_DrawEllipse(-100,183,0.05f,width+80,155,
        alpha(mix(t.ground,t.aura,0.45f),230),alpha(t.ground,220),alpha(t.ground,245),alpha(t.ground,245));
    if (wallpaper_sheet && light>0.01f) {
        C2D_Image bg=C2D_SpriteSheetGetImage(wallpaper_sheet,0);
        C2D_ImageTint tint;
        C2D_AlphaImageTint(&tint,light);
        /* Crop at the sides of the touch display, never stretch the landscape. */
        C2D_DrawImageAt(bg,(width-400)*0.5f,0,0.12f,&tint,1,1);
    }

}

/* The icons are drawn at a canonical 40x40 size; scaling uses the same
   geometry for the touch menu and the large selected-module preview. */
static void icon(int item,float x,float y,float size,Theme t) {
    if (icon_sheet && item>=0 && item<(int)C2D_SpriteSheetCount(icon_sheet)) {
        C2D_Image img=C2D_SpriteSheetGetImage(icon_sheet,item);
        C2D_DrawImageAt(img,x,y,0.56f,NULL,size/img.subtex->width,size/img.subtex->height);
        return;
    }
    const float p=size/40;
    const u32 tops[]={RGB(189,240,255),RGB(188,241,172),RGB(255,239,166),
                      RGB(214,231,247),RGB(221,194,255),RGB(173,242,242)};
    const u32 bases[]={RGB(36,126,207),RGB(44,150,83),RGB(213,140,38),
                       RGB(76,120,164),RGB(127,69,201),RGB(26,146,159)};
    u32 upper=tops[item], lower=bases[item];
    rounded(x,y+3*p,size,size,9*p,RGBA(0,35,65,35),RGBA(0,35,65,100));
    rounded(x,y,size,size,9*p,RGB(246,255,255),mix(lower,t.ink,0.4f));
    rounded(x+p,y+p,size-2*p,size-2*p,8*p,upper,lower);
    rounded(x+3*p,y+3*p,size-6*p,15*p,5*p,RGBA(255,255,255,155),RGBA(255,255,255,8));
    const u32 c=mix(lower,t.ink,0.72f), hi=RGB(250,252,255);
    #define R(a,b,w,h,col) rect(x+(a)*p,y+(b)*p,(w)*p,(h)*p,col)
    #define L(a,b,u,v,w,col) line(x+(a)*p,y+(b)*p,x+(u)*p,y+(v)*p,(w)*p,col)
    switch (item) {
        case GAMES:
            rounded(x+5*p,y+13*p,30*p,19*p,6*p,c,c);
            R(10,18,3,9,hi); R(7,21,9,3,hi);
            R(26,17,3,3,hi); R(30,21,3,3,hi); R(26,25,3,3,hi); R(22,21,3,3,hi);
            break;
        case HOMEBREW:
            rounded(x+7*p,y+10*p,26*p,22*p,4*p,c,c);
            L(12,16,17,21,2.4f,hi); L(17,21,12,26,2.4f,hi); L(21,26,28,26,2,hi);
            break;
        case FILES:
            rounded(x+7*p,y+12*p,26*p,20*p,3*p,c,c);
            rounded(x+7*p,y+9*p,13*p,6*p,2*p,c,c);
            rounded(x+9*p,y+17*p,23*p,13*p,2*p,hi,mix(hi,t.iconTop,0.5f));
            break;
        case SETTINGS:
            for (int k=0;k<4;k++) {
                const float vx[]={1,0,0.7071f,0.7071f},vy[]={0,1,0.7071f,-0.7071f};
                L(20-12*vx[k],20-12*vy[k],20+12*vx[k],20+12*vy[k],4.5f,c);
            }
            rounded(x+10*p,y+10*p,20*p,20*p,6*p,c,c);
            rounded(x+16*p,y+16*p,8*p,8*p,3*p,hi,hi);
            break;
        case APPS:
            for (int i=0;i<4;i++)
                rounded(x+(8+(i%2)*13)*p,y+(8+(i/2)*13)*p,11*p,11*p,3*p,c,c);
            break;
        case WIDGETS:
            rounded(x+7*p,y+7*p,26*p,26*p,10*p,c,c);
            rounded(x+10*p,y+10*p,20*p,20*p,8*p,hi,hi);
            L(20,20,20,13,2.2f,c); L(20,20,26,23,2.2f,c);
            break;
    }
    #undef L
    #undef R
}

static void clock_text(char *out,size_t size) {
    time_t now=time(NULL);
    struct tm *local=localtime(&now);
    if (!local || !strftime(out,size,"%H:%M",local)) snprintf(out,size,"--:--");
}
static void sky_text(float x,float y,float scale,const char *label,int align) {
    text_aligned(x,y+1,scale,RGBA(10,48,80,240),label,align);
    text_aligned(x,y,scale,RGB(255,255,255),label,align);
}
static bool is_list(int page) { return page==FILES || page==HOMEBREW || page==GAMES; }
static void clipped(char *out,size_t cap,const char *in,size_t max) {
    size_t n=strlen(in);
    if(n<=max){snprintf(out,cap,"%s",in);return;}
    if(max<4 || max+1>cap){if(cap)out[0]=0;return;}
    n=max-3;
    while(n && (((unsigned char)in[n]&0xc0)==0x80))n--;
    memcpy(out,in,n);memcpy(out+n,"...",4);
}
static bool title_list(int page){return page==GAMES && !ds_browser;}
static int filter_for(int page){return page==HOMEBREW?FILTER_HOMEBREW:page==GAMES?FILTER_DS:FILTER_ALL;}
static const char *root_for(int page) { return page==HOMEBREW?"sdmc:/3ds":"sdmc:/"; }
static void refresh_device(void) {
    battery_ok=battery_read(&battery_level,&charging);
    FS_ArchiveResource resource;
    storage_ok=R_SUCCEEDED(FSUSER_GetSdmcArchiveResource(&resource));
    if(storage_ok)sd_free=(u64)resource.clusterSize*resource.freeClusters;
}
static void refresh_list(int page) {
    item_open=pending_launch=delete_confirm=false;
    if(title_list(page))list_titles(&listing);
    else list_files(&listing,listing.path,filter_for(page));
}
static void open_page(Navigation *nav,int item) {
    nav_open(nav,item);
    item_open=pending_launch=delete_confirm=false;
    if(item==GAMES){ds_browser=false;list_titles(&listing);}
    if(item==FILES || item==HOMEBREW)list_files(&listing,root_for(item),filter_for(item));
    if(item==WIDGETS)refresh_device();
}
static void back_page(Navigation *nav) {
    if(delete_confirm){delete_confirm=false;return;}
    if(item_open || pending_launch){item_open=pending_launch=delete_confirm=false;return;}
    if((nav->page==FILES || nav->page==HOMEBREW || (nav->page==GAMES && ds_browser)) && path_parent(listing.path,root_for(nav->page))){
        refresh_list(nav->page);return;
    }
    if(nav->page==GAMES && ds_browser){ds_browser=false;list_titles(&listing);return;}
    nav_back(nav);
}
static void select_item(int page) {
    if(listing.count==0)return;
    Item *it=&listing.items[listing.selected];
    if(title_list(page)){pending_launch=true;return;}
    if(it->folder){
        char next[WIZ_PATH];
        if(path_join(next,sizeof(next),listing.path,it->name))list_files(&listing,next,filter_for(page));
        else snprintf(listing.status,sizeof(listing.status),"Folder path is too long");
    }else {
        item_open=true;listing.status[0]=0;
        twilight_available=(page==FILES || (page==GAMES && ds_browser)) && has_extension(it->name,".nds") && twilight_find(&twilight_media);
    }
}
static void launch_selected(int page) {
    if(pending_launch && page==GAMES && listing.count){
        Item *it=&listing.items[listing.selected];
        aptSetChainloader(it->id,it->media);
        quit_for_launch=true;
    }else if(item_open && page==HOMEBREW){
        char path[WIZ_PATH];Result error=-1;
        if(path_join(path,sizeof(path),listing.path,listing.items[listing.selected].name)
            && homebrew_launch(path,&error))quit_for_launch=true;
        else snprintf(listing.status,sizeof(listing.status),"Cannot launch: %08lX",(unsigned long)(u32)error);
    }else if(item_open && (page==FILES || (page==GAMES && ds_browser)) && twilight_available){
        aptSetChainloader(0x0004800453524C41ULL,twilight_media);
        quit_for_launch=true;
    }
}
static void file_status(const char *message) {
    snprintf(listing.status,sizeof(listing.status),"%s",message);
}
static bool ensure_workspace(void) {
    struct stat st;
    if(mkdir(WIZ_FILES,0777)==0)return true;
    return stat(WIZ_FILES,&st)==0 && S_ISDIR(st.st_mode);
}
static bool enter_name(char *name,const char *hint,const char *initial) {
    SwkbdState keyboard;
    swkbdInit(&keyboard,SWKBD_TYPE_NORMAL,2,80);
    swkbdSetHintText(&keyboard,hint);
    swkbdSetValidation(&keyboard,SWKBD_NOTEMPTY_NOTBLANK,0,0);
    if(initial)swkbdSetInitialText(&keyboard,initial);
    return swkbdInputText(&keyboard,name,256)==SWKBD_BUTTON_CONFIRM;
}
/* Only write inside a dedicated SD workspace, not Nintendo 3DS or boot files. */
static void file_action(u32 key) {
    if(delete_confirm){
        if(key!=KEY_Y)return;
        char path[WIZ_PATH];
        delete_confirm=false;
        if(in_workspace(listing.path) && item_open && listing.count &&
           path_join(path,sizeof(path),listing.path,listing.items[listing.selected].name) &&
           unlink(path)==0){
            refresh_list(FILES);file_status("File deleted");
        }else file_status("Delete failed");
        return;
    }
    if(!item_open){
        if(key==KEY_SELECT){
            if(ensure_workspace())list_files(&listing,WIZ_FILES,false);
            else file_status("Cannot open workspace");
        }else if(key==KEY_Y && in_workspace(listing.path)){
            char name[256],path[WIZ_PATH];
            if(!enter_name(name,"New folder",NULL))return;
            if(!safe_name(name)||!path_join(path,sizeof(path),listing.path,name)){
                file_status("Invalid folder name");return;
            }
            if(mkdir(path,0777)==0){refresh_list(FILES);file_status("Folder created");}
            else file_status("Cannot create folder");
        }
        return;
    }
    if(!listing.count)return;
    Item *it=&listing.items[listing.selected];
    char path[WIZ_PATH],dest[WIZ_PATH],name[256];
    if(!path_join(path,sizeof(path),listing.path,it->name))return;
    if(key==KEY_X){
        if(!safe_name(it->name)||!ensure_workspace()||
           !path_join(dest,sizeof(dest),WIZ_FILES,it->name)){file_status("Cannot copy to workspace");return;}
        if(copy_file_exclusive(path,dest))file_status("Copied to SD:/WizSystem");
        else file_status("Copy failed or name exists");
    }else if(key==KEY_L && in_workspace(listing.path)){
        if(!enter_name(name,"Rename file",it->name))return;
        if(!safe_name(name)||!path_join(dest,sizeof(dest),listing.path,name)){
            file_status("Invalid file name");return;
        }
        if(!strcmp(path,dest))return;
        struct stat st;
        if(stat(dest,&st)==0 || errno!=ENOENT){file_status("Name already exists or unavailable");return;}
        if(rename(path,dest)==0){refresh_list(FILES);file_status("File renamed");}
        else file_status("Rename failed");
    }else if(key==KEY_R && in_workspace(listing.path))delete_confirm=true;
    else if(key==KEY_Y)launch_selected(FILES);
}
static void action_button(Theme t,int x,int y,int w,const char *label,bool enabled) {
    rounded(x,y,w,42,9,alpha(t.accent,enabled?105:25),alpha(t.tileBottom,enabled?95:30));
    centered(x+w/2,y+12,0.44f,enabled?t.text:t.muted,label);
}
static void elapsed_text(char *out,size_t cap) {
    u64 ticks=stopwatch_elapsed;
    if(stopwatch_running)ticks+=svcGetSystemTick()-stopwatch_started;
    u64 sec=ticks/SYSCLOCK_ARM11;
    snprintf(out,cap,"%02llu:%02llu.%01llu",(unsigned long long)(sec/60),
        (unsigned long long)(sec%60),(unsigned long long)((ticks%SYSCLOCK_ARM11)*10/SYSCLOCK_ARM11));
}
static void toggle_stopwatch(void) {
    if(stopwatch_running)stopwatch_elapsed+=svcGetSystemTick()-stopwatch_started;
    else stopwatch_started=svcGetSystemTick();
    stopwatch_running=!stopwatch_running;
}
static u64 timer_remaining(void){
    if(!timer_running)return timer_left;
    u64 elapsed=svcGetSystemTick()-timer_started;
    return elapsed>=timer_left?0:timer_left-elapsed;
}
static void timer_reset(void){
    timer_running=false;timer_left=(u64)timer_minutes*60*SYSCLOCK_ARM11;
}
static void timer_toggle(void){
    if(timer_running){timer_left=timer_remaining();timer_running=false;}
    else{
        if(!timer_left)timer_reset();
        timer_started=svcGetSystemTick();timer_running=true;
    }
}
static void timer_adjust(int delta){
    if(timer_running)return;
    int next=(int)timer_minutes+delta;
    if(next>=1 && next<=60){timer_minutes=next;timer_reset();}
}
static void draw_list(Theme t,int page) {
    char title[80],linebuf[96];
    if(title_list(page))snprintf(title,sizeof(title),"Installed 3DS / DSi titles");
    else clipped(title,sizeof(title),listing.path,25);
    text(24,49,0.48f,t.text,title);
    if(pending_launch && listing.count){
        Item *it=&listing.items[listing.selected];
        clipped(title,sizeof(title),it->name,32);
        text(24,75,0.58f,t.text,title);
        text(24,103,0.46f,t.muted,it->ds_card?"Open TWiLight for the DS card?":"Launch using the system loader?");
        text(24,126,0.44f,t.muted,"This leaves WizSystem.");
        rounded(24,146,128,45,10,alpha(t.accent,105),alpha(t.tileBottom,95));
        rounded(168,146,128,45,10,alpha(t.accent,75),alpha(t.tileBottom,75));
        centered(88,158,0.48f,t.text,"Y Launch"); centered(232,158,0.48f,t.text,"B Cancel");
        return;
    }
    if(delete_confirm && listing.count){
        clipped(title,sizeof(title),listing.items[listing.selected].name,32);
        text(24,78,0.55f,t.text,title);
        text(24,107,0.49f,t.text,"Delete this file permanently?");
        action_button(t,24,145,128,"Y Delete",true);
        action_button(t,168,145,128,"B Cancel",true);
        return;
    }
    if(item_open && listing.count){
        Item *it=&listing.items[listing.selected];
        clipped(title,sizeof(title),it->name,32);
        text(24,75,0.55f,t.text,title);
        snprintf(linebuf,sizeof(linebuf),"%llu bytes",(unsigned long long)it->size);
        text(24,104,0.48f,t.muted,linebuf);
        if(page==HOMEBREW){
            if(listing.status[0]){clipped(linebuf,sizeof(linebuf),listing.status,38);text(24,127,0.43f,t.muted,linebuf);}
            rounded(24,146,128,45,10,alpha(t.accent,105),alpha(t.tileBottom,95));
            rounded(168,146,128,45,10,alpha(t.accent,75),alpha(t.tileBottom,75));
            centered(88,158,0.46f,t.text,"Y Launch"); centered(232,158,0.46f,t.text,"B Back");
        }else if(page==GAMES){
            text(24,125,0.44f,t.muted,twilight_available?"Choose this file in TWiLight.":"TWiLight Menu++ not found");
            action_button(t,24,146,128,"Y Open menu",twilight_available);
            action_button(t,168,146,128,"B Back",true);
        }else{
            bool editable=in_workspace(listing.path);
            if(listing.status[0]){
                clipped(linebuf,sizeof(linebuf),listing.status,38);
                text(24,124,0.43f,t.text,linebuf);
            }else if(twilight_available)text(24,124,0.43f,t.text,"Y Open TWiLight Menu++");
            else if(has_extension(it->name,".nds"))text(24,124,0.43f,t.muted,"TWiLight Menu++ not found");
            else text(24,124,0.43f,t.muted,editable?"Workspace file":"Copy to workspace to edit");
            action_button(t,24,146,86,"X Copy",true);
            action_button(t,117,146,86,"L Rename",editable);
            action_button(t,210,146,86,"R Delete",editable);
        }
        return;
    }
    for(int row=0;row<VISIBLE_ITEMS;row++){
        int i=listing.scroll+row;if(i>=listing.count)break;
        Item *it=&listing.items[i];
        float y=70+row*42;
        if(i==listing.selected)
            rounded(20,y,280,39,9,alpha(t.accent,105),alpha(t.tileBottom,125));
        clipped(title,sizeof(title),it->name,33);
        text(28,y+4,0.51f,t.text,title);
        if(title_list(page)){
            const char *kind=it->ds_card?"Via TWiLight":(u32)(it->id>>32)==0x00048004?"DSiWare":it->media==MEDIATYPE_GAME_CARD?"3DS cartridge":"3DS title";
            snprintf(linebuf,sizeof(linebuf),"%s  |  %016llX",kind,(unsigned long long)it->id);
        }else if(it->folder) snprintf(linebuf,sizeof(linebuf),"Folder");
        else snprintf(linebuf,sizeof(linebuf),"%llu KB",(unsigned long long)(it->size/1024));
        text(28,y+22,0.39f,t.muted,linebuf);
    }
    if(!listing.count){clipped(linebuf,sizeof(linebuf),listing.status,40);text(24,90,0.48f,t.text,linebuf);}
    else {
        snprintf(linebuf,sizeof(linebuf),"%d/%d%s%s",listing.selected+1,listing.count,listing.limited?"+":"",listing.status[0]?"  (partial)":"");
        right(296,49,0.40f,t.muted,linebuf);
        if((page==FILES || title_list(page)) && listing.status[0]){
            clipped(linebuf,sizeof(linebuf),listing.status,40);
            text(24,197,0.37f,t.text,linebuf);
        }
    }
}
static void top_screen(Theme t,Navigation n,float light) {
    wallpaper(400,t,light);
    sky_text(18,12,0.48f,"WizSystem",0);
    char clock[16],date[32]; clock_text(clock,sizeof(clock));
    time_t now=time(NULL); struct tm *local=localtime(&now);
    if(!local || !strftime(date,sizeof(date),"%A, %d %b",local)) date[0]=0;
    sky_text(16,30,1.56f,clock,0);
    sky_text(18,76,0.48f,date,0);
    icon(n.focus,268,22,108,t);
    liquid_surface(14,174,372,53,15,t,false);
    text(28,179,0.76f,t.text,names[n.focus]);
    text(28,202,0.46f,t.muted,details[n.focus]);
    right(372,190,0.48f,t.text,n.page==HOME?"A Open":"B Back");
}
static void lower_screen(Theme t,Navigation n,const float *focus,float light) {
    wallpaper(320,t,light);
    sky_text(16,10,0.55f,n.page==HOME?"Home":names[n.page],0);
    sky_text(304,13,0.43f,n.light?"Aero Glass":"Aero Night",2);
    if (n.page==HOME) {
        liquid_surface(8,44,304,168,16,t,true);
        for (int i=0;i<PAGE_COUNT;i++) {
            float x=12+(i%3)*100,y=47+(i/3)*82;
            if (focus[i]>0.05f) {
                rounded(x+2,y,92,75,12,alpha(t.accent,(u8)(155*focus[i])),alpha(t.accent,(u8)(155*focus[i])));
                rounded(x+3,y+1,90,73,11,RGBA(255,255,255,(u8)(105*focus[i])),
                    alpha(t.tileBottom,(u8)(78*focus[i])));
            }
            float size=58+4*focus[i];
            icon(i,x+(96-size)/2,y-2-2*focus[i],size,t);
            centered(x+48,y+53,0.46f,t.text,names[i]);
            if (focus[i]>0.05f)
                rounded(x+48-10*focus[i],y+70,20*focus[i],2,0.8f,t.accent,t.accent);
        }
        sky_text(160,218,0.43f,"D-pad or touch   A Open",1);
    } else {
        liquid_surface(12,44,296,168,16,t,true);
        if(is_list(n.page)) {
            draw_list(t,n.page);
        } else if(n.page==SETTINGS) {
            text(26,55,0.62f,t.text,"Appearance");
            rounded(24,83,272,54,10,alpha(t.accent,105),alpha(t.tileBottom,105));
            text(36,89,0.60f,t.text,n.light?"Aero Glass":"Aero Night");
            text(36,114,0.46f,t.muted,"A or tap to switch theme");
            text(26,155,0.46f,t.muted,!save_attempted?"Theme saves when changed":saved?"Saved on SD card":"Could not save setting");
        } else if(n.page==WIDGETS) {
            char clock[16],info[80]; clock_text(clock,sizeof(clock));
            text(26,55,0.60f,t.text,"Local time");
            text(26,77,1.15f,t.text,clock);
            if(battery_ok)snprintf(info,sizeof(info),"Battery %u/5%s",battery_level,charging?"  Charging":"");
            else snprintf(info,sizeof(info),"Battery status unavailable");
            text(26,126,0.48f,t.text,info);
            if(storage_ok)snprintf(info,sizeof(info),"Free SD space: %llu MB",(unsigned long long)(sd_free/1048576));
            else snprintf(info,sizeof(info),"SD space unavailable");
            text(26,153,0.48f,t.text,info);
            text(26,181,0.43f,t.muted,"X Refresh");
        } else if(n.page==APPS) {
            char elapsed[32];
            if(timer_page){
                u64 remaining=timer_remaining();
                u64 seconds=(remaining+SYSCLOCK_ARM11-1)/SYSCLOCK_ARM11;
                snprintf(elapsed,sizeof(elapsed),"%02llu:%02llu",(unsigned long long)(seconds/60),(unsigned long long)(seconds%60));
                text(26,55,0.61f,t.text,"Timer");
                text(26,85,1.30f,t.text,elapsed);
                right(294,100,0.43f,t.muted,remaining?"Left / right: minutes":"Time's up");
                action_button(t,24,139,128,timer_running?"A Pause":"A Start",true);
            }else{
                elapsed_text(elapsed,sizeof(elapsed));
                text(26,55,0.61f,t.text,"Stopwatch");
                text(26,85,1.30f,t.text,elapsed);
                action_button(t,24,139,128,stopwatch_running?"A Pause":"A Start",true);
            }
            action_button(t,168,139,128,"X Reset",true);
        }
        const char *footer=is_list(n.page)&&!item_open&&!pending_launch?"A Open   X Refresh   B Back":"B Back";
        if(n.page==APPS)footer=timer_page?"SELECT Stopwatch   B Back":"SELECT Timer   B Back";
        if(n.page==GAMES && !item_open && !pending_launch)footer=ds_browser?"SELECT Installed   X Refresh   B Back":"SELECT DS files   X Refresh   B Back";
        if(n.page==FILES && !item_open)footer=in_workspace(listing.path)?"Y New folder   X Refresh   B Back":"SELECT Workspace   B Back";
        sky_text(160,218,0.43f,footer,1);
    }
}
int main(void) {
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) { gfxExit(); return 1; }
    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) { C3D_Fini(); gfxExit(); return 1; }
    C2D_Prepare();
    wallpaper_sheet=C2D_SpriteSheetLoadFromMem(aero_wallpaper_t3x,aero_wallpaper_t3x_size);
    icon_sheet=C2D_SpriteSheetLoadFromMem(aero_icons_t3x,aero_icons_t3x_size);
    C3D_RenderTarget *top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    C3D_RenderTarget *bottom=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    textbuf=C2D_TextBufNew(2048);
    Navigation nav={GAMES,HOME,settings_load()};
    float focus[PAGE_COUNT]={1},light=nav.light?1:0;
    if (top && bottom && textbuf) while (aptMainLoop()) {
        hidScanInput();
        u32 keys=hidKeysDown();
        if (keys & KEY_START) break;
        if (keys & KEY_B) back_page(&nav);
        if (nav.page==HOME) {
            if (keys & KEY_LEFT) nav_move(&nav,-1,0);
            if (keys & KEY_RIGHT) nav_move(&nav,1,0);
            if (keys & KEY_UP) nav_move(&nav,0,-1);
            if (keys & KEY_DOWN) nav_move(&nav,0,1);
            if (keys & KEY_A) open_page(&nav,nav.focus);
        } else if(is_list(nav.page)){
            if(!item_open && !pending_launch){
                if(keys & KEY_UP) list_select(&listing,listing.selected-1);
                if(keys & KEY_DOWN) list_select(&listing,listing.selected+1);
                if(keys & KEY_L) list_select(&listing,listing.selected-VISIBLE_ITEMS);
                if(keys & KEY_R) list_select(&listing,listing.selected+VISIBLE_ITEMS);
                if(keys & KEY_X) refresh_list(nav.page);
                if(keys & KEY_A) select_item(nav.page);
            }
            if(nav.page==FILES){
                if(keys & KEY_Y)file_action(KEY_Y);
                else if(keys & KEY_SELECT)file_action(KEY_SELECT);
                else if(item_open && (keys & KEY_X))file_action(KEY_X);
                else if(item_open && (keys & KEY_L))file_action(KEY_L);
                else if(item_open && (keys & KEY_R))file_action(KEY_R);
            }else if(nav.page==GAMES && !item_open && !pending_launch && (keys & KEY_SELECT)){
                ds_browser=!ds_browser;
                if(ds_browser)list_files(&listing,"sdmc:/",FILTER_DS);
                else list_titles(&listing);
            }else if(keys & KEY_Y) launch_selected(nav.page);
        } else if(nav.page==SETTINGS && (keys & KEY_A)){
            nav.light=!nav.light;saved=settings_save(nav.light);save_attempted=true;
        } else if(nav.page==APPS){
            if(keys & KEY_SELECT)timer_page=!timer_page;
            if(timer_page){
                if(keys & KEY_LEFT)timer_adjust(-1);
                if(keys & KEY_RIGHT)timer_adjust(1);
                if(keys & KEY_A)timer_toggle();
                if(keys & KEY_X)timer_reset();
            }else{
                if(keys & KEY_A)toggle_stopwatch();
                if(keys & KEY_X){stopwatch_elapsed=0;stopwatch_started=svcGetSystemTick();}
            }
        } else if(nav.page==WIDGETS && (keys & KEY_X))refresh_device();
        if (keys & KEY_TOUCH) {
            touchPosition touch; hidTouchRead(&touch);
            if(nav.page==HOME){
                Navigation dest=nav;
                if(nav_touch(&dest,touch.px,touch.py))open_page(&nav,dest.focus);
            } else if(nav.page==SETTINGS && touch.px>=24 && touch.px<296 && touch.py>=83 && touch.py<137){
                nav.light=!nav.light;saved=settings_save(nav.light);save_attempted=true;
            } else if(nav.page==FILES && item_open){
                if(delete_confirm && touch.py>=145 && touch.py<187){
                    if(touch.px>=24 && touch.px<152)file_action(KEY_Y);
                    else if(touch.px>=168 && touch.px<296)delete_confirm=false;
                }else if(!delete_confirm && touch.py>=146 && touch.py<188){
                    if(touch.px>=24 && touch.px<110)file_action(KEY_X);
                    else if(touch.px>=117 && touch.px<203)file_action(KEY_L);
                    else if(touch.px>=210 && touch.px<296)file_action(KEY_R);
                }else if(!delete_confirm && twilight_available && touch.py>=118 && touch.py<145)
                    file_action(KEY_Y);
            } else if(nav.page==GAMES && !item_open && !pending_launch && touch.py>=213 && touch.px<140){
                ds_browser=!ds_browser;
                if(ds_browser)list_files(&listing,"sdmc:/",FILTER_DS);
                else list_titles(&listing);
            } else if(nav.page==FILES && !item_open && touch.py>=213 && touch.px<140){
                file_action(in_workspace(listing.path)?KEY_Y:KEY_SELECT);
            } else if(is_list(nav.page) && (pending_launch||item_open) && touch.py>=146 && touch.py<191){
                if(touch.px>=24 && touch.px<152)launch_selected(nav.page);
                else if(touch.px>=168 && touch.px<296)back_page(&nav);
            } else if(is_list(nav.page) && !item_open && !pending_launch && touch.px>=20 && touch.px<300 && touch.py>=70 && touch.py<196){
                int row=(touch.py-70)/42, i=listing.scroll+row;
                if(i<listing.count){list_select(&listing,i);select_item(nav.page);}
            } else if(nav.page==APPS && touch.py>=213 && touch.px<150){
                timer_page=!timer_page;
            } else if(nav.page==APPS && touch.py>=139 && touch.py<181){
                if(touch.px>=24 && touch.px<152){
                    if(timer_page)timer_toggle();else toggle_stopwatch();
                }else if(touch.px>=168 && touch.px<296){
                    if(timer_page)timer_reset();
                    else{stopwatch_elapsed=0;stopwatch_started=svcGetSystemTick();}
                }
            }
        }
        if(timer_running && timer_remaining()==0){timer_running=false;timer_left=0;}
        if(quit_for_launch)break;
        /* ponytail: short frame-based easing; use elapsed time if hardware
           profiling shows inconsistent frame pacing. */
        for (int i=0;i<PAGE_COUNT;i++) focus[i]+=((i==nav.focus?1.0f:0.0f)-focus[i])*0.23f;
        light+=((nav.light?1.0f:0.0f)-light)*0.18f;
        Theme t=palette(light);
        C2D_TextBufClear(textbuf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top,t.bg); C2D_SceneBegin(top); top_screen(t,nav,light);
        C2D_TargetClear(bottom,t.bg); C2D_SceneBegin(bottom); lower_screen(t,nav,focus,light);
        C3D_FrameEnd(0);
    }
    if (textbuf) C2D_TextBufDelete(textbuf);
    if (icon_sheet) C2D_SpriteSheetFree(icon_sheet);
    if (wallpaper_sheet) C2D_SpriteSheetFree(wallpaper_sheet);
    C2D_Fini(); C3D_Fini(); gfxExit();
    return 0;
}
