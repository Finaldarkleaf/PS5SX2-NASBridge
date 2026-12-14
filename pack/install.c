// SPDX-License-Identifier: GPL-3.0-or-later
// Offline first-install only. Never replace another title or user data.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef ROOT
#define ROOT "/data/homebrew"
#endif
#define APP ROOT "/PPSA99517"
#define STAGE ROOT "/.nasbridge-99517-install"
struct Asset { const char *path; const unsigned char *start, *end; };
#include "manifest.h"
static int absent(const char *name) {
    struct stat s;
    return lstat(name,&s)<0 && errno==ENOENT;
}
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
    return ok?0:-1;
}
int main(void) {
    if(!absent(APP)) {puts("PS5SX2-NASBridge: target occupied or inaccessible");return 1;}
    if(mkdir(ROOT,0755) && errno!=EEXIST) return 2;
    if(mkdir(STAGE,0755)) return 3;
    if(mkdir(STAGE "/sce_sys",0755) || mkdir(STAGE "/sce_module",0755)) goto fail;
    for(size_t i=0;i<sizeof files/sizeof files[0];i++)
        if(place(files+i)) goto fail;
    if(!absent(APP) || rename(STAGE,APP)) goto fail;
    puts("PS5SX2-NASBridge: installed PPSA99517");
    return 0;
fail:
    for(size_t i=0;i<sizeof files/sizeof files[0];i++) unlink(files[i].path);
    rmdir(STAGE "/sce_module");rmdir(STAGE "/sce_sys");rmdir(STAGE);
    puts("PS5SX2-NASBridge: staging failed");
    return 4;
}
