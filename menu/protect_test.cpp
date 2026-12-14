// SPDX-License-Identifier: GPL-3.0-or-later
#include "protect.h"
#include <cassert>
int main() {
    using namespace nbprotect;
    std::string p="test50.ini",b=p+".nb-v1",s;
    auto put=[](const std::string& name,const std::string& value){
        auto* fp=std::fopen(name.c_str(),"wb");assert(fp);
        assert(std::fwrite(value.data(),1,value.size(),fp)==value.size());
        assert(!std::fclose(fp));
    };
    auto clear=[&]{for(auto path:{p,b,b+".prev",p+".nb-damaged",p+".nb-swap"}) std::remove(path.c_str());};
    clear();
    assert(check(p) && read(b,s)==Result::Missing);
    put(p,"A=1\n");assert(check(p));
    put(p,"A=2\n");assert(check(p));assert(check(p));
    put(p,std::string("A=\0",3));assert(check(p) && recovered);
    assert(read(p,s)==Result::Loaded && s=="A=2\n");
    assert(read(p+".nb-damaged",s)==Result::Loaded && s.size()==3);
    put(b,pack("A=2\n")+"X");put(p,"");assert(check(p));
    assert(read(p,s)==Result::Loaded && s=="A=1\n");
    put(p,"junk");put(b+".prev","broken");assert(!check(p));
    assert(read(p,s)==Result::Loaded && s=="junk");
    clear();
    for(auto pref:{"3 1 2 1","3 1 2 1 1 0 0","3 1 2 1 1 0 0 3 2"}) {
        put(p,pref); assert(check(p,true));
        put(p,"9 9 9 9"); assert(check(p,true));
        assert(read(p,s)==Result::Loaded && s==pref);
    }
    std::remove(p.c_str());assert(check(p,true) && read(p,s)==Result::Missing);
    clear();
}
