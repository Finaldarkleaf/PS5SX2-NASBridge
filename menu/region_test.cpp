#include "region.h"
#include <cassert>
int main(){
 std::string r;
 nbRegion(r,"SLUS-20643");assert(r=="USA");
 nbRegion(r,"SLES-12345");assert(r=="USA");
 r.clear();nbRegion(r,"SLPS-25577");assert(r=="Japan");
 r.clear();nbRegion(r,"SLUS-abcde");assert(r.empty());
 nbRegion(r,"SLES-12345");assert(r=="Europe");
}
