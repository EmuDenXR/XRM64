#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
static uint32_t ram[0x800000/4], mirror[0x800000/4];
static uint32_t *node(unsigned i){return ram+0x5000/4+i*27;}
static uint32_t addr(unsigned i){return 0x80005000u+i*108;}
static void init(void)
{
    memset(ram,0,sizeof(ram));
    ram[0x76a0a8/4]=72;
    ram[0x7fc400/4]=addr(0);
    ram[0x76a088/4]=1000;
    ram[0x7fbb34/4]=14<<16;
    ram[0x76a058/4]=3000;
    for (unsigned i=0;i<2;++i) {
        unsigned off=0x40000+0x10000*i;
        ram[0x76a050/4+i]=0x80000000u+off;
        ram[(off-12)/4]=3000*8;
    }
    for (unsigned i=0;i<32;++i) {
        uint32_t *p=node(i);
        p[0]=((i%4==0)?82:75)<<16;
        p[18]=(i&4)<<22;
        p[17]=0x807ffff8;
        p[21]=0x4893b480u;
        p[23]=0x80689ea4u;
        p[24]=0x80689ee4u;
        p[25]=i?addr(i-1):0;
        p[26]=i<31?addr(i+1):0;
    }
}
static unsigned checks;
static void check(int mode,unsigned want)
{
    memcpy(mirror,ram,sizeof(ram));
    if (want) for (unsigned i=0;i<32;i+=4) mirror[0x5000/4+i*27+21]=0x49306440u;
    assert(dk64_tag_barrels(ram,mode)==want);
    assert(!memcmp(mirror,ram,sizeof(ram)));
    ++checks;
}
static void unwind(int mode)
{
    assert(dk64_tag_barrels(ram,mode)==0);
    for (unsigned i=0;i<32;++i) assert(node(i)[21]==0x4893b480u);
    ++checks;
}
static void portal_tests(void) {
    static const uint32_t edge[12][2]={{0,10},{2,11},{3,1},{5,12},{4,1},{5,8},
        {5,6},{5,7},{1,9},{9,10},{10,11},{11,12}};
    init();
    ram[0x750ab4/4]=1<<24;
    ram[0x7f6c28/4]=14; ram[0x7f6c20/4]=24;
    ram[0x7f6c18/4]=0x80020000u;
    ram[0x7f6c1c/4]=0x80030000u;
    ram[0x7f6c80/4]=1;
    ram[0x656fe4/4]=0x00128843u;ram[0x656fec/4]=0x00018843u;
    ram[0x65700c/4]=0x0c195d74u;ram[0x657010/4]=0x02202025u;
    for(unsigned i=0;i<12;++i) {
        uint32_t *e=ram+0x30000/4+i*5;
        e[0]=(i<<16)|edge[i][0];
        e[1]=(edge[i][1]<<16)|800;
        e[2]=i|0x55000000;
        e[3]=(edge[i][1]<<16)|edge[i][0];
        e[4]=800<<16;
    }
    for(unsigned i=0;i<14;++i) {
        ram[0x7f6c58/4]=i<<16;
        assert(dk64_caves_portals_ready(ram,DK64_ENABLED)==(i<5||(i>=9&&i<=12)));
    }
    ram[0x7f6c58/4]=0;
    assert(dk64_caves_portals_ready(ram,DK64_ADAPTIVE));
    ram[0x76a088/4]=2200;
    assert(!dk64_caves_portals_ready(ram,DK64_ADAPTIVE));
    assert(dk64_caves_portals_ready(ram,DK64_ENABLED));
    ram[0x76a088/4]=2800;
    assert(!dk64_caves_portals_ready(ram,DK64_ENABLED));
    ram[0x76a088/4]=1234;
    ram[0x7fbb60/4]=2;
    assert(!dk64_caves_portals_ready(ram,DK64_ENABLED));
    ram[0x7fbb60/4]=0;
    ram[0x30000/4+3]^=1;
    assert(!dk64_caves_portals_ready(ram,DK64_ENABLED));
    assert(dk64_inside_bat_code(0x800248c8));
    assert(dk64_inside_bat_code(0x80026270));
    assert(!dk64_inside_bat_code(0x80026298));
}
static void tag_barrel_tests(void)
{
    /* Llama Temple, one ordinary tag barrel. Test repeated activation,
     * pressure rollback, forged lists, foreign layouts and loaded states. */
    init();
    ram[0x76a0a8/4]=20;
    for (unsigned i=0;i<32;++i) node(i)[0]=75u<<16;
    uint32_t *p=node(5);
    p[0]=82u<<16;
    p[1]=1154011340u;
    p[3]=1159084548u;
    memcpy(mirror,ram,sizeof(ram));
    mirror[0x5000/4+5*27+21]=0x49306440u;
    assert(dk64_tag_barrels(ram,DK64_ENABLED)==1);
    assert(!memcmp(ram,mirror,sizeof(ram)));
    assert(dk64_tag_barrels(ram,DK64_ADAPTIVE)==1);
    ram[0x76a088/4]=2480;
    unwind(DK64_ADAPTIVE);
    ram[0x76a088/4]=1200;
    p[21]=0x49306440u;
    unwind(DK64_OFF);
    p[3]^=1u;check(DK64_ENABLED,0);
    p[3]^=1u;p[1]^=1u;check(DK64_ENABLED,0);
    p[1]^=1u;
    ram[0x76a0a8/4]=61;check(DK64_ENABLED,0);
    ram[0x76a0a8/4]=20;
    node(31)[0]=82u<<16;check(DK64_ENABLED,0);
    node(31)[0]=75u<<16;
    p[24]++;check(DK64_ENABLED,0);
    p[24]--;
    for (unsigned map=0;map<216;map++) {
        if (map==20) continue;
        ram[0x76a0a8/4]=map;check(DK64_ENABLED,0);
    }
}

static void dk64_test_no_invalidate(void*,uint32_t,size_t) {assert(0);}
static void local_portal_tests(void)
{
    unsigned bridge=0;
    assert(dk64_portal_scene(7,19,36,&bridge)==0xbcc460cdu);
    assert(bridge==0xf0ffu); /* 8..11 belong to a cycle */
    assert(!dk64_portal_scene(7,19,38,&bridge));
    assert(!dk64_portal_scene(26,31,78,&bridge)); /* shift alias */
    const unsigned excluded[]={8u,17u,34u,69u,72u,97u,176u,200u,203u};
    for (unsigned map : excluded)
        assert(!dk64_portal_scene(map,2,2,&bridge));
    assert(dk64_portal_known_word(0x34020001u));
    assert(dk64_portal_known_word(0x34028000u));
    assert(!dk64_portal_known_word(0x34020000u));
    assert(!dk64_portal_known_word(0x3402000au));
    assert(!dk64_portal_known_word(0x24020001u));
    assert(!dk64_portal_known_word(0x3402ffffu));
    init();
    for (unsigned i=0;i<6;++i) {
        const rmgxr_cull_patch *w=dk64_caves_words+i;
        ram[(w->address-0x80000000u)/4]=w->replacement;
    }
    for (unsigned i=0;i<5;++i) {
        /* Unknown mask, unequal masks, partial sequence, arbitrary
         * opcode, or a full sequence in foreign surrounding code. */
        ram[0x657704/4]=i==0 ? 0x3402000au : 0x34020001u;
        ram[0x657748/4]=i==1 ? 0x34020002u : ram[0x657704/4];
        ram[0x657754/4]=i==2 ? dk64_caves_words[4].original :
            i==3 ? 0x01234fffu : dk64_caves_words[4].replacement;
        memcpy(mirror,ram,sizeof(ram));
        assert(dk64_portal_update(ram,sizeof(ram),RMGXR_DK64_US_MD5,
               0,DK64_OFF,dk64_test_no_invalidate,NULL)==RMGXR_CULL_SIGNATURE_REFUSED);
        assert(!memcmp(mirror,ram,sizeof(ram)));
    }
    assert(dk64_portal_update(ram,16,RMGXR_DK64_US_MD5,0,DK64_OFF,
           dk64_test_no_invalidate,NULL)==RMGXR_CULL_MEMORY_REFUSED);
}

int main(void)
{
    init();check(0,0);check(1,8);check(1,8);unwind(0);
    check(2,8);unwind(0);
    ram[0x76a088/4]=2150;check(1,0);check(2,8);check(1,8);
    ram[0x76a088/4]=2480;unwind(1);
    ram[0x76a088/4]=2600;check(2,0);
    ram[0x76a088/4]=2500;check(2,8);
    ram[0x76a088/4]=2750;unwind(2);
    init();ram[0x7fbb34/4]=42<<16;check(2,0);
    ram[0x7fbb34/4]=41<<16;check(2,8);
    ram[0x7fbb34/4]=45<<16;check(2,8);
    ram[0x7fbb34/4]=46<<16;unwind(2);
    init();ram[0x76a0a8/4]=71;check(2,0);
    init();ram[0x76a058/4]=6000;check(2,0);
    init();ram[0x76a088/4]=0;check(2,0);
    init();node(31)[26]=addr(0);check(2,0);
    init();node(29)[26]=0x807ffff8;check(2,0);
    init();node(29)[26]=0x80000001;check(2,0);
    init();node(28)[23]++;check(2,0);
    init();node(28)[24]++;check(2,0);
    init();node(28)[18]=2<<24;check(2,0);
    init();node(28)[21]++;check(2,0);
    init();node(28)[0]=1u<<16;check(2,0);
    init();node(31)[0]=82u<<16;check(2,0);
    init();node(31)[25]=0;check(2,0);
    init();node(8)[21]=0x49306440u;unwind(0);
    tag_barrel_tests();
    local_portal_tests();
    portal_tests();
    printf("PASS %u barrel safety checks\n",checks);
}
