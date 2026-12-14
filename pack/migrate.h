// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <cerrno>
#include <string>
namespace nb51 {
static bool seed(const std::string& a,const std::string& b) {
  struct stat st{};
  if(lstat(a.c_str(),&st)) return errno==ENOENT;
  if(!S_ISREG(st.st_mode)||st.st_size>1048576) return true;
  int in=open(a.c_str(),O_RDONLY|O_NOFOLLOW);
  if(in<0) return false;
  int out=open(b.c_str(),O_CREAT|O_EXCL|O_WRONLY,0600);
  if(out<0){bool exists=errno==EEXIST;close(in);return exists;}
  char buf[4096]; ssize_t n; off_t total=0;
  while((n=read(in,buf,sizeof buf))>0){
    if(write(out,buf,n)!=n) break;
    total+=n;
  }
  close(in);
  if(close(out)||n!=0||total!=st.st_size){unlink(b.c_str());return false;}
  return true;
}
static void migrate(const std::string& base) {
  std::string dst=base+"/NASBridge", games=base+"/settings", flag=dst+"/.imported";
  struct stat st{};
  for(auto& path:{dst,dst+"/settings"}){
    if(mkdir(path.c_str(),0700)&&errno!=EEXIST)return;
    if(lstat(path.c_str(),&st)||!S_ISDIR(st.st_mode))return;
  }
  if(!lstat(flag.c_str(),&st)||errno!=ENOENT)return;
  if(!seed(base+"/gs.ini",dst+"/gs.ini"))return;
  if(!lstat(games.c_str(),&st)){
    if(!S_ISDIR(st.st_mode))return;
    DIR* d=opendir(games.c_str());if(!d)return;
    bool ok=true;
    for(;;){
      errno=0;auto* entry=readdir(d);
      if(!entry){if(errno)ok=false;break;}
      std::string name=entry->d_name;
      if(name.size()>4 && name.substr(name.size()-4)==".ini")
        ok=seed(games+"/"+name,dst+"/settings/"+name)&&ok;
    }
    closedir(d);if(!ok)return;
  }else if(errno!=ENOENT)return;
  int fd=open(flag.c_str(),O_CREAT|O_EXCL|O_WRONLY,0600);
  if(fd>=0)close(fd);
}
}
