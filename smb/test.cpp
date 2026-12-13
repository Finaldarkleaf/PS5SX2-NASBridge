// SPDX-License-Identifier: GPL-3.0-or-later
#include "OrbisNfs.h"
#include <cassert>
#include <cstdint>
extern "C" uint64_t nb_smb_data_count(int);
#include <cstdlib>
#include <csignal>
extern "C" unsigned nb_smb_counter(int);
extern "C" bool nb_select_profile(int);
extern "C" const char* nb_smb_probe(bool);
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <dlfcn.h>
#include <string>

// Test stand-ins for the local directory API supplied by RADV.
extern "C" DIR* ps5_opendir(const char* path) {
    return reinterpret_cast<decltype(&opendir)>(dlsym(RTLD_NEXT,"opendir"))(path);
}
extern "C" dirent* ps5_readdir(DIR* d) {
    return reinterpret_cast<decltype(&readdir)>(dlsym(RTLD_NEXT,"readdir"))(d);
}
extern "C" int ps5_closedir(DIR* d) {
    return reinterpret_cast<decltype(&closedir)>(dlsym(RTLD_NEXT,"closedir"))(d);
}
extern "C" int ps5_access(const char* path, int mode) {
    return reinterpret_cast<decltype(&access)>(dlsym(RTLD_NEXT,"access"))(path,mode);
}

