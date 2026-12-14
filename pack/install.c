// SPDX-License-Identifier: GPL-3.0-or-later
// Offline replacement with a retained original directory.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef DATA
#define DATA "/data"
#endif
#define ROOT DATA "/homebrew"
#define APP ROOT "/PPSA99203"
#define STAGE ROOT "/.nb52-stage"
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
#define BACK DATA "/NASBridge-backup-52"
#define HOLD DATA "/NASBridge-retired-52"
static int isdir(const char *path) {
    struct stat st;
    return !lstat(path,&st) && S_ISDIR(st.st_mode);
}
static int regular(const char *path) {
    struct stat st;
    return !lstat(path,&st) && S_ISREG(st.st_mode) && st.st_size>0;
}
#define VALID(dir) (isdir(dir) && regular(dir "/eboot.bin") && isdir(dir "/sce_sys") && regular(dir "/sce_sys/param.json"))
int main(void) {
    if(!isdir(ROOT)) return 1;
#ifdef RESTORE
    if(!VALID(BACK) || !absent(HOLD)) return 2;
    int active=!absent(APP);
    if(active && (!VALID(APP) || !regular(APP "/.nb52") || rename(APP,HOLD))) return 3;
    if(rename(BACK,APP)) {
        if(active && absent(APP)) rename(HOLD,APP);
        return 4;
    }
    puts("Previous PS5SX2 app restored");
#else
    if(!VALID(APP) || !absent(BACK) || !absent(HOLD) || !absent(APP "/.nb52")) return 2;
    if(mkdir(STAGE,0755)) return 3;
    if(mkdir(STAGE "/sce_sys",0755) || mkdir(STAGE "/sce_module",0755)) goto fail;
    for(size_t i=0;i<sizeof files/sizeof files[0];i++)
        if(place(files+i)) goto fail;
    if(!absent(BACK) || rename(APP,BACK)) goto fail;
    if(!absent(APP) || rename(STAGE,APP)) {
        if(absent(APP)) rename(BACK,APP);
        goto fail;
    }
    puts("Installed PS5SX2-NASBridge Test 52");
    return 0;
fail:
    for(size_t i=0;i<sizeof files/sizeof files[0];i++) unlink(files[i].path);
    rmdir(STAGE "/sce_module");rmdir(STAGE "/sce_sys");rmdir(STAGE);
    return 4;
#endif
    return 0;
}
