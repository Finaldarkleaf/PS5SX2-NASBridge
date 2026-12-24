// SPDX-License-Identifier: GPL-3.0-or-later
// Offline replacement with a retained original directory.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#ifndef DATA
extern int sceKernelSendNotificationRequest(int,void*,size_t,int);
static void notify_user(const char *message) {
    struct { unsigned char header[45]; char text[3075]; } request={0};
    snprintf(request.text,sizeof request.text,"%s",message);
    (void)sceKernelSendNotificationRequest(0,&request,sizeof request,0);
}
#define DATA "/data"
#else
#define notify_user(msg) ((void)0)
#endif
#define ROOT DATA "/homebrew"
#define APP ROOT "/PPSA99203"
#define STAGE ROOT "/.nb-101-stage"
#ifndef RESTORE
struct Asset { const char *path; const unsigned char *start, *end; };
#include "manifest.h"
#endif
static int absent(const char *name) {
    struct stat s;
    return lstat(name,&s)<0 && errno==ENOENT;
}
#ifndef RESTORE
static int place(const struct Asset *asset) {
    FILE *f=fopen(asset->path,"wb");
    if(!f) return -1;
    size_t len=(uintptr_t)asset->end-(uintptr_t)asset->start;
    size_t done=fwrite(asset->start,1,len,f);
    if(fclose(f) || !len || done!=len) return -1;
    f=fopen(asset->path,"rb");
    if(!f) return -1;
    unsigned char buf[8192];
    size_t pos=0;
    while(pos<len) {
        size_t n=len-pos;
        if(n>sizeof buf) n=sizeof buf;
        if(fread(buf,1,n,f)!=n || memcmp(buf,asset->start+pos,n)) break;
        pos+=n;
    }
    int ok=pos==len && fgetc(f)==EOF && !ferror(f);
    fclose(f);
    if(!ok) return -1;
    return chmod(asset->path, (strstr(asset->path,"/eboot.bin") || strstr(asset->path,"/libc.prx")) ? 0755 : 0644);
}
#endif
#define BASE DATA "/PCSX2/NASBridge"
#define BACK BASE "/backup"
#define HOLD BASE "/.swap"
static int isdir(const char *path) {
    struct stat st;
    return !lstat(path,&st) && S_ISDIR(st.st_mode);
}
static int regular(const char *path) {
    struct stat st;
    return !lstat(path,&st) && S_ISREG(st.st_mode) && st.st_size>0;
}
#define VALID(dir) (isdir(dir) && regular(dir "/eboot.bin") && isdir(dir "/sce_sys") && regular(dir "/sce_sys/param.json"))
#define LOG BASE "/logs/install.txt"
static int result(int code,const char *msg) {
#ifdef RESTORE
    const char *op="restore";
#else
    const char *op="install";
#endif
    char line[320];
    int n=snprintf(line,sizeof line,"NASBridge 1.0.4 %s [%d] %s\n",op,code,msg);
    fputs(line,stdout);
    notify_user(line);
    if(!isdir(DATA "/PCSX2")||!isdir(BASE)||!isdir(BASE "/logs"))return code;
    int fd=open(LOG,O_WRONLY|O_APPEND|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600);
    if(fd>=0){
        struct stat st;
        if(n>0 && (size_t)n<sizeof line && !fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_nlink==1)
            (void)write(fd,line,(size_t)n);
        close(fd);
    }
    return code;
}
#ifndef RESTORE
#define EMUDATA DATA "/PCSX2"
// Parent directories precede children. Never follow symlinks or change file modes.
static int prepare_data(void) {
    static const char *const dirs[] = {
        EMUDATA, BASE, BASE "/logs", EMUDATA "/bios", EMUDATA "/cheats", EMUDATA "/flags",
        EMUDATA "/games", EMUDATA "/patches", EMUDATA "/settings",
        EMUDATA "/memcards", EMUDATA "/savestates", EMUDATA "/covers",
        EMUDATA "/logs", EMUDATA "/textures", EMUDATA "/overlays",
        EMUDATA "/resources", EMUDATA "/resources/shaders",
        EMUDATA "/resources/shaders/common", EMUDATA "/resources/shaders/vulkan"
    };
    for(size_t i=0;i<sizeof dirs/sizeof dirs[0];++i) {
        const char *path=dirs[i];
        if(!isdir(path) && (!absent(path) || mkdir(path,0755) || !isdir(path))) {
            char msg[192];
            snprintf(msg,sizeof msg,"Cannot prepare directory %s. App unchanged",path);
            return result(9,msg);
        }
    }
    // The installed app can run under a different uid than the installer.
    // Only the prepared paths, never recurse into backups or user data.
    for(size_t i=0;i<sizeof dirs/sizeof dirs[0];++i) {
        int fd=open(dirs[i],O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
        struct stat st;
        int ok=fd>=0 && !fstat(fd,&st) && S_ISDIR(st.st_mode) &&
            ((st.st_mode&0777)==0777 || (!fchmod(fd,(st.st_mode&07000)|0777) &&
            !fstat(fd,&st) && (st.st_mode&0777)==0777));
        if(fd>=0)close(fd);
        if(!ok) {
            char msg[192];
            snprintf(msg,sizeof msg,"Cannot enable writes to %s. App unchanged",dirs[i]);
            return result(9,msg);
        }
    }
    return 0;
}
#endif
#ifndef RESTORE
#include <dirent.h>
static const char *const entries[]={
    "/eboot.bin","/sce_sys/param.json","/sce_sys/icon0.png","/sce_sys/pic0.dds",
    "/sce_sys/pic1.png","/sce_module/libc.prx","/.nb-rc1","/.nb-101rc1","/.nb-101rc2","/.nb-101rc3","/.nb-101rc4","/.nb-101rc5","/.nb-101rc6","/.nb-101rc7","/.nb-101","/.nb-102","/.nb-103","/.nb-104",NULL
};
// Refuse to discard foreign files, links, or unrecognized installations.
static int known(const char *dir,const char *prefix) {
    DIR *d=opendir(dir);
    if(!d)return 0;
    int ok=1;
    for(;;){
        errno=0;
        struct dirent *e=readdir(d);
        if(!e){if(errno)ok=0;break;}
        if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
        if(!*prefix && (!strcmp(e->d_name,"sce_sys")||!strcmp(e->d_name,"sce_module")))continue;
        char path[512],rel[320];
        if((size_t)snprintf(rel,sizeof rel,"%s/%s",prefix,e->d_name)>=sizeof rel ||
           (size_t)snprintf(path,sizeof path,"%s/%s",dir,e->d_name)>=sizeof path){ok=0;break;}
        int i=0;
        while(entries[i] && strcmp(entries[i],rel))i++;
        if(!entries[i]||!regular(path)){ok=0;break;}
    }
    return !closedir(d) && ok;
}
static int disposable(void){
    return VALID(HOLD) && isdir(HOLD "/sce_module") &&
        (regular(HOLD "/.nb-rc1")||regular(HOLD "/.nb-101rc1")||regular(HOLD "/.nb-101rc2")||regular(HOLD "/.nb-101rc3")||regular(HOLD "/.nb-101rc4")||regular(HOLD "/.nb-101rc5")||regular(HOLD "/.nb-101rc6")||regular(HOLD "/.nb-101rc7")||regular(HOLD "/.nb-101")||regular(HOLD "/.nb-102")||regular(HOLD "/.nb-103")||regular(HOLD "/.nb-104")) &&
        known(HOLD,"") && known(HOLD "/sce_sys","/sce_sys") && known(HOLD "/sce_module","/sce_module");
}
static int discard(void){
    if(!disposable())return -1;
    for(int i=0;entries[i];i++){
        char path[256];
        snprintf(path,sizeof path,"%s%s",HOLD,entries[i]);
        if(unlink(path)&&errno!=ENOENT)return -1;
    }
    return rmdir(HOLD "/sce_module")||rmdir(HOLD "/sce_sys")||rmdir(HOLD);
}
#endif
int main(void) {
#ifndef RESTORE
    notify_user("Installing PS5SX2-NASBridge v1.0.4...");
    if(absent(ROOT) && mkdir(ROOT,0755))return result(1,"Cannot create homebrew directory");
#endif
    if(!isdir(ROOT)) return result(1,"Homebrew directory unavailable");
    int active=!absent(APP);
#ifdef RESTORE
    if(!isdir(DATA "/PCSX2")||!isdir(BASE)||!VALID(BACK))return result(2,"No valid NASBridge 1.0.4 upgrade backup. Fresh installs have none");
    if(!absent(HOLD))return result(3,"Retired folder occupied. Nothing changed");
    if(active && (!VALID(APP)||!regular(APP "/.nb-104")))return result(4,"Active app is not NASBridge 1.0.4");
    if(active && rename(APP,HOLD))return result(5,"Cannot move NASBridge 1.0.4 aside");
    if(!absent(APP)||rename(BACK,APP)){
        if(active && absent(APP) && !rename(HOLD,APP))return result(6,"Restore failed. NASBridge 1.0.4 reinstated");
        return result(7,"Restore failed. Previous app retained in PCSX2/NASBridge/backup");
    }
    if(active && rename(HOLD,BACK))return result(7,"Previous app restored. Preserve .swap for recovery");
    return result(0,"Previous app restored");
#else
    if(prepare_data())return 9;
    if(active && !VALID(APP))return result(3,"Existing app incomplete or inaccessible. Nothing changed");
    if(active && !absent(APP "/.nb-104"))return result(4,"NASBridge 1.0.4 already present");
    int saved=!absent(BACK);
    int rotate=active && saved;
    if(!absent(HOLD))return result(2,"Recovery pending. Preserve NASBridge/.swap and backup before retrying");
    if(saved && !VALID(BACK))return result(2,"Invalid NASBridge/backup. Preserve and move it before retrying");
    if(mkdir(STAGE,0755))return result(5,"Staging directory occupied or unavailable");
    const char *why="Cannot create staging subdirectories";
    if(mkdir(STAGE "/sce_sys",0755)||mkdir(STAGE "/sce_module",0755))goto fail;
    for(size_t i=0;i<sizeof files/sizeof files[0];i++){
        if(place(files+i)){why=files[i].path;goto fail;}
    }
    // Publish verified defaults only into missing paths. Existing regular files win.
    for(size_t i=0;i<sizeof defaults/sizeof defaults[0];i++){
        const struct Asset *item=defaults+i;
        struct stat st;
        if(!lstat(item->path,&st)){
            if(S_ISREG(st.st_mode))continue;
            why=item->path;goto fail;
        }
        if(errno!=ENOENT){why=item->path;goto fail;}
        char tmp[256];
        if((size_t)snprintf(tmp,sizeof tmp,"%s.nb-XXXXXX",item->path)>=sizeof tmp){why=item->path;goto fail;}
        int fd=mkstemp(tmp);
        if(fd<0){why=item->path;goto fail;}
        struct Asset temp={tmp,item->start,item->end};
        if(close(fd)||place(&temp)||!absent(item->path)||rename(tmp,item->path)){
            unlink(tmp);why=item->path;goto fail;
        }
    }
    why="Cannot back up previous app";
    if(rotate && rename(BACK,HOLD))goto fail;
    if(rotate && !disposable()){
        why="Unknown backup contents. Preserve and move backup before retrying";
        goto undo;
    }
    if(active && (!absent(BACK)||rename(APP,BACK)))goto undo;
    if(!absent(APP)||rename(STAGE,APP)){
        why="Cannot activate fresh install. Check target directory";
        if(active)why=absent(APP)&&!rename(BACK,APP)?"Activation failed. Previous app reinstated":"Activation failed. Previous app retained in PCSX2/NASBridge/backup";
        goto undo;
    }
    if(rotate && discard())return result(10,"Installed. Old backup cleanup incomplete. Check .swap");
    return result(0,active?"Upgrade complete. Previous app in PCSX2/NASBridge/backup":saved?"Reinstalled. Existing backup preserved":"Fresh install complete. No previous app");
undo:
    if(rotate && (!absent(BACK)||rename(HOLD,BACK)))why="Recovery required. Preserve backup and .swap";
fail:
    for(size_t i=0;i<sizeof files/sizeof files[0];i++)unlink(files[i].path);
    rmdir(STAGE "/sce_module");rmdir(STAGE "/sce_sys");rmdir(STAGE);
    return result(8,why);
#endif
}