int main(int argc, char** argv) {
    assert(argc==2);
    signal(SIGPIPE,SIG_IGN);
    OrbisNfs::SetShares("");
    auto shares=OrbisNfs::MountAll(5000);
    assert(shares.size()==1);
    fprintf(stderr,"%s\n", shares.front().state.c_str());
    if (!strcmp(argv[1],"missing")) {
        assert(!shares.front().mounted);
        assert(shares.front().state.find("share denied/error") != std::string::npos);
        return 0;
    }
    if (!strcmp(argv[1],"stall")) {
        assert(!shares.front().mounted);
        assert(shares.front().state.find("dialect negotiation") != std::string::npos);
        return 0;
    }
    assert(shares.front().mounted);
    if (!strcmp(argv[1],"bench")) {
        for (auto path:{"/nfs/@smb/Disc 1.iso","/nfs/@smb/Disc 2.chd"}) {
            auto fd=open(path,O_RDONLY);
            assert(fd>=0);
            unsigned char buf[2048];
            auto verify=[&](long long off) {
                assert(pread(fd,buf,sizeof(buf),off)==sizeof(buf));
                for(size_t j=0;j<sizeof(buf);++j) {
                    auto pos=off+j;
                    assert(buf[j]==(pos<200800?pos%251:0));
                }
            };
            auto start=OrbisNfs::GetStats();
            for(int j=0;j<64;j++) verify((j%4)*65536LL);
            auto end=OrbisNfs::GetStats();
            fprintf(stderr,"Seek trace %s: %llu RPCs, %llu bytes\n",path,
                (unsigned long long)(end.rpcs-start.rpcs),(unsigned long long)(end.bytes-start.bytes));
#ifdef BASELINE
            assert(end.rpcs-start.rpcs==64);
#else
            assert(end.rpcs-start.rpcs==4);
            assert(nb_smb_data_count(1)>=60);
#endif
            verify(65536-511);
            for(int j=0;j<10;j++) verify((j*70157)%300000);
            verify(0x100000000LL-4096);
            assert(close(fd)==0);
            fd=open(path,O_RDONLY);
            assert(fd>=0);
            start=OrbisNfs::GetStats();
            for(int j=0;j<1024;j++) verify(j*2048LL);
            end=OrbisNfs::GetStats();
            fprintf(stderr,"Sequential trace %s: %llu RPCs, %llu bytes\n",path,
                (unsigned long long)(end.rpcs-start.rpcs),(unsigned long long)(end.bytes-start.bytes));
            assert(end.rpcs-start.rpcs<=8);
            assert(close(fd)==0);
        }
        return 0;
    }
    if (!strcmp(argv[1],"recover")) {
        assert(!nb_select_profile(4));
        assert(system("cp test.ini test.ini.2")==0);
        assert(nb_select_profile(2));
        std::string status=nb_smb_probe(true);
        for(int i=0;i<120 && status.starts_with("Testing");i++) { usleep(100000);status=nb_smb_probe(false); }
        fprintf(stderr,"SMB read test: %s\n",status.c_str());
        assert(status.find("MiB/s")!=std::string::npos && status.find("first read")!=std::string::npos);
        assert(nb_select_profile(1));
        assert(status.find("1811 SMB entries")!=std::string::npos);
        auto* iso=fopen("/nfs/@smb/Disc 1.iso","rb");
        auto* chd=fopen("/nfs/@smb/Disc 2.chd","rb");
        assert(iso && chd);
        unsigned char b[32];
        assert(fread(b,1,32,iso)==32);
        assert(system("sudo systemctl reset-failed smbd && sudo systemctl restart smbd && sleep 1")==0);
        for(auto* f:{iso,chd}) {
            assert(fseeko(f,0x100000021LL,SEEK_SET)==0);
            assert(fread(b,1,4,f)==4 && !memcmp(b,"tail",4));
        }
        assert(nb_smb_counter(0)==1 && nb_smb_counter(1)==1);
        assert(system("touch '/tmp/discs/PS2/Disc 1.iso' && sudo systemctl reset-failed smbd && sudo systemctl restart smbd && sleep 1")==0);
        assert(fseeko(iso,0,SEEK_SET)==0 && fread(b,1,4,iso)==0);
        assert(nb_smb_counter(2)>0);
        assert(fseeko(iso,0x100000021LL,SEEK_SET)==0 && fread(b,1,4,iso)==0);
        fclose(iso);fclose(chd);
        fprintf(stderr,"Verified probe, recovery on two handles and changed-image refusal\n");
        return 0;
    }
    assert(shares.front().state.find(std::string("0x0")+argv[1])!=std::string::npos);
    auto* local=opendir(".");
    assert(local && readdir(local) && closedir(local)==0 && access("test.ini", R_OK)==0);
    auto* dir=opendir("/nfs/@smb");
    assert(dir);
    int files=0, total=0;
    while (auto* e=readdir(dir)) {
        std::string path=std::string("/nfs/@smb/")+e->d_name;
        struct stat st{};
        assert(stat(path.c_str(),&st)==0 && S_ISREG(st.st_mode));
        ++total;
        if (!strcmp(e->d_name,"Disc 1.iso") || !strcmp(e->d_name,"Disc 2.chd")) ++files;
    }
    assert(total==1811 && access("/nfs/@smb/Disc 1.iso",R_OK)==0);
    fprintf(stderr,"Verified %d remote entries and local fallback\n",total);
    assert(files==2 && closedir(dir)==0);
    for (auto path : {"/nfs/@smb/Disc 1.iso", "/nfs/@smb/Disc 2.chd"}) {
        struct stat st{};
        assert(stat(path,&st)==0 && st.st_size==0x100000025LL);
        assert(!fopen(path,"wb"));
        auto* f=fopen(path,"rb");
        assert(f);
        unsigned char bytes[70000];
        for (auto offset : {64000, 123, 80000, 0}) {
            assert(fseeko(f,offset,SEEK_SET)==0);
            assert(fread(bytes,1,sizeof(bytes),f)==sizeof(bytes));
            for (size_t i=0;i<sizeof(bytes);i++) assert(bytes[i]==(offset+i)%251);
        }
        assert(fseeko(f,-4,SEEK_END)==0 && fread(bytes,1,8,f)==4);
        assert(!memcmp(bytes,"tail",4) && feof(f));
        assert(!fclose(f));
        int fd=open(path,O_RDONLY);
        assert(fd>=0 && pread(fd,bytes,4,st.st_size-4)==4);
        assert(!memcmp(bytes,"tail",4) && !close(fd));
    }
}
