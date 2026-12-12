// SPDX-License-Identifier: GPL-3.0-or-later
#include "OrbisNfs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv) {
    assert(argc==2);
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
    assert(shares.front().state.find(std::string("0x0")+argv[1])!=std::string::npos);
    auto* dir=opendir("/nfs/@smb");
    assert(dir);
    int files=0;
    while (auto* e=readdir(dir))
        if (!strcmp(e->d_name,"Disc 1.iso") || !strcmp(e->d_name,"Disc 2.chd")) ++files;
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
