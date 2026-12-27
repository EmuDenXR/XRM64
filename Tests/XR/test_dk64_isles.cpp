/* DK Isles exterior from the three camera captures.
 * No game data needed. The guest function witness is verified in local replay. */
#include <cassert>
#include <cstdio>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
static uint32_t ram[0x800000/4];
#define AT(a) ram[(a)/4]
static int route(int policy=DK64_ENABLED) {
    return dk64_isles_route(ram,sizeof(ram),policy);
}
int main() {
    assert(!dk64_isles_route(nullptr,sizeof(ram),DK64_ENABLED));
    AT(0x755318)=6u<<24; AT(0x750ab4)=1u<<24;
    AT(0x76a0a8)=34; AT(0x7fbb4c)=0x80100000u;
    AT(0x7f6c28)=3; AT(0x7f6c20)=2;
    AT(0x7f6c18)=0x80300000u; AT(0x7f6c1c)=0x80400000u;
    AT(0x400004)=0x11388; AT(0x400008)=0x00010000;
    AT(0x40000c)=0x10000; AT(0x400010)=0x13880101;
    AT(0x76a050)=0x80520000u; AT(0x76a054)=0x80540000u;
    AT(0x76a058)=3000; AT(0x51fff4)=AT(0x53fff4)=3000*8;
    AT(0x76a088)=1520;
    AT(0x657014)=0x10400009u;
    AT(0x655368)=0x0c18b6f7u;
    assert(dk64_isles_portal.patch_count==1 && dk64_isles_portal.fingerprint==0xa34503d9u);
    assert(dk64_isles_portal_words[0].original==AT(0x657014));
    assert(route()==DK64_ISLES_PORTAL && route(DK64_ADAPTIVE)==DK64_ISLES_PORTAL);
    assert(!route(0) && !route(3));
    assert(!dk64_isles_route(ram,sizeof(ram)-4,DK64_ENABLED));
    auto reject=[](unsigned addr,uint32_t bad){
        auto saved=AT(addr); AT(addr)=bad;
        assert(route()==DK64_ISLES_OFF && route(DK64_ADAPTIVE)==DK64_ISLES_OFF);
        AT(addr)=saved;
    };
    for (unsigned map=0;map<216;++map) if (map!=34) reject(0x76a0a8,map);
    reject(0x755318,3u<<24); reject(0x7444ec,6u<<24);
    reject(0x750ab4,0); reject(0x7fbb60,2); reject(0x7fbb60,0x100000);
    reject(0x7fbb4c,0); reject(0x7f6c28,4); reject(0x7f6c20,1);
    reject(0x7f6c1c,0x807ffff0); reject(0x7f6c18,0x80800000);
    reject(0x400004,0x21388); reject(0x40000c,0x10002);
    reject(0x51fff4,500); reject(0x76a054,AT(0x76a050));
    AT(0x76a088)=2150;
    assert(!route(1) && route(2)==DK64_ISLES_PORTAL);
    AT(0x657014)=0x24020001;
    assert(route(1)==DK64_ISLES_PORTAL);
    AT(0x76a088)=2480;
    assert(!route(1) && route(2)==DK64_ISLES_PORTAL);
    AT(0x7444ec)=1u<<24;
    assert(!route(1) && route(2)==DK64_ISLES_SECTIONS);
    AT(0x76a088)=1000;
    assert(route(1)==DK64_ISLES_SECTIONS && !route(0));
    AT(0x76a088)=0; assert(!route(1));
    AT(0x76a088)=2200; assert(!route(1));
    AT(0x655368)=rmgxr_dk64_map_words[0].replacement;
    assert(route(1)==DK64_ISLES_SECTIONS);
    puts("DK Isles exterior routing, isolation and draw budget passed.");
}
