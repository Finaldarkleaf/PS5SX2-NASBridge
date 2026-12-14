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
#define DATA "/data"
#endif
#define ROOT DATA "/homebrew"
#define APP ROOT "/PPSA99203"
#define STAGE ROOT "/.nb-101rc1-stage"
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
#define BACK DATA "/NASBridge-backup-101rc1"
#define HOLD DATA "/NASBridge-retired-101rc1"
static int isdir(const char *path) {
    struct stat st;
    return !lstat(path,&st) && S_ISDIR(st.st_mode);
}
static int regular(const char *path) {
    struct stat st;
    return !lstat(path,&st) && S_ISREG(st.st_mode) && st.st_size>0;
}
#define VALID(dir) (isdir(dir) && regular(dir "/eboot.bin") && isdir(dir "/sce_sys") && regular(dir "/sce_sys/param.json"))
#define LOG DATA "/NASBridge-install-101rc1.txt"
static int result(int code,const char *msg) {
#ifdef RESTORE
    const char *op="restore";
#else
    const char *op="install";
#endif
    char line[320];
    int n=snprintf(line,sizeof line,"NASBridge 1.0.1 RC1 %s [%d] %s\n",op,code,msg);
    fputs(line,stdout);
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
// Parent directories precede children. Never follow symlinks or modify existing modes.
static int prepare_data(void) {
    static const char *const dirs[] = {
        EMUDATA, EMUDATA "/bios", EMUDATA "/cheats", EMUDATA "/flags",
        EMUDATA "/games", EMUDATA "/patches", EMUDATA "/settings",
        EMUDATA "/memcards", EMUDATA "/savestates", EMUDATA "/covers",
        EMUDATA "/logs", EMUDATA "/textures", EMUDATA "/overlays",
        EMUDATA "/resources", EMUDATA "/resources/shaders",
        EMUDATA "/resources/shaders/common", EMUDATA "/resources/shaders/vulkan"
    };
    for(size_t i=0;i<sizeof dirs/sizeof dirs[0];++i) {
        const char *path=dirs[i];
        if(isdir(path)) continue;
        if(!absent(path) || mkdir(path,0755) || !isdir(path)) {
            char msg[192];
            snprintf(msg,sizeof msg,"Cannot prepare directory %s. App unchanged",path);
            return result(9,msg);
        }
    }
    return 0;
}
#endif
int main(void) {
#ifndef RESTORE
    if(absent(ROOT) && mkdir(ROOT,0755))return result(1,"Cannot create homebrew directory");
#endif
    if(!isdir(ROOT)) return result(1,"Homebrew directory unavailable");
    int active=!absent(APP);
#ifdef RESTORE
    if(!VALID(BACK))return result(2,"No valid NASBridge 1.0.1 RC1 upgrade backup. Fresh installs have none");
    if(!absent(HOLD))return result(3,"Retired folder occupied. Nothing changed");
    if(active && (!VALID(APP)||!regular(APP "/.nb-101rc1")))return result(4,"Active app is not NASBridge 1.0.1 RC1");
    if(active && rename(APP,HOLD))return result(5,"Cannot move NASBridge 1.0.1 RC1 aside");
    if(!absent(APP)||rename(BACK,APP)){
        if(active && absent(APP) && !rename(HOLD,APP))return result(6,"Restore failed. NASBridge 1.0.1 RC1 reinstated");
        return result(7,"Restore failed. Previous app retained in NASBridge-backup-101rc1");
    }
    return result(0,"Previous app restored");
#else
    if(!absent(BACK)||!absent(HOLD))return result(2,"NASBridge 1.0.1 RC1 backup or retired folder occupied. Nothing changed");
    if(active && !VALID(APP))return result(3,"Existing app incomplete or inaccessible. Nothing changed");
    if(active && !absent(APP "/.nb-101rc1"))return result(4,"NASBridge 1.0.1 RC1 already present");
    if(prepare_data())return 9;
    if(mkdir(STAGE,0755))return result(5,"Staging directory occupied or unavailable");
    const char *why="Cannot create staging subdirectories";
    if(mkdir(STAGE "/sce_sys",0755)||mkdir(STAGE "/sce_module",0755))goto fail;
    for(size_t i=0;i<sizeof files/sizeof files[0];i++){
        if(place(files+i)){why=files[i].path;goto fail;}
    }
    why="Cannot back up previous app";
    if(active && (!absent(BACK)||rename(APP,BACK)))goto fail;
    if(!absent(APP)||rename(STAGE,APP)){
        why="Cannot activate fresh install. Check target directory";
        if(active)why=absent(APP)&&!rename(BACK,APP)?"Activation failed. Previous app reinstated":"Activation failed. Previous app retained in NASBridge-backup-101rc1";
        goto fail;
    }
    return result(0,active?"Upgrade complete. Previous app in NASBridge-backup-101rc1":"Fresh install complete. No previous app");
fail:
    for(size_t i=0;i<sizeof files/sizeof files[0];i++)unlink(files[i].path);
    rmdir(STAGE "/sce_module");rmdir(STAGE "/sce_sys");rmdir(STAGE);
    return result(8,why);
#endif
}
