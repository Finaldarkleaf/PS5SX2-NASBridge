// SPDX-License-Identifier: GPL-3.0-or-later
// Simulate SMB responses against the function extracted after cache integration.
#include <algorithm>
#include <atomic>
#include <thread>
#include <memory>
#include <string>
#include <cassert>
#include <cerrno>
#include <fcntl.h>
#define Log(...) ((void)0)
constexpr int SMB2_TYPE_FILE=1;
struct smb2_stat_64{int smb2_type=1;unsigned long long smb2_size=8192,smb2_ino=7,smb2_mtime=1,smb2_mtime_nsec=0;};
struct smb2fh{} handle;
double clock48=1;
double Now(){return clock48;}
int fault=0,reads=0,attempts=0;
std::atomic<unsigned> smbAttempts{},smbFailures{},smbDeferred{},smbRecovered{},g_rpcs{};
struct SmbClient {
 std::string host,share,folder,version,user,domain,password;
 bool guest=false,resume=false,anonymousSession=false,retired=false;
 int lastError=0;
 double cooldown=0;
 SmbClient* ctx=this;
 void trace(const char*){}
 bool attempt(int ms,std::string&,bool){++attempts;lastError=-ETIMEDOUT;return fault!=1;}
};
struct Share {std::shared_ptr<SmbClient> smb=std::make_shared<SmbClient>();std::string state;};
struct NfsFile {
 Share* share;std::shared_ptr<SmbClient> owner;bool changed=false;
 smb2fh* remote=&handle;std::string inner="game";struct {unsigned long long size=8192,ino=7,mtime=1,mtime_nsec=0;} attr;
 void invalidate(){}
};
int smb2_get_max_read_size(SmbClient*){return 4096;}
int smb2_pread(SmbClient* c,smb2fh*,uint8_t*,size_t n,uint64_t off){
 ++reads;assert(off==256 && n==512);
 if(fault==6)return -EACCES;
 if(fault==7)return 512;
 if(!c->resume)return -EIO;
 return fault==4?0:512;
}
smb2fh* smb2_open(SmbClient*,const char*,int){return fault==2?nullptr:&handle;}
int smb2_close(SmbClient*,smb2fh*){return 0;}
int smb2_fstat(SmbClient*,smb2fh*,smb2_stat_64* i){if(fault==3)i->smb2_ino++;return fault==5;}
#include "recovery.inc"
int main(){
 for(fault=0;fault<=7;++fault){
  Share s;auto orig=s.smb;NfsFile f{&s,orig};reads=attempts=0;
  auto run=[&]{return SmbRead(f,nullptr,512,256);};
  if(fault==7){assert(run()==512 && attempts==0 && reads==1);continue;}
  if(fault==0){assert(run()==512 && s.smb!=orig && f.owner==s.smb && orig->retired);
   NfsFile other{&s,orig};assert(SmbRead(other,nullptr,512,256)==512 && attempts==1);continue;}
  assert(run()<0 && s.smb==orig && f.owner==orig && !orig->retired);
  if(fault==6){assert(attempts==0);continue;}
  int before=reads;assert(run()<0 && reads==before && attempts==1);
  if(fault==3){assert(f.changed);continue;}
  clock48+=6;int old=fault;fault=0;assert(run()==512 && reads==before+1 && attempts==2);fault=old;
 }
 assert(smbDeferred==4 && smbRecovered==5);
}