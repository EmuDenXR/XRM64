#ifndef RMGXR_DK64_VISIBILITY_H
#define RMGXR_DK64_VISIBILITY_H
#include "RmgXrCullProfile.h"
/* DK64 USA exact retail ROM. Original words and FNV witness recovered from
 * a locally verified gzip-compressed global_asm overlay (ROM offset 0x113F0,
 * native VRAM base 0x805FB300). Nothing is written to the ROM.
 *
 * 0x80658E8C is used at precisely two actor/prop Gfx display-list callsites
 * (0x80630F24/0x80637CA0), which return the existing DL when rejected.
 * The initial screen X/Y patch altered boot cutscene activation; this witness is now RESTORE-ONLY for stale savestates. Never apply those replacement words.
 * 0x80655258 recursively marks previously LOADED map chunks visible. Replace
 * just its visibility-predicate call, after the original loaded flag check.
 * Do not globally alter the shared box/frustum function 0x8062DBDC because
 * it also has other callers whose gameplay/streaming use is not established.
 */
#define RMGXR_DK64_US_MD5 "9EC41ABF2519FC386CADD0731F6E868C"
static const rmgxr_cull_patch rmgxr_dk64_actor_words[]={
    {0x80659098U,0x14200016U,0x00000000U}, /* left reject branch, delay is nop */
    {0x806590b4U,0x1420000fU,0x00000000U}, /* right reject */
    {0x806590d4U,0x14200007U,0x00000000U}, /* top reject */
    {0x806590ecU,0x10200003U,0x10000003U}  /* always return 0; delay sets v0=0 */
};
static const rmgxr_cull_patch rmgxr_dk64_map_words[]={
    {0x80655368U,0x0c18b6f7U,0x24020001U} /* loaded chunk only: li v0,1, fall through */
};
static const rmgxr_cull_profile rmgxr_dk64_actor_rollback={
    "dk64-render-actor-screen-bounds","USA retail",RMGXR_DK64_US_MD5,
    0x80658e8cU,0x278U/4U,0x7e33bcdaU,
    rmgxr_dk64_actor_words,sizeof(rmgxr_dk64_actor_words)/sizeof(rmgxr_dk64_actor_words[0])
};
static const rmgxr_cull_profile rmgxr_dk64_loaded_map={
    "dk64-render-loaded-map-chunks","USA retail",RMGXR_DK64_US_MD5,
    0x80655258U,0x1b8U/4U,0xffe1de59U,
    rmgxr_dk64_map_words,sizeof(rmgxr_dk64_map_words)/sizeof(rmgxr_dk64_map_words[0])
};
/* Guest symbols verified in exact USA overlay: game_mode=0x80755318
 * (6=GAME_MODE_ADVENTURE), is_cutscene_active=0x807444EC, player pointer
 * 0x807FBB4C. Keep logo/menu/cutscenes/initialization completely untouched.
 * Native word layout is host DWORD-swapped; high byte is the guest u8.
 */
static int rmgxr_dk64_adventure_ready(const uint32_t*dram,size_t bytes){
    uint32_t player;
    if(!dram||bytes<0x800000)return 0;
    if((dram[0x755318U/4U]>>24)!=6U||(dram[0x7444ecU/4U]>>24)!=0U)return 0;
    player=dram[0x7fbb4cU/4U];
    return player>=0x80000000U&&player<0x80800000U&&!(player&3U);
}
#endif
