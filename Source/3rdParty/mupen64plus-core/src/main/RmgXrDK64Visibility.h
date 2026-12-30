#ifndef RMGXR_DK64_VISIBILITY_H
#define RMGXR_DK64_VISIBILITY_H
#include "RmgXrCullProfile.h"
/* DK64 USA exact retail ROM. Original words and FNV witness recovered from
 * the user's own gzip-compressed global_asm overlay (ROM offset 0x113F0,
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
/* Animated map surfaces (e.g. water): the original routine 8065F678 first
 * checks at least one referenced chunk is loaded (8065FB04), skips surfaces
 * already processed, computes the normal bounding box, and calls 8062DBDC.
 * Change only the following conditional branch to its original accepted
 * path. Both branches execute the same original load in the delay slot
 * when taken. Preallocated vertex/display-list buffers and all other
 * checks remain untouched. Do not patch the shared frustum predicate.
 */
static const rmgxr_cull_patch rmgxr_dk64_surface_words[]={
    {0x8065f840U,0x54400005U,0x10000005U}
};
static const rmgxr_cull_profile rmgxr_dk64_animated_surfaces={
    "dk64-render-loaded-animated-surfaces","USA retail",RMGXR_DK64_US_MD5,
    0x8065f678U,0x2ecU/4U,0x9577a888U,
    rmgxr_dk64_surface_words,sizeof(rmgxr_dk64_surface_words)/sizeof(rmgxr_dk64_surface_words[0])
};
/* Render-only actor/prop/billboard gates, resident render tree, and camera-distance fade.
 * Exact retail function witnesses. Preserve original object/scene masks, loaded checks,
 * optional effects outside their authored distance, and shared lighting/streaming predicates. */
static const rmgxr_cull_patch rmgxr_dk64_actor_render_words[]={
    {0x80630f08U,0x100001c3U,0x10000001U},
    {0x80630f2cU,0x50400004U,0x10000004U},
};
static const rmgxr_cull_profile rmgxr_dk64_actor_render={
    "dk64-actor-render","USA retail",RMGXR_DK64_US_MD5,
    0x80630dccU,0x860U/4U,0x142a1ce0U,
    rmgxr_dk64_actor_render_words,sizeof(rmgxr_dk64_actor_render_words)/sizeof(rmgxr_dk64_actor_render_words[0])
};
static const rmgxr_cull_patch rmgxr_dk64_prop_render_words[]={
    {0x806370d8U,0x1000029fU,0x10000012U},
};
static const rmgxr_cull_profile rmgxr_dk64_prop_render={
    "dk64-prop-render","USA retail",RMGXR_DK64_US_MD5,
    0x80636ffcU,0xb70U/4U,0xcc51123fU,
    rmgxr_dk64_prop_render_words,sizeof(rmgxr_dk64_prop_render_words)/sizeof(rmgxr_dk64_prop_render_words[0])
};
static const rmgxr_cull_patch rmgxr_dk64_billboard_render_words[]={
    {0x80637c2cU,0x1000059bU,0x10000014U},
    {0x80637c30U,0x02001025U,0x87b401beU},
    {0x80637ca8U,0x50400007U,0x10000007U},
    {0x80638044U,0x45020006U,0x00000000U},
    {0x80638048U,0x44943000U,0x00000000U},
};
static const rmgxr_cull_profile rmgxr_dk64_billboard_render={
    "dk64-billboard-render","USA retail",RMGXR_DK64_US_MD5,
    0x80637b6cU,0x1750U/4U,0xfc29c39eU,
    rmgxr_dk64_billboard_render_words,sizeof(rmgxr_dk64_billboard_render_words)/sizeof(rmgxr_dk64_billboard_render_words[0])
};
static const rmgxr_cull_patch rmgxr_dk64_world_render_tree_words[]={
    {0x8062d674U,0x14400003U,0x10000003U},
};
static const rmgxr_cull_profile rmgxr_dk64_world_render_tree={
    "dk64-world-render-tree","USA retail",RMGXR_DK64_US_MD5,
    0x8062d620U,0x4d4U/4U,0x3aa1189aU,
    rmgxr_dk64_world_render_tree_words,sizeof(rmgxr_dk64_world_render_tree_words)/sizeof(rmgxr_dk64_world_render_tree_words[0])
};
static const rmgxr_cull_patch rmgxr_dk64_distance_fade_words[]={
    {0x8065ce4cU,0x3c0f8080U,0x8fa80014U},
    {0x8065ce50U,0x91efc929U,0x240900ffU},
    {0x8065ce54U,0x27bdffe0U,0x03e00008U},
    {0x8065ce58U,0x3c0e8080U,0xa5090000U},
};
static const rmgxr_cull_profile rmgxr_dk64_distance_fade={
    "dk64-distance-fade","USA retail",RMGXR_DK64_US_MD5,
    0x8065ce4cU,0x16cU/4U,0xc12de618U,
    rmgxr_dk64_distance_fade_words,sizeof(rmgxr_dk64_distance_fade_words)/sizeof(rmgxr_dk64_distance_fade_words[0])
};
static const rmgxr_cull_profile *const rmgxr_dk64_render_profiles[]={
    &rmgxr_dk64_actor_render,
    &rmgxr_dk64_prop_render,
    &rmgxr_dk64_billboard_render,
    &rmgxr_dk64_world_render_tree,
    &rmgxr_dk64_distance_fade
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
/* Press Start pans through Jungle Japes without an Adventure player.
 * Only opt the animated surface pass in here, never actors or map chunks. */
static int rmgxr_dk64_title_water_ready(const uint32_t*dram,size_t bytes){
    return dram && bytes>=0x800000U &&
        (dram[0x755318U/4U]>>24)==3U &&
        (dram[0x7444ecU/4U]>>24)==0U && dram[0x76a0a8U/4U]==7U;
}
/* DK64 US. Only change the distance passed to the render-list constructor.
 * Both original booleans are 1. Reuse t8 and the three spill slots for
 * unsigned(t7 - 300) < 500 ? +512 : +0. Signed sentinel/long distances
 * are unchanged. The constructor copies the coordinates and never moves
 * the actor. Reload exactly those fields via the callee-saved actor pointer
 * before the original ledge code. Never alter actor state or spawn ranges. */
static const rmgxr_cull_patch rmgxr_dk64_actor_range_words[] = {
    {0x80665ff0U,0x24080001U,0x25e8fed4U}, /* addiu t0,t7,-300 */
    {0x80665ff4U,0xafa80028U,0xafb80028U}, /* sw t8,40(sp) */
    {0x80666000U,0xe7ae0044U,0x2d0801f4U}, /* sltiu t0,t0,500 */
    {0x80666004U,0xe7ac0048U,0x00084240U}, /* sll t0,t0,9 */
    {0x80666008U,0xe7a2004cU,0x01e87821U}, /* addu t7,t7,t0 */
    {0x80666024U,0xc7a2004cU,0xc602007cU},
    {0x80666028U,0xc7ac0048U,0xc60c0080U},
    {0x8066602cU,0xc7ae0044U,0xc60e0084U}
};
static const rmgxr_cull_profile rmgxr_dk64_actor_range = {
    "dk64-actor-draw-range","USA retail",RMGXR_DK64_US_MD5,
    0x80665fb4U,0xdcU/4U,0xacfec48aU,rmgxr_dk64_actor_range_words,
    sizeof(rmgxr_dk64_actor_range_words)/sizeof(rmgxr_dk64_actor_range_words[0])
};

/* Native word order. Never retain guest addresses across VI or state loads. */
static uint32_t *dk64_view(uint32_t *ram, uint32_t addr, uint32_t size)
{
    if ((addr & 3u) || addr < 0x80000000u || size > 0x800000u ||
        addr > 0x80800000u - size)
        return NULL;
    return ram + (addr - 0x80000000u)/4;
}
static float dk64_coord(const uint32_t *v)
{
    float result;
    memcpy(&result,v,sizeof(result));
    return result;
}
static int dk64_constructor_matches(const uint32_t *ram)
{
    uint32_t hash=2166136261u;
    unsigned i;
    for (i=0x6303c4/4; i<0x630588/4; ++i)
        hash=(hash ^ ram[i])*16777619u;
    return hash==0x01903a4du;
}

/* Training Grounds only, scheduled before the map allocates its Gfx pair.
 * Use the game's own size computation for both mallocs AND its bounds check.
 * ((4+1)*16-1)*8*8-8=5048 commands, versus 3000. No heap relocation in
 * live saves, no change to the exception or to the 6000-command branch. */
static const rmgxr_cull_patch dk64_dl_words[] = {
    {0x805fe57cu,0x01044023u,0x01044021u}
};
static const rmgxr_cull_profile dk64_dl = {
    "dk64-training-gfx","USA retail",RMGXR_DK64_US_MD5,
    0x805fe544u,0xf0u/4u,0x336cb563u,dk64_dl_words,1
};
/* Validate both display lists and their allocation headers, never resize a
 * running map. This helper is used only with the two fixed counts below. */
static int dk64_buffer_pair(uint32_t *ram, unsigned commands)
{
    uint32_t x=ram[0x76a050/4],y=ram[0x76a054/4],n=commands*8u;
    return ram[0x76a058/4]==commands &&
           x>=0x80000010u && y>=0x80000010u &&
           dk64_view(ram,x,n) && dk64_view(ram,y,n) &&
           (x>=y+n+16u || y>=x+n+16u) &&
           ram[(x-0x8000000cu)/4]==n && ram[(y-0x8000000cu)/4]==n;
}


static int dk64_has_space(uint32_t *ram)
{
    return ram[0x76a0a8/4]==176u && dk64_buffer_pair(ram,5048u);
}

/* Only gameplay maps where the matching loaded model and range were
 * observed. Never use this path for story copies or Training Grounds. */
static int dk64_field_map(unsigned scene)
{
    switch(scene) {
    case 7: case 12: case 15: case 34: case 38:
    case 99: case 134: case 135: case 164: case 168: case 169:
        return 1;
    default: return 0;
    }
}

/* Exact two-condition, one-action Kong cue, wherever the game places it.
 * The 400-unit interaction block, inverted conditions, and shared opcode
 * 32 evaluator must remain original. Match all four portrait variants.
 * Only commit after an intact, bounded chain. */
static unsigned dk64_cues(uint32_t *ram, uint32_t *props, unsigned count, int enable)
{
    unsigned i, changed=0;
    if (ram[(0x747e70+94*4)/4]!=0x8064826cu)
        return 0;
    for (i=0; i<count; ++i) {
        uint32_t *p=props+i*36, *behavior, *target=NULL, link;
        unsigned j;
        if (!p[0x7c/4])
            continue;
        behavior=dk64_view(ram,p[0x7c/4],0xa4);
        if (!behavior) continue;
        link=behavior[0xa0/4];
        for (j=0; link && j<64; ++j) {
            uint32_t *b=dk64_view(ram,link,0x50);
            if (!b) break;
            if ((b[0]&0xff00ffffu)==0x02000001u && b[1]==0x000a0000u &&
                b[2]==0x20u && (b[3]==(1000u<<16) || b[3]==(1400u<<16) ||
                                b[3]==(3800u<<16)) &&
                (b[4]>>16)==0 && ((b[10]>>8)&255u)==1 &&
                b[11]==0x0007005eu && (b[12]&0xfffcffffu)==0) {
                if (target) break;
                target=&b[3];
            }
            link=b[0x4c/4];
        }
        if (!link && target) {
            /* This condition generates the portrait and arrow together. Our
             * billboard path already draws both fully opaque beyond 1400.
             * No change to the sprite allocator or the 400-unit interaction. */
            const uint32_t range=(enable && dk64_has_space(ram)) ? 3800u : 1400u;
            const uint32_t want=(enable ? range : 1000u)<<16;
            if (*target!=want) { *target=want; ++changed; }
        }
    }
    return changed;
}

/* Per-game launch values. The general visibility gate only accepts a
 * boolean. Parse the DK64-specific policy separately, failing closed. */
enum { DK64_OFF=0, DK64_ADAPTIVE=1, DK64_ENABLED=2 };
static int dk64_mode(const char *flag)
{
    if (!flag || !*flag || flag[1]) return DK64_OFF;
    return *flag=='1' ? DK64_ADAPTIVE : *flag=='2' ? DK64_ENABLED : DK64_OFF;
}

/* Bound the incremental load, not the original scene. Model 1 = mesh, 2 =
 * billboard. Keep only the best K candidates. Existing selections get a
 * small distance margin to avoid swaps on every camera movement. */
enum { DK64_MESHES=6, DK64_GENERAL=2, DK64_PLANTS=43, DK64_PLANT_RANGE=3000, DK64_QUEUE_MAX=1536,
       DK64_FIELD_COUNT=24, DK64_FIELD_RANGE=2560, DK64_ATLAS_RANGE=1152,
       DK64_FIELD_ADMIT=2150, DK64_FIELD_STOP=2480, DK64_PLANT_COST=40 };

/* DK Isles exterior. The camera projects a single open boundary between
 * terrain 0 and 1 into a 320x240 scissor. If it misses, the far half of
 * the island never enters the render list. The later loaded-map filter
 * cannot bring it back. Use the native near-portal path (parent scissor)
 * after the original eligibility checks. The next ANDI still derives s4
 * from v0; leave the destination mask, visited chain and list order intact.
 * Do not generalize to interiors with arbitrary portal graphs. */
static const rmgxr_cull_patch dk64_isles_portal_words[]={
    {0x80657014U,0x10400009U,0x24020001U}
};
static const rmgxr_cull_profile dk64_isles_portal={
    "dk64-isles-exterior","USA retail",RMGXR_DK64_US_MD5,
    0x80656f14U,0x5a4U/4U,0xa34503d9U,
    dk64_isles_portal_words,1
};
enum { DK64_ISLES_OFF, DK64_ISLES_SECTIONS, DK64_ISLES_PORTAL };
static int dk64_isles_route(uint32_t *ram, size_t bytes, int mode)
{
    uint32_t *edge, commands, limit, cut;
    if (!ram || bytes<0x800000u || ram[0x76a0a8/4]!=34u ||
        (mode!=DK64_ADAPTIVE && mode!=DK64_ENABLED) ||
        (ram[0x755318/4]>>24)!=6 || !dk64_view(ram,ram[0x7fbb4c/4],4) ||
        (ram[0x750ab4/4]>>24)!=1 || (ram[0x7fbb60/4]&0x100002u) ||
        ram[0x7f6c28/4]!=3 || ram[0x7f6c20/4]!=2 ||
        !dk64_view(ram,ram[0x7f6c18/4],3*456) || !dk64_buffer_pair(ram,3000u))
        return DK64_ISLES_OFF;
    /* Two reciprocal ten-byte entries for portal 0, no edge to chunk 2.
     * Their traversal flags change as the game walks the graph. */
    edge=dk64_view(ram,ram[0x7f6c1c/4],20);
    if (!edge || edge[0]!=0 || edge[1]!=0x00011388u ||
        (edge[2]&65535u)!=0 || edge[3]!=0x00010000u || (edge[4]>>16)!=5000u)
        return DK64_ISLES_OFF;
    cut=ram[0x7444ec/4]>>24;
    if (cut>1u) return DK64_ISLES_OFF;
    if (mode==DK64_ADAPTIVE) {
        const rmgxr_cull_patch *site=cut ? rmgxr_dk64_map_words : dk64_isles_portal_words;
        commands=ram[0x76a088/4];
        limit=ram[(site->address-0x80000000u)/4]==site->replacement ?
              DK64_FIELD_STOP : DK64_FIELD_ADMIT;
        if (!commands || commands>=limit) return DK64_ISLES_OFF;
    }
    /* During a cinematic, only admit static sections of already visible
     * terrain (including tower group 23). Leave the portal, actors, props,
     * animated surfaces and camera on the original cinematic path. */
    return cut ? DK64_ISLES_SECTIONS : DK64_ISLES_PORTAL;
}

/* Crystal Caves. The near-portal predicate 806575D0 has one direct caller
 * (8065700C), which passes its unsigned portal number in s1 and a0. Keep
 * successful tests and both original traversal/eligibility checks. At its
 * two false returns, use bit(s1) from mask 0x0f17: the eight links between
 * sectors 0..4 and 9..12. Keep all other portal tests native. Do not change
 * loading, actor simulation, door flags, sector masks or player position. */
static const rmgxr_cull_patch dk64_caves_words[]={
    {0x80657700u,0x10000015u,0x10000014u}, /* failed plane proximity */
    {0x80657704u,0x00001025u,0x24020f17u}, /* delay: li v0,0xf17 */
    {0x80657744u,0x50400004u,0x50400003u}, /* failed polygon test */
    {0x80657748u,0x00001025u,0x24020f17u}, /* taken delay only */
    {0x80657754u,0x00001025u,0x02221006u}, /* false only: srlv v0,v0,s1 */
    {0x80657768u,0x00000000u,0x30420001u}  /* return delay: andi v0,v0,1 */
};
static const rmgxr_cull_profile dk64_caves_portals={
    "dk64-caves-entrance","USA retail",RMGXR_DK64_US_MD5,
    0x806575d0u,0x19cu/4u,0xad204409u,dk64_caves_words,6
};
static int dk64_caves_portals_ready(uint32_t *ram,int policy)
{
    /* Exact reciprocal edge list, excluding the game's dynamic flags. */
    static const uint8_t endpoints[12][2]={
        {0,10},{2,11},{3,1},{5,12},{4,1},{5,8},
        {5,6},{5,7},{1,9},{9,10},{10,11},{11,12}
    };
    unsigned i, origin, used;
    uint32_t *edges;
    if(ram[0x76a0a8/4]!=72u || (ram[0x750ab4/4]>>24)!=1 ||
        (ram[0x7fbb60/4]&0x100002u) || !dk64_buffer_pair(ram,3000u) ||
        ram[0x7f6c28/4]!=14u || ram[0x7f6c20/4]!=24u ||
        !dk64_view(ram,ram[0x7f6c18/4],14*456) ||
        ram[0x656fe4/4]!=0x00128843u || ram[0x656fec/4]!=0x00018843u ||
        ram[0x65700c/4]!=0x0c195d74u || ram[0x657010/4]!=0x02202025u)
        return 0;
    origin=ram[0x7f6c58/4]>>16; /* first sector in the last traversal */
    if (!ram[0x7f6c80/4] || (origin>12u || (origin>4u && origin<9u))) return 0;
    used=ram[0x76a088/4];
    if (!used || used>=(ram[0x657700/4]==0x10000014u ? 2730u : 2370u)) return 0;
    if (policy==DK64_ADAPTIVE && (!used ||
        used>=(ram[0x657700/4]==0x10000014u ? DK64_FIELD_STOP : DK64_FIELD_ADMIT)))
        return 0;
    edges=dk64_view(ram,ram[0x7f6c1c/4],24*10);
    if (!edges) return 0;
    for (i=0; i<12; ++i) {
        const uint32_t a=endpoints[i][0], b=endpoints[i][1];
        const uint32_t *e=edges+i*5;
        if (e[0]!=((i<<16)|a) || e[1]!=((b<<16)|800u) || (e[2]&65535u)!=i ||
            e[3]!=((b<<16)|a) || (e[4]>>16)!=800u) return 0;
    }
    return 1;
}

/* Ordinary adventure rooms only. Extend one local neighborhood of the
 * current traversal. Larger, scripted and unidentified layouts
 * stay native. DK Isles and Crystal Caves retain their dedicated paths.
 * Eligibility (visited edges, scripted gates, room masks and destination
 * visibility) and all state changes stay inside the original game code. */
/* The signature covers ordered endpoints, indices and both directional
 * distances. Precomputed bridge bits admit only links whose endpoints
 * disconnect on removing this pair from the verified graph. Parallel
 * edges and all links inside cycles are excluded. */
static uint32_t dk64_portal_scene(unsigned map, unsigned n, unsigned directed, unsigned *bridge)
{
    switch (map) {
    case   4: *bridge=0x0001u; return n==2u && directed==2u ? 0xde193b5bu : 0u;
    case   7: *bridge=0xf0ffu; return n==19u && directed==36u ? 0xbcc460cdu : 0u;
    case  12: *bridge=0x0007u; return n==4u && directed==6u ? 0xf48c1895u : 0u;
    case  13: *bridge=0x0001u; return n==2u && directed==2u ? 0x921d7cb7u : 0u;
    case  16: *bridge=0x007fu; return n==8u && directed==14u ? 0xebbdbd3fu : 0u;
    case  19: *bridge=0x0003u; return n==3u && directed==4u ? 0x32b69535u : 0u;
    case  20: *bridge=0x003fu; return n==7u && directed==12u ? 0xda77b73du : 0u;
    case  21: *bridge=0x0003u; return n==3u && directed==4u ? 0x32b69535u : 0u;
    case  30: *bridge=0xffffu; return n==18u && directed==34u ? 0xe23f43cdu : 0u;
    case  33: *bridge=0x0001u; return n==2u && directed==2u ? 0xc7197007u : 0u;
    case  36: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case  38: *bridge=0x0fffu; return n==13u && directed==24u ? 0x20e56431u : 0u;
    case  43: *bridge=0x0021u; return n==5u && directed==12u ? 0x19f29523u : 0u;
    case  46: *bridge=0x0003u; return n==3u && directed==4u ? 0x24b17b25u : 0u;
    case  47: *bridge=0x0003u; return n==4u && directed==8u ? 0x8179261du : 0u;
    case  48: *bridge=0xffffu; return n==18u && directed==34u ? 0xf6fe087du : 0u;
    case  49: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  52: *bridge=0x0001u; return n==2u && directed==2u ? 0xc7197007u : 0u;
    case  56: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  57: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  58: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  59: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  61: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  62: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  64: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case  87: *bridge=0x000fu; return n==5u && directed==8u ? 0x61abe3adu : 0u;
    case  88: *bridge=0x0003u; return n==3u && directed==4u ? 0x4f2125a5u : 0u;
    case 105: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case 108: *bridge=0x00ffu; return n==9u && directed==16u ? 0x8a303f15u : 0u;
    case 112: *bridge=0x03ffu; return n==11u && directed==20u ? 0x26efed07u : 0u;
    case 113: *bridge=0x001fu; return n==6u && directed==10u ? 0xf4fb6801u : 0u;
    case 114: *bridge=0x001fu; return n==6u && directed==10u ? 0x185943afu : 0u;
    case 151: *bridge=0x003fu; return n==7u && directed==12u ? 0x6d64fed3u : 0u;
    case 163: *bridge=0x007fu; return n==8u && directed==14u ? 0x613ca7e7u : 0u;
    case 164: *bridge=0x000fu; return n==5u && directed==8u ? 0xccebe60du : 0u;
    case 166: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case 167: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case 168: *bridge=0x0001u; return n==2u && directed==2u ? 0xb1ea2937u : 0u;
    case 169: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 170: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 173: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 174: *bridge=0x0003u; return n==3u && directed==4u ? 0x68b7b2bfu : 0u;
    case 175: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 178: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 183: *bridge=0x001fu; return n==6u && directed==10u ? 0x6bdf5025u : 0u;
    case 189: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 193: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    case 194: *bridge=0x0003u; return n==3u && directed==4u ? 0x68b7b2bfu : 0u;
    case 195: *bridge=0x0001u; return n==2u && directed==2u ? 0xbcf4e6a7u : 0u;
    default: return 0;
    }
}

/* Mask bit i affects only edge i. The N64's variable shift takes the
 * low five bits of s1. Verify the whole caller (including its s2/2
 * calculation), refuse >=33 pairs and use ORI to zero-extend the mask.
 * Thus ids 16..31 keep their original test, and ids >=32 cannot wrap. */
static uint32_t dk64_portal_mask(uint32_t *ram, int policy)
{
    const unsigned n=ram[0x7f6c28/4], directed=ram[0x7f6c20/4];
    const unsigned root=ram[0x7f6c58/4]>>16, visited=ram[0x7f6c80/4];
    const unsigned used=ram[0x76a088/4];
    const unsigned adaptive=policy==DK64_ADAPTIVE;
    unsigned i, mask=0, links=0;
    unsigned bridge=0; const uint32_t layout=dk64_portal_scene(ram[0x76a0a8/4],n,directed,&bridge);
    uint32_t *edges, hash=2166136261u, actual=2166136261u;
    if ((policy!=DK64_ENABLED && !adaptive) || !layout ||
        !dk64_view(ram,ram[0x7fbb4c/4],0x160u) ||
        !dk64_view(ram,ram[0x7fc924/4],0x228u) ||
        n<2u || n>32u || !directed || (directed&1u) || directed>64u ||
        !visited || visited>n || root>=n ||
        (ram[0x750ab4/4]>>24)!=1 || (ram[0x7fbb60/4]&0x100002u) ||
        !used || used>=(adaptive ? 2050u : 2400u) ||
        !dk64_buffer_pair(ram,3000u) || !dk64_view(ram,ram[0x7f6c18/4],n*456u))
        return 0;
    /* At these entrances the extra rooms cost over 250 commands
     * or 40 percent of the original list. Keep that direction native
     * in Adaptive. No transient counter or history across state loads. */
    if (adaptive && !root) {
        switch (ram[0x76a0a8/4]) {
        case 4: case 12: case 21: case 33: case 43: case 46:
        case 47: case 108: case 112: case 114: return 0;
        }
    }
    edges=dk64_view(ram,ram[0x7f6c1c/4],directed*10u);
    if (!edges) return 0;
    for (i=0; i<directed/2u; ++i) {
        const uint32_t *e=edges+i*5;
        const unsigned a=e[0]&65535u, b=e[1]>>16;
        unsigned j;
        /* Two reciprocal ten-byte entries. Distance may be asymmetric.
         * The last two bytes are native dynamic traversal flags. */
        if ((e[0]>>16)!=i || (e[2]&65535u)!=i || e[3]!=((b<<16)|a) ||
            !(e[1]&65535u) || !(e[4]>>16) || a>=n || b>=n || a==b)
            return 0;
        /* Include both distance fields, never the two dynamic flag bytes. */
        { const unsigned row[8]={i,a,b,e[1]&65535u,i,b,a,e[4]>>16};
          for (j=0; j<8; ++j) actual=(actual^row[j])*16777619u; }
        if (i<16u && (bridge&(1u<<i)) && (a==root || b==root) && links<(adaptive ? 2u : 3u)) {
            mask |= 1u<<i;
            ++links;
        }
    }
    if (actual!=layout || !mask || (ram[0x657704/4]!=(0x34020000u|mask) && used>=(adaptive ? 1180u : 1430u)))
        return 0;
    for (i=0x656f14/4; i<0x6574b8/4; ++i) hash=(hash^ram[i])*16777619u;
    return hash==0xa34503d9u ? mask : 0;
}

/* Only recognize masks this layout set can actually produce at
 * some origin in either policy. Never infer ownership from a prefix. */
static int dk64_portal_known_word(unsigned instruction)
{
    switch(instruction) {
    case 0x34020001u: case 0x34020002u: case 0x34020003u: case 0x34020004u:
    case 0x34020005u: case 0x34020006u: case 0x34020007u: case 0x34020008u:
    case 0x34020009u: case 0x3402000bu: case 0x3402000cu: case 0x3402000du:
    case 0x3402000eu: case 0x34020010u: case 0x34020014u: case 0x34020018u:
    case 0x3402001cu: case 0x34020020u: case 0x34020023u: case 0x34020030u:
    case 0x34020040u: case 0x34020041u: case 0x34020043u: case 0x34020060u:
    case 0x34020080u: case 0x34020081u: case 0x340200c0u: case 0x340200e0u:
    case 0x34020100u: case 0x34020104u: case 0x34020180u: case 0x34020200u:
    case 0x34020241u: case 0x34020300u: case 0x34020380u: case 0x34020400u:
    case 0x34020500u: case 0x34020600u: case 0x34020700u: case 0x34020800u:
    case 0x34020802u: case 0x34020c00u: case 0x34021000u: case 0x34021800u:
    case 0x34022000u: case 0x34023000u: case 0x34023800u: case 0x34024000u:
    case 0x34026000u: case 0x34027000u: case 0x34028000u: case 0x3402a000u:
    case 0x3402e000u:
        return 1;
    default: return 0;
    }
}

/* The dynamic profile uses the same two false results as the Caves
 * profile. Require matching immediates on both sites and at most three
 * selected portals to recover a previous state. No state lives outside
 * RDRAM. Every transaction validates the whole near-portal predicate. */
static int dk64_portal_transaction(uint32_t *ram,size_t bytes,const char *md5,
    unsigned instruction, int requested,
    void (*invalidate)(void *,uint32_t,size_t), void *user)
{
    rmgxr_cull_patch words[6];
    rmgxr_cull_profile profile=dk64_caves_portals;
    unsigned i, patched=0;
    const int caves=instruction==dk64_caves_words[1].replacement;
    if (!ram || bytes<0x800000u) return RMGXR_CULL_MEMORY_REFUSED;
    if (!caves && !dk64_portal_known_word(instruction))
        return RMGXR_CULL_SIGNATURE_REFUSED;
    memcpy(words,dk64_caves_words,sizeof(words));
    words[1].replacement=words[3].replacement=instruction;
    for (i=0; i<6; ++i) {
        const uint32_t value=ram[(words[i].address-0x80000000u)/4];
        if (value==words[i].replacement) ++patched;
        else if (value!=words[i].original) return RMGXR_CULL_SIGNATURE_REFUSED;
    }
    if (patched && patched!=6) return RMGXR_CULL_SIGNATURE_REFUSED;
    if (!caves) profile.id="dk64-local-portal";
    profile.patches=words;
    return rmgxr_cull_apply(&profile,ram,bytes,md5,requested,invalidate,user);
}
static int dk64_portal_update(uint32_t *ram,size_t bytes,const char *md5,
    int allowed, int policy, void (*invalidate)(void *,uint32_t,size_t), void *user)
{
    unsigned old, want=0;
    int result=RMGXR_CULL_IDLE;
    if (!ram || bytes<0x800000u) return RMGXR_CULL_MEMORY_REFUSED;
    old=ram[0x657704/4];
    if (allowed && policy!=DK64_OFF && dk64_constructor_matches(ram)) {
        if (ram[0x76a0a8/4]==72u) {
            if (dk64_caves_portals_ready(ram,policy)) want=dk64_caves_words[1].replacement;
        } else {
            const unsigned mask=dk64_portal_mask(ram,policy);
            if (mask) want=0x34020000u | mask;
        }
    }
    if (ram[0x657700/4]==dk64_caves_words[0].replacement && old!=want) {
        if (old!=ram[0x657748/4]) return RMGXR_CULL_SIGNATURE_REFUSED;
        result=dk64_portal_transaction(ram,bytes,md5,old,0,invalidate,user);
        if (result!=RMGXR_CULL_RESTORED) return result;
    }
    return want ? dk64_portal_transaction(ram,bytes,md5,want,1,invalidate,user) : result;
}

/* Only validated 600-unit ground billboard families. Keep submerged
 * sprites, waterfall effects, pickups and unrelated ranges independent. */
static int dk64_ground_plant(unsigned type)
{
    switch(type) {
    case 0x05: case 0x39: case 0x3d: case 0x43: case 0x44:
    case 0x46: case 0x4c: case 0x1df: case 0x1e2: case 0x1e7:
        return 1;
    default: return 0;
    }
}
typedef struct { uint32_t *field; uint32_t value; float score; } dk64_pick;
typedef struct { unsigned meshes, cards, cues; } dk64_counts;
static void dk64_offer(dk64_pick *choices,unsigned *used,unsigned cap,
                       uint32_t *field,uint32_t value,float score)
{
    unsigned k=*used;
    if (k==cap && choices[k-1].score<=score) return;
    if (k<cap) ++*used;
    while(k && choices[k-1].score>score) {
        if (k<cap) choices[k]=choices[k-1];
        --k;
    }
    choices[k].field=field;
    choices[k].value=value;
    choices[k].score=score;
}

/* Two more already-loaded meshes and two general sprites, without
 * enlarging any guest allocation or writing a new kind of saved range.
 * Keep the original slots and all special Isles and foliage reservations.
 * Restrict this supplement to known adventure rooms and validated lists. */
enum { DK64_EXTRA_PROPS=2 };
typedef struct { unsigned scene, ready, active, blocked; } dk64_prop_budget;
static dk64_prop_budget dk64_extra_budget;

static unsigned dk64_prop_reserve(dk64_prop_budget *state,uint32_t *ram,int mode,
                                  unsigned used,int training)
{
    unsigned bridge=0;
    const unsigned scene=ram[0x76a0a8/4];
    if (!mode || state->scene!=scene) {
        state->scene=scene;
        state->ready=state->active=state->blocked=0;
    }
    if (!mode || state->blocked) return 0;
    if (!used || (ram[0x750ab4/4]>>24)!=1u || (ram[0x7fbb60/4]&0x100002u) ||
        !rmgxr_dk64_adventure_ready(ram,0x800000u) ||
        (!training && (!dk64_buffer_pair(ram,3000u) ||
         !(scene==72u ? dk64_caves_portals_ready(ram,mode) :
           dk64_portal_scene(scene,ram[0x7f6c28/4],ram[0x7f6c20/4],&bridge))))) {
        state->ready=state->active=0;
        return 0;
    }
    /* A busy list releases the supplement immediately. Never oscillate
     * near the boundary by re-admitting on the next smaller list. */
    if (used>=(training ? 3900u : DK64_FIELD_ADMIT)) {
        if (state->active) state->blocked=1;
        state->active=state->ready=0;
    } else if (!state->active) {
        if (mode==DK64_ENABLED) state->active=1;
        else if (used>=(training ? 3100u : 1500u)) state->ready=0;
        else if (++state->ready>=24u) state->active=1;
    }
    return state->active ? DK64_EXTRA_PROPS : 0;
}

/* The game sorts each chunk's two render lists by camera distance. Match
 * a node back to the live prop, its model, its index and authored range.
 * No world-sector activation, simulation changes, partitions or particles.
 * Only positive ranges are eligible. Restore from immutable model metadata
 * on disable, pause, unloading, and budget eviction. */
static dk64_counts dk64_range_tick(uint32_t *ram,size_t size,int enable)
{
    dk64_counts out={0};
    const int fixed=enable==DK64_ENABLED;
    unsigned plantCount=0,extra=0,retained=0;
    int extended,field,normal;
    unsigned commands;
    dk64_pick plants[DK64_PLANTS];
    /* Keep the six ordinary mesh slots. Cover the five palms, nearby
     * warp pads and up to four gold pickups that would otherwise lose a slot.
     * Only the game's loaded nodes qualify. Never recreate a collected item. */
    enum { islesSlots=5, pickupSlots=4 };
    dk64_pick palms[islesSlots], pads[islesSlots], pickups[pickupSlots];
    unsigned np=0, nw=0, ng=0;
    dk64_pick meshes[DK64_MESHES+DK64_EXTRA_PROPS+2*islesSlots+pickupSlots], cards[DK64_GENERAL+DK64_EXTRA_PROPS];
    struct { uint32_t *field; uint32_t original; } undo[DK64_QUEUE_MAX];
    uint32_t *chunks, *props, *cam;
    float eye[3]={0};
    unsigned i,j,cc,count,visited=0,pending=0;
    if (!ram || size<0x800000u || ram[0x76a0a8/4]>=216u)
        return out;
    extended=dk64_has_space(ram);
    field=dk64_field_map(ram[0x76a0a8/4]);
    normal=field && dk64_buffer_pair(ram,3000u);
    commands=ram[0x76a088/4];
    cc=ram[0x7f6c28/4];
    count=ram[0x747d70/4];
    if (!count || count>2048 || cc>256) return out;
    props=dk64_view(ram,ram[0x7f6000/4],count*144u);
    chunks=dk64_view(ram,ram[0x7f6c18/4],cc*456u);
    cam=dk64_view(ram,ram[0x7fc924/4],0x228u);
    if (!props || (cc && !chunks)) return out;
    if (cam) {
        for (i=0;i<3;++i) {
            eye[i]=dk64_coord(cam+0x21c/4+i);
            if (!(eye[i]>-65536.f && eye[i]<65536.f)) enable=0;
        }
    } else enable=0;
    const unsigned reserve=dk64_prop_reserve(&dk64_extra_budget,ram,enable,commands,extended);
    const int isles=enable && normal && dk64_isles_route(ram,size,enable)==DK64_ISLES_PORTAL;
    out.cues=dk64_cues(ram,props,count,enable);
    for (i=0;i<cc;++i) {
        uint32_t *chunk=chunks+i*114;
        int loaded=(chunk[0]>>24)==1u;
        for (j=0;j<2;++j) {
            uint32_t link=chunk[5+2*j],prev=0;
            while (link) {
                uint32_t *node=dk64_view(ram,link,40), *p, *model;
                unsigned kind,idx,limit,base,goal,type,plant,legacy,wild,prior;
                float x,y,z,d2;
                if (!node || ++visited>DK64_QUEUE_MAX || node[6]!=prev)
                    goto invalid;
                prev=link;
                link=node[5];
                kind=node[9]>>24;
                if (kind!=1 && kind!=2) continue;
                idx=node[7]&65535u;
                if (idx>=count) continue;
                p=props+idx*36;
                if ((p[0x88/4]>>16)!=idx || p[8]!=node[0]) continue;
                model=dk64_view(ram,node[0],kind==1 ? 0xc6 : 0x60);
                if (!model) continue;
                if ((kind==1 ? (model[0xb4/4]&65535u) : model[0x4c/4]>>16)!=idx)
                    continue;
                limit=node[7]>>16;
                base=model[(kind==1 ? 0xc0 : 0x58)/4]>>16;
                goal=kind==1 ? 1700u : 900u;
                type=p[0x84/4]>>16;
                /* Recognize shorter ranges from older saves only where
                 * those builds could have installed them. */
                legacy=kind==2 && ram[0x76a0a8/4]==176u &&
                    (type==0x39 || type==0x43 || type==0x46 || type==0x3d ||
                     (type==0x05 && base==600));
                plant=kind==2 && base==600 && dk64_ground_plant(type);
                wild=plant && field;
                plant=plant && ram[0x76a0a8/4]==176u;
                prior=wild && (limit==DK64_FIELD_RANGE || limit==DK64_FIELD_RANGE+1 ||
                    ((limit==DK64_ATLAS_RANGE || limit==DK64_ATLAS_RANGE+1) &&
                     type!=0x4c && type!=0x1e2));
                if (base<300 || base>=goal ||
                    (limit!=base && limit!=goal && !prior && !(legacy && limit==920) &&
                     !(plant && (limit==DK64_PLANT_RANGE || limit==DK64_PLANT_RANGE+1))))
                    continue;
                x=dk64_coord(node+1)-eye[0];
                y=dk64_coord(node+2)-eye[1];
                z=dk64_coord(node+3)-eye[2];
                d2=x*x+y*y+z*z;
                /* Keep a stable selection across camera cuts, including near
                 * plants. Delay writes until the complete list validates. */
                if (plant && extended && enable && loaded && plantCount<DK64_PLANTS &&
                    d2>=0.0f && d2<DK64_PLANT_RANGE*DK64_PLANT_RANGE) {
                    plants[plantCount].field=&node[7];
                    plants[plantCount++].value=(DK64_PLANT_RANGE<<16)|idx;
                } else if (limit!=base) {
                    undo[pending].field=&node[7];
                    undo[pending++].original=(base<<16)|idx;
                }
                if (!enable || !loaded || !(d2>=0.92f*base*base)) continue;
                /* Use the last completed list as a backstop, not a forecast.
                 * Preserve headroom and prefer existing winners during motion.
                 * Never consume the mesh or two original general slots. */
                if (wild && normal &&
                    (fixed || (commands && commands<(prior ? DK64_FIELD_STOP : DK64_FIELD_ADMIT))) &&
                    d2<DK64_FIELD_RANGE*DK64_FIELD_RANGE) {
                    retained+=prior;
                    dk64_offer(plants,&plantCount,fixed ? DK64_PLANTS : DK64_FIELD_COUNT,&node[7],
                        (DK64_FIELD_RANGE<<16)|idx,prior ? d2*0.75f : d2);
                }
                if (!(d2<goal*goal)) continue;
                if (limit==goal || (plant && limit==DK64_PLANT_RANGE+1) ||
                    (prior && (limit==DK64_FIELD_RANGE+1 || limit==DK64_ATLAS_RANGE+1))) d2*=0.80f;
                if (kind==1) {
                    if (isles && (fixed ||
                        (commands && commands<(limit==goal ? DK64_FIELD_STOP : DK64_FIELD_ADMIT)))) {
                        if (base==600 && type==0x6cu && !p[0x7c/4])
                            dk64_offer(palms,&np,islesSlots,&node[7],(goal<<16)|idx,d2);
                        else if (base==600 && type>=0x210u && type<=0x214u && d2<1200.f*1200.f)
                            dk64_offer(pads,&nw,islesSlots,&node[7],(goal<<16)|idx,d2);
                        else if (base==900 && type==0x74u)
                            dk64_offer(pickups,&ng,pickupSlots,&node[7],(goal<<16)|idx,d2);
                    }
                    /* Keep canopy continuity even in dense scenes. */
                    if ((p[0x84/4]>>16)==0x6cu) d2*=0.30f;
                    dk64_offer(meshes,&out.meshes,DK64_MESHES+reserve,&node[7],(goal<<16)|idx,d2);
                } else {
                    dk64_offer(cards,&out.cards,DK64_GENERAL+reserve,&node[7],(goal<<16)|idx,d2);
                }
            }
        }
    }
    /* Enabled keeps a fixed range within validated pool capacities.
     * Adaptive only: limit new admissions by the last completed command list. Do not
     * charge the plants already in that list a second time. No additions
     * at 2150, release all extra field slots at 2480 of 3000. This is a
     * conservative estimate, not a replacement for buffer validation. */
    if (normal && !fixed && plantCount>retained) {
        unsigned spare=commands<DK64_FIELD_ADMIT ?
            (DK64_FIELD_ADMIT-commands)/DK64_PLANT_COST : 0;
        if (plantCount>retained+spare) plantCount=retained+spare;
    }
    for (i=0;i<np+nw+ng;++i) {
        const dk64_pick *pick=i<np ? &palms[i] : i<np+nw ? &pads[i-np] : &pickups[i-np-nw];
        for (j=0;j<out.meshes && meshes[j].field!=pick->field;++j) {}
        if (j==out.meshes) meshes[out.meshes++]=*pick;
    }
    /* Retain both ordinary slots and the original competition for them.
     * A plant winning one keeps its long range. One extra unit tags that
     * winner for the next tick's distance margin without storing pointers. */
    for (i=0;i<plantCount;++i) {
        for (j=0;j<out.cards && cards[j].field!=plants[i].field;++j) {}
        if (j<out.cards) cards[j].value=plants[i].value+(1u<<16);
        else {
            if (*plants[i].field!=plants[i].value) *plants[i].field=plants[i].value;
            ++extra;
        }
    }
    for (i=0;i<pending;++i) {
        unsigned k;
        for(k=0;k<out.meshes && meshes[k].field!=undo[i].field;++k) {}
        if(k<out.meshes) continue;
        for(k=0;k<out.cards && cards[k].field!=undo[i].field;++k) {}
        if(k<out.cards) continue;
        for(k=0;k<plantCount && plants[k].field!=undo[i].field;++k) {}
        if(k==plantCount) *undo[i].field=undo[i].original;
    }
    for (i=0;i<out.meshes;++i)
        if (*meshes[i].field!=meshes[i].value) *meshes[i].field=meshes[i].value;
    for (i=0;i<out.cards;++i)
        if (*cards[i].field!=cards[i].value) *cards[i].field=cards[i].value;
    out.cards+=extra;
    return out;
invalid:
    out.meshes=out.cards=0;
    return out;
}
/* Restore only fingerprinted Flower Test save-state overlays before updating. */
static const rmgxr_cull_patch dk64_swarm_legacy_words[] = {
    {0x80026024u,0x3c010001u,0x3c010004u},
    {0x80026030u,0x3421de84u,0x34210000u},
    {0x800261a4u,0x3c018003u,0x3c013780u},
    {0x800261a8u,0xc426a044u,0x44813000u}
};
static const rmgxr_cull_profile dk64_swarm_legacy = {
    "dk64-legacy-critters","USA retail",RMGXR_DK64_US_MD5,
    0x8002601cu,0x27cu/4u,0x5940d7a2u,dk64_swarm_legacy_words,4
};

/* Fingerprinted Training Grounds critter overlay. The model byte at
 * actor+0x1e5 is 0x77..0x79 for all 47 butterflies and differs for both other
 * ambient groups. Keep 512^2 for those groups, use 0x890000 (~2996^2)
 * for butterfly draw distance only. The player proximity check and
 * authored radius are unchanged. Compact the final visibility-bit write
 * into one masked store, using its six spare instructions to select the
 * draw cutoff before both cached and fresh group evaluations. */
static const rmgxr_cull_patch dk64_swarm_words[] = {
    {0x80026024u,0x3c010001u,0x3c010004u},
    {0x8002602cu,0x254a44fcu,0x10000094u},
    {0x80026030u,0x3421de84u,0x908e01e5u},
    {0x800261a4u,0x3c018003u,0x3c013780u},
    {0x800261a8u,0xc426a044u,0x44813000u},
    {0x80026264u,0x4602303cu,0x908e01e1u},
    {0x80026268u,0x00000000u,0x4602303cu},
    {0x8002626cu,0x45020006u,0x31cefffeu},
    {0x80026270u,0x908e01e1u,0x45030001u},
    {0x80026274u,0x908c01e1u,0x35ce0001u},
    {0x80026278u,0x358d0001u,0x03e00008u},
    {0x8002627cu,0x03e00008u,0xa08e01e1u},
    {0x80026280u,0xa08d01e1u,0x25ceff89u},
    {0x80026284u,0x908e01e1u,0x2dce0003u},
    {0x80026288u,0x31cffffeu,0x11c0ff6au},
    {0x8002628cu,0xa08f01e1u,0x254a44fcu},
    {0x80026290u,0x03e00008u,0x1000ff68u},
    {0x80026294u,0x00000000u,0x3c010089u},
};
static const rmgxr_cull_profile dk64_swarm = {
    "dk64-critter-visibility","USA retail",RMGXR_DK64_US_MD5,
    0x8002601cu,0x27cu/4u,0x5940d7a2u,dk64_swarm_words,
    sizeof(dk64_swarm_words)/sizeof(dk64_swarm_words[0])
};

/* USA Japes and Isles only. Type 3 groups (models 119..121) alone get
 * an extended cutoff of 1024^2 + group radius^2. Both byte reads of the
 * frame counter use the original absolute address folded into their low
 * offsets. The return branch installs 350^2 for every other model.
 * Keep original fade, activity, proximity, and overlay fingerprint. */
static const rmgxr_cull_patch dk64_wild_swarm_words[] = {
    {0x8002602cu,0x254a44fcu,0x10000094u},
    {0x80026030u,0x3421de84u,0x908e01e5u},
    {0x80026034u,0x914f0000u,0x914f44fcu},
    {0x80026104u,0x914f0000u,0x914f44fcu},
    {0x80026264u,0x4602303cu,0x908e01e1u},
    {0x80026268u,0x00000000u,0x4602303cu},
    {0x8002626cu,0x45020006u,0x31cefffeu},
    {0x80026270u,0x908e01e1u,0x45030001u},
    {0x80026274u,0x908c01e1u,0x35ce0001u},
    {0x80026278u,0x358d0001u,0x03e00008u},
    {0x8002627cu,0x03e00008u,0xa08e01e1u},
    {0x80026280u,0xa08d01e1u,0x25ceff89u},
    {0x80026284u,0x908e01e1u,0x2dce0003u},
    {0x80026288u,0x31cffffeu,0x11c0ff6au},
    {0x8002628cu,0xa08f01e1u,0x3421de84u},
    {0x80026290u,0x03e00008u,0x1000ff68u},
    {0x80026294u,0x00000000u,0x3c010010u},
};
static const rmgxr_cull_profile dk64_wild_swarm = {
    "dk64-butterfly-range","USA retail",RMGXR_DK64_US_MD5,
    0x8002601cu,0x27cu/4u,0x5940d7a2u,dk64_wild_swarm_words,
    sizeof(dk64_wild_swarm_words)/sizeof(dk64_wild_swarm_words[0])
};

/* Bat-only range overlay. Use the same single model check on both cached
 * and fresh group evaluations as the butterfly range path. Model 128
 * gets 768^2 + group radius^2. Other models still use 350^2. */
static const rmgxr_cull_patch dk64_bat_range_words[] = {
    {0x8002602cu,0x254a44fcu,0x10000094u},
    {0x80026030u,0x3421de84u,0x908e01e5u},
    {0x80026034u,0x914f0000u,0x914f44fcu},
    {0x80026104u,0x914f0000u,0x914f44fcu},
    {0x80026264u,0x4602303cu,0x908e01e1u},
    {0x80026268u,0x00000000u,0x4602303cu},
    {0x8002626cu,0x45020006u,0x31cefffeu},
    {0x80026270u,0x908e01e1u,0x45030001u},
    {0x80026274u,0x908c01e1u,0x35ce0001u},
    {0x80026278u,0x358d0001u,0x03e00008u},
    {0x8002627cu,0x03e00008u,0xa08e01e1u},
    {0x80026280u,0xa08d01e1u,0x25ceff80u},
    {0x80026284u,0x908e01e1u,0x2dce0001u},
    {0x80026288u,0x31cffffeu,0x11c0ff6au},
    {0x8002628cu,0xa08f01e1u,0x3421de84u},
    {0x80026290u,0x03e00008u,0x1000ff68u},
    {0x80026294u,0x00000000u,0x3c010009u},
};
static const rmgxr_cull_profile dk64_bat_range = {
    "dk64-bat-range","USA retail",RMGXR_DK64_US_MD5,
    0x8002601cu,0x27cu/4u,0x5940d7a2u,dk64_bat_range_words,
    sizeof(dk64_bat_range_words)/sizeof(dk64_bat_range_words[0])
};

/* Display only. 800247f4 builds separate wing matrices from a stack
 * angle. Keep the same eight Gfx pairs and matrix call, folding redundant
 * pointer advances. When model 0x80 is resting, animate just that local
 * angle using the native sine function and game clock. No writes to the
 * actor, target, speed, state, RNG, sound or collision. */
static const rmgxr_cull_patch dk64_wing_words[]={
    {0x80024804u,0xc4a40048u,0x00a08825u}, /* move $s1, $a1 */
    {0x80024808u,0x3c0ed9ffu,0x24900040u}, /* addiu $s0, $a0, 0x40 */
    {0x8002480cu,0x35ceffffu,0x3c08d9ffu}, /* lui $t0, 0xd9ff */
    {0x80024810u,0xe7a4008cu,0x3508ffffu}, /* ori $t0, $t0, 0xffff */
    {0x80024814u,0x24900008u,0xac880000u}, /* sw $t0, ($a0) */
    {0x80024818u,0x240f0400u,0x34080400u}, /* ori $t0, $zero, 0x400 */
    {0x8002481cu,0xac8f0004u,0xac880004u}, /* sw $t0, 4($a0) */
    {0x80024820u,0xac8e0000u,0x3c08fd10u}, /* lui $t0, 0xfd10 */
    {0x80024824u,0x02001825u,0xac880008u}, /* sw $t0, 8($a0) */
    {0x80024828u,0x3c18fd10u,0x8e2801e8u}, /* lw $t0, 0x1e8($s1) */
    {0x8002482cu,0xac780000u,0xac88000cu}, /* sw $t0, 0xc($a0) */
    {0x80024830u,0x8cb901e8u,0x3c09f510u}, /* lui $t1, 0xf510 */
    {0x80024834u,0x26100008u,0xac890010u}, /* sw $t1, 0x10($a0) */
    {0x80024838u,0x02003025u,0x3c080709u}, /* lui $t0, 0x709 */
    {0x8002483cu,0xac790004u,0x35080250u}, /* ori $t0, $t0, 0x250 */
    {0x80024840u,0x26100008u,0xac880014u}, /* sw $t0, 0x14($a0) */
    {0x80024844u,0x3c09f510u,0x3c08e600u}, /* lui $t0, 0xe600 */
    {0x80024848u,0x3c0a0709u,0xac880018u}, /* sw $t0, 0x18($a0) */
    {0x8002484cu,0x354a0250u,0xac80001cu}, /* sw $zero, 0x1c($a0) */
    {0x80024850u,0xacc90000u,0x3c08f300u}, /* lui $t0, 0xf300 */
    {0x80024854u,0x02003825u,0xac880020u}, /* sw $t0, 0x20($a0) */
    {0x80024858u,0x26100008u,0x3c08071fu}, /* lui $t0, 0x71f */
    {0x8002485cu,0xacca0004u,0x3508f100u}, /* ori $t0, $t0, 0xf100 */
    {0x80024860u,0x02004025u,0xac880024u}, /* sw $t0, 0x24($a0) */
    {0x80024864u,0x3c0be600u,0x3c08e700u}, /* lui $t0, 0xe700 */
    {0x80024868u,0xaceb0000u,0xac880028u}, /* sw $t0, 0x28($a0) */
    {0x8002486cu,0x26100008u,0xac80002cu}, /* sw $zero, 0x2c($a0) */
    {0x80024870u,0xace00004u,0x35281000u}, /* ori $t0, $t1, 0x1000 */
    {0x80024874u,0x3c0d071fu,0xac880030u}, /* sw $t0, 0x30($a0) */
    {0x80024878u,0x35adf100u,0x3c080009u}, /* lui $t0, 9 */
    {0x8002487cu,0x02001025u,0x35080250u}, /* ori $t0, $t0, 0x250 */
    {0x80024880u,0x3c0cf300u,0xac880034u}, /* sw $t0, 0x34($a0) */
    {0x80024884u,0xad0c0000u,0x3c08f200u}, /* lui $t0, 0xf200 */
    {0x80024888u,0x26100008u,0xac880038u}, /* sw $t0, 0x38($a0) */
    {0x8002488cu,0xad0d0004u,0x3c080007u}, /* lui $t0, 7 */
    {0x80024890u,0x02001825u,0x3508c03cu}, /* ori $t0, $t0, 0xc03c */
    {0x80024894u,0x3c0ee700u,0xac88003cu}, /* sw $t0, 0x3c($a0) */
    {0x80024898u,0x00a08825u,0x922801e0u}, /* lbu $t0, 0x1e0($s1) */
    {0x8002489cu,0xac4e0000u,0xc6240048u}, /* lwc1 $f4, 0x48($s1) */
    {0x800248a0u,0x26100008u,0x1500000du}, /* bnez $t0, 0x800248d8 */
    {0x800248a4u,0xac400004u,0x962901e4u}, /* lhu $t1, 0x1e4($s1) */
    {0x800248a8u,0x3c180009u,0x2529ff80u}, /* addiu $t1, $t1, -0x80 */
    {0x800248acu,0x3c0ff510u,0x1520000au}, /* bnez $t1, 0x800248d8 */
    {0x800248b0u,0x35ef1000u,0x3c0a8077u}, /* lui $t2, 0x8077 */
    {0x800248b4u,0x37180250u,0x8d4aaf10u}, /* lw $t2, -0x50f0($t2) */
    {0x800248b8u,0x02002825u,0x000a51c0u}, /* sll $t2, $t2, 7 */
    {0x800248bcu,0x3c090007u,0x01512021u}, /* addu $a0, $t2, $s1 */
    {0x800248c0u,0x3529c03cu,0x0c1849e4u}, /* jal 0x80612790 */
    {0x800248c4u,0xac780004u,0x30840fffu}, /* andi $a0, $a0, 0xfff */
    {0x800248c8u,0xac6f0000u,0x3c084220u}, /* lui $t0, 0x4220 */
    {0x800248ccu,0x3c19f200u,0x44883000u}, /* mtc1 $t0, $f6 */
    {0x800248d0u,0xacb90000u,0x46060102u}, /* mul.s $f4, $f0, $f6 */
    {0x800248d4u,0xaca90004u,0x46062100u}, /* add.s $f4, $f4, $f6 */
    {0x800248d8u,0x26100008u,0xe7a4008cu}, /* swc1 $f4, 0x8c($sp) */
};
static const rmgxr_cull_profile dk64_wings={
    "dk64-bat-wings","USA retail",RMGXR_DK64_US_MD5,
    0x800247f4u,0x384u/4u,0x4e4c9999u,dk64_wing_words,
    sizeof(dk64_wing_words)/sizeof(dk64_wing_words[0])
};

static int dk64_inside_bat_code(uint32_t pc)
{
    return (pc>=0x800247f4u && pc<0x80024b78u) ||
           (pc>=0x8002601cu && pc<0x80026298u);
}
/* Butterfly + bat dispatch for maps that use both. As before, models
 * 119..121 select the previous butterfly limits. Model 128 alone uses
 * 768^2. Keep 350^2 for everything else (512^2 in Training Grounds).
 * $v0 is already the group pointer from 0x80026114 up to the alpha store.
 * Fold its two redundant reloads and the unreachable mfc1 into a second
 * model test. Both float conversion exits still restore FCSR and alpha.
 * Cached/fresh paths share a single model test before the group lookup. */
#define DK64_MIXED_WORDS(butterfly) \
    {0x8002602cu,0x254a44fcu,0x10000094u}, /* b 0x80026280 */ \
    {0x80026030u,0x3421de84u,0x908e01e5u}, /* lbu $t6, 0x1e5($a0) */ \
    {0x80026034u,0x914f0000u,0x914f44fcu}, /* lbu $t7, 0x44fc($t2) */ \
    {0x80026104u,0x914f0000u,0x914f44fcu}, /* lbu $t7, 0x44fc($t2) */ \
    {0x800261f4u,0x51600013u,0x51600016u}, /* beql $t3, $zero, 0x80026250 */ \
    {0x80026230u,0x10000007u,0x10000009u}, /* b 0x80026258 */ \
    {0x80026238u,0x10000005u,0x10000007u}, /* b 0x80026258 */ \
    {0x80026240u,0x440b2000u,0x51c0ff7cu}, /* beql $t6, $zero, 0x80026034 */ \
    {0x80026244u,0x00000000u,0x3c010009u}, /* lui $at, 9 */ \
    {0x80026248u,0x0560fffbu,0x1000ff7au}, /* b 0x80026034 */ \
    {0x80026250u,0x8c990058u,0x0560fff9u}, /* bltz $t3, 0x80026238 */ \
    {0x80026254u,0x44d8f800u,0x00000000u}, /* nop  */ \
    {0x80026258u,0xa32b0026u,0x44d8f800u}, /* ctc1 $t8, $31 */ \
    {0x8002625cu,0x8c820058u,0xa04b0026u}, /* sb $t3, 0x26($v0) */ \
    {0x80026264u,0x4602303cu,0x908e01e1u}, /* lbu $t6, 0x1e1($a0) */ \
    {0x80026268u,0x00000000u,0x4602303cu}, /* c.lt.s $f6, $f2 */ \
    {0x8002626cu,0x45020006u,0x31cefffeu}, /* andi $t6, $t6, 0xfffe */ \
    {0x80026270u,0x908e01e1u,0x45030001u}, /* bc1tl 0x80026278 */ \
    {0x80026274u,0x908c01e1u,0x35ce0001u}, /* ori $t6, $t6, 1 */ \
    {0x80026278u,0x358d0001u,0x03e00008u}, /* jr $ra */ \
    {0x8002627cu,0x03e00008u,0xa08e01e1u}, /* sb $t6, 0x1e1($a0) */ \
    {0x80026280u,0xa08d01e1u,0x25ceff89u}, /* addiu $t6, $t6, -0x77 */ \
    {0x80026284u,0x908e01e1u,0x2dcf0003u}, /* sltiu $t7, $t6, 3 */ \
    {0x80026288u,0x31cffffeu,0x55e0ff6au}, /* bnel $t7, $zero, 0x80026034 */ \
    {0x8002628cu,0xa08f01e1u,butterfly}, /* lui $at, 0x10 */ \
    {0x80026290u,0x03e00008u,0x1000ffebu}, /* b 0x80026240 */ \
    {0x80026294u,0x00000000u,0x25cefff7u}, /* addiu $t6, $t6, -9 */
static const rmgxr_cull_patch dk64_wild_mixed_words[]={
    {0x8002624cu,0x00000000u,0x3421de84u},
    DK64_MIXED_WORDS(0x3c010010u)
};
static const rmgxr_cull_patch dk64_training_mixed_words[]={
    {0x80026024u,0x3c010001u,0x3c010004u},
    {0x800261a4u,0x3c018003u,0x3c013780u},
    {0x800261a8u,0xc426a044u,0x44813000u},
    DK64_MIXED_WORDS(0x3c010089u)
};
#undef DK64_MIXED_WORDS
static const rmgxr_cull_profile dk64_wild_mixed={
    "dk64-wild-mixed","USA retail",RMGXR_DK64_US_MD5,
    0x8002601cu,0x27cu/4u,0x5940d7a2u,dk64_wild_mixed_words,
    sizeof(dk64_wild_mixed_words)/sizeof(dk64_wild_mixed_words[0])
};
static const rmgxr_cull_profile dk64_training_mixed={
    "dk64-training-mixed","USA retail",RMGXR_DK64_US_MD5,
    0x8002601cu,0x27cu/4u,0x5940d7a2u,dk64_training_mixed_words,
    sizeof(dk64_training_mixed_words)/sizeof(dk64_training_mixed_words[0])
};

/* A single owner for this shared code window. Restore matching legacy
 * overlays on map changes and state loads before enabling another route.
 * Only the six USA maps with model 128 in ambient type 1 groups qualify. */
static int dk64_bat_map(unsigned m)
{
    return m==7u || m==33u || m==34u || m==56u || m==72u || m==176u;
}
static const rmgxr_cull_profile *dk64_live_swarm(const uint32_t *ram)
{
    const int training=ram[0x26024/4]==0x3c010004u;
    if (training && ram[0x26030/4]==0x34210000u) return &dk64_swarm_legacy;
    if (ram[0x2602c/4]!=0x10000094u) return NULL;
    if (ram[0x26280/4]==0x25ceff80u) return &dk64_bat_range;
    if (ram[0x26294/4]==0x25cefff7u) return training ? &dk64_training_mixed : &dk64_wild_mixed;
    return training ? &dk64_swarm : &dk64_wild_swarm;
}
static int dk64_update_swarm(uint32_t *ram,size_t size,const char *md5,int mode,
    uint32_t pc,uint32_t ra,uint32_t epc,void (*invalidate)(void *,uint32_t,size_t),void *ctx)
{
    const rmgxr_cull_profile *old,*next=NULL;
    unsigned scene,used,cap;
    int show,extended,range,wings,enabled,status=RMGXR_CULL_IDLE;
    if (!ram || size<0x800000u) return RMGXR_CULL_MEMORY_REFUSED;
    if (!md5 || strcmp(md5,RMGXR_DK64_US_MD5)!=0) return RMGXR_CULL_ROM_REFUSED;
    if (dk64_inside_bat_code(pc) || dk64_inside_bat_code(ra) || dk64_inside_bat_code(epc))
        return RMGXR_CULL_IDLE;
    old=dk64_live_swarm(ram);
    scene=ram[0x76a0a8/4];
    cap=scene==176u ? 5048u : 3000u;
    used=ram[0x76a088/4];
    wings=ram[0x24804/4]==0x00a08825u;
    enabled=(mode==DK64_ENABLED || mode==DK64_ADAPTIVE) && dk64_bat_map(scene) &&
        (ram[0x7fbb64/4]&0x1000u) && dk64_buffer_pair(ram,cap);
    show=enabled && ram[0x26c14/4]==0x0c009807u;
    extended=old==&dk64_bat_range || old==&dk64_wild_mixed || old==&dk64_training_mixed;
    range=show && used && used<cap-(extended ? 470u : 910u) &&
        (mode==DK64_ENABLED || used<cap-(extended ? 700u : 1100u));
    if (enabled && scene==176u) next=range ? &dk64_training_mixed : &dk64_swarm;
    else if (enabled && (scene==7u || scene==34u)) next=range ? &dk64_wild_mixed : &dk64_wild_swarm;
    else if (range) next=&dk64_bat_range;
    if (show!=wings || (show && ram[0x248d8/4]!=0xe7a4008cu))
        rmgxr_cull_apply(&dk64_wings,ram,size,md5,show,invalidate,ctx);
    if (old && old!=next) {
        status=rmgxr_cull_apply(old,ram,size,md5,0,invalidate,ctx);
        if (status!=RMGXR_CULL_RESTORED) return status;
    }
    if (!next) return status;
    /* The steady path needs no 159-word fingerprint walk. On every
     * change the write helper still validates the complete original code. */
    if (old==next && ram[0x26294/4]==next->patches[next->patch_count-1].replacement &&
        ram[0x26030/4]==0x908e01e5u) return RMGXR_CULL_ACTIVE;
    return rmgxr_cull_apply(next,ram,size,md5,1,invalidate,ctx);
}



/* The Training Grounds barrels leave the actor list well before their
 * render cutoff. Limit activation to these four stationary spawners.
 * Validate the full doubly linked list before committing. Preserve game
 * ownership, chunk load checks, flags, hitboxes and motion. */
static unsigned dk64_training(uint32_t *ram,int enable)
{
    /* Accept old 850-unit saves as well as native and current values. */
    const uint32_t near2=0x4893b480u, old2=0x49306440u, far2=0x4b095440u; /* 550,850,3000 */
    uint32_t link=ram[0x7fc400/4],prev=0,*fields[4];
    unsigned i,n=0;
    if(ram[0x76a0a8/4]!=176u) return 0;
    for(i=0;link && i<64;++i){
        uint32_t *sp=dk64_view(ram,link,108);
        if(!sp || sp[25]!=prev) return 0;
        prev=link;link=sp[26];
        if((sp[0]>>16)!=118u || sp[23]!=0x80689f80u ||
           sp[24]!=0x80689fecu || (sp[18]>>24)>1 ||
           (sp[21]!=near2 && sp[21]!=old2 && sp[21]!=far2)) continue;
        if(n==4) return 0;
        fields[n++]=sp+21;
    }
    if(link) return 0;
    for(i=0;i<n;++i) {
        uint32_t *sp=fields[i]-21,*actor;
        uint32_t draw;
        *fields[i]=enable?far2:near2;
        /* Activation alone still loses the farthest barrel at 1012.
         * Only touch an owned, live training barrel's draw halfword. This
         * value is outside the constructor's 300..799 boost interval. */
        if ((sp[18]>>24)!=1u) continue;
        actor=dk64_view(ram,sp[17],0x12c);
        if (!actor || actor[0x58/4]!=134u) continue;
        draw=actor[0x128/4];
        if ((draw&0xffffu)==(enable?500u:3000u))
            actor[0x128/4]=(draw&0xffff0000u)|(enable?3000u:500u);
    }
    return enable?n:0;
}


/* Vine meshes and their leaves are emitted by the same live actor. The
 * game recycles that actor when its spawner drops out of range, even if a
 * longer draw distance was set. Only handle the observed type pair on
 * validated maps. Never activate a spawner or touch the swing physics.
 * The game owns allocation, the loaded flag, attachment and movement. */
static unsigned dk64_vines(uint32_t *ram, int mode)
{
    const uint32_t scene=ram[0x76a0a8/4];
    if (scene!=176 && scene!=7) return 0;
    const int training=scene==176;
    const unsigned capacity=training ? 5048u : 3000u;
    const unsigned maxVines=training ? 3u : 17u;
    const unsigned distance=training ? 3000u : 1200u;
    const uint32_t original=0x4893b480u; /* 550 squared */
    const uint32_t extended=training ? 0x4b095440u : 0x49afc800u;
    const unsigned used=ram[0x76a088/4];
    const int valid=mode && dk64_buffer_pair(ram,capacity);
    uint32_t *vines[17], link=ram[0x7fc400/4], prev=0;
    unsigned n=0, i, kept=0;
    for (i=0;link && i<64;++i) {
        uint32_t *sp=dk64_view(ram,link,108);
        if (!sp || sp[25]!=prev) return 0;
        prev=link;
        link=sp[26];
        if ((sp[0]>>16)!=53u || sp[23]!=0x80689f80u || sp[24]!=0x80689fecu ||
            (sp[18]>>24)>1u || (sp[21]!=original && sp[21]!=extended)) continue;
        if (n==maxVines) return 0;
        vines[n++]=sp;
    }
    if (link) return 0;
    for (i=0;i<n;++i) {
        uint32_t *sp=vines[i], *actor;
        const int prior=sp[21]==extended;
        const unsigned stop=training ? (prior ? 4400u : 4000u) :
                                       (prior ? DK64_FIELD_STOP : DK64_FIELD_ADMIT);
        const int keep=valid && (mode==DK64_ENABLED || (used && used<stop));
        if (keep!=prior) sp[21]=keep ? extended : original;
        kept+=keep;
        /* A stale actor address can survive despawn. Verify the active flag,
         * live type and both horizontal anchors. Y oscillates during play. */
        if ((sp[18]>>24)!=1u) continue;
        actor=dk64_view(ram,sp[17],0x12c);
        if (!actor || actor[0x58/4]!=69u ||
            actor[0x7c/4]!=sp[1] || actor[0x84/4]!=sp[3]) continue;
        const uint32_t draw=actor[0x128/4];
        if ((draw&65535u)==(keep ? 500u : distance))
            actor[0x128/4]=(draw&0xffff0000u)|(keep ? distance : 500u);
    }
    return kept;
}

/* DK Isles warp hub. Extending a render node alone does nothing once the
 * game recycles its owner at 550. Keep the one verified pair in range.
 * Never create it, force the active bit, or alter any interaction flags. */
static unsigned dk64_isles_hub(uint32_t *ram,int mode)
{
    const uint32_t original=0x4893b480u, extended=0x49afc800u; /* 550^2, 1200^2 */
    uint32_t *hub=NULL, *actor, prev=0, link=ram[0x7fc400/4];
    unsigned i;
    if (ram[0x76a0a8/4]!=34u) return 0;
    for (i=0;link && i<64u;++i) {
        uint32_t *sp=dk64_view(ram,link,108);
        if (!sp || sp[25]!=prev) return 0;
        prev=link;
        link=sp[26];
        if (sp[0]>>16!=120u) continue;
        if (hub || sp[23]!=0x80689ea4u || sp[24]!=0x80689ee4u ||
            sp[18]>>24>1 || (sp[21]!=original && sp[21]!=extended)) return 0;
        hub=sp;
    }
    if (link || !hub) return 0;
    const unsigned used=ram[0x76a088/4];
    const unsigned stop=hub[21]==extended ? DK64_FIELD_STOP : DK64_FIELD_ADMIT;
    const int keep=mode==DK64_ENABLED || (mode==DK64_ADAPTIVE && used && used<stop);
    if (keep!=(hub[21]==extended)) hub[21]=keep ? extended : original;
    if (hub[18]>>24==1 && (actor=dk64_view(ram,hub[17],0x12c)) &&
        actor[0x58/4]==136u && actor[0x7c/4]==hub[1] && actor[0x84/4]==hub[3]) {
        const uint32_t draw=actor[0x128/4];
        if ((draw&65535u)==(keep ? 350u : 1200u))
            actor[0x128/4]=(draw&0xffff0000u)|(keep ? 1200u : 350u);
    }
    return keep;
}

/* In DK Isles, Zinger (183) and the blue enemy (178) are removed from
 * the active actor list at distance 500, before ordinary draw extensions
 * can help. For an already loaded, suspended model, queue a draw only.
 * Leave the release test, near wake result, flags, AI and collision alone.
 * Suspension also removes this frame's render node. Submit the same
 * predicate once after removal, setting state 6 in the delay slot. Its
 * return value is ignored for this transition. All three callers hold
 * spawner in s0, threshold squared in s1, header in s2. The return delay
 * slot reloads t7 for the original header cleanup at 0x80727ec4.
 * The two predicates share identical native distance math. Reuse the
 * second copy after saving ra; zero ra marks the wake path. Preserve
 * both strict comparisons, original mask/sector tests and return ABI.
 * The extra stack frame exists only around the native render-list call.
 * Never call the live actor update helper here: it also writes ledge data. */
static const rmgxr_cull_patch dk64_sleep_words[]={
    {0x80727ebcu,0xa20e0042u,0x0c1ca001u}, /* jal 0x80728004 */
    {0x80727ec0u,0x8e4f0000u,0xa20e0042u}, /* sb t6, 0x42(s0) */
    {0x8072800cu,0x3c028080u,0x10000030u}, /* b 0x807280d0 */
    {0x80728010u,0x8c42c924u,0x0000f825u}, /* move ra, zero */
    {0x80728014u,0x8c860018u,0x4604803cu}, /* c.lt.s f16, f4 */
    {0x80728018u,0x00803825u,0x8cc80058u}, /* lw t0, 0x58(a2) */
    {0x8072801cu,0xc4480210u,0x4501001du}, /* bc1t 0x80728094 */
    {0x80728020u,0xc4ca007cu,0x2508ff4eu}, /* addiu t0, t0, -0xb2 */
    {0x80728024u,0xc4440218u,0x11000003u}, /* beqz t0, 0x80728034 */
    {0x80728028u,0xc4500214u,0x2508fffbu}, /* addiu t0, t0, -5 */
    {0x8072802cu,0x460a4081u,0x15000024u}, /* bnez t0, 0x807280c0 */
    {0x80728030u,0xc4c60084u,0x00001025u}, /* move v0, zero */
    {0x80728034u,0xc4d20080u,0x8cc90004u}, /* lw t1, 4(a2) */
    {0x80728038u,0x00001825u,0x11200021u}, /* beqz t1, 0x807280c0 */
    {0x8072803cu,0x46062001u,0x8cca0060u}, /* lw t2, 0x60(a2) */
    {0x80728040u,0x46021102u,0x314a0014u}, /* andi t2, t2, 0x14 */
    {0x80728044u,0x46128301u,0x154e001eu}, /* bne t2, t6, 0x807280c0 */
    {0x80728048u,0x44859000u,0x00002025u}, /* move a0, zero */
    {0x8072804cu,0x460c6182u,0x27bdffe0u}, /* addiu sp, sp, -0x20 */
    {0x80728050u,0x46062200u,0x8cc7007cu}, /* lw a3, 0x7c(a2) */
    {0x80728054u,0x46000282u,0x8cc90080u}, /* lw t1, 0x80(a2) */
    {0x80728058u,0x46809120u,0x8cca0084u}, /* lw t2, 0x84(a2) */
    {0x8072805cu,0x46085400u,0x240b03f4u}, /* addiu t3, zero, 0x3f4 */
    {0x80728060u,0x4604803cu,0x240c0001u}, /* addiu t4, zero, 1 */
    {0x80728064u,0x00000000u,0x240dffffu}, /* addiu t5, zero, -1 */
    {0x80728068u,0x45000002u,0xafa90010u}, /* sw t1, 0x10(sp) */
    {0x8072806cu,0x00000000u,0xafaa0014u}, /* sw t2, 0x14(sp) */
    {0x80728070u,0x24030001u,0xafab0018u}, /* sw t3, 0x18(sp) */
    {0x80728074u,0x50600010u,0xafa0001cu}, /* sw zero, 0x1c(sp) */
    {0x80728078u,0x8fbf0014u,0xafac0020u}, /* sw t4, 0x20(sp) */
    {0x8072807cu,0x94c3005cu,0xafad0024u}, /* sw t5, 0x24(sp) */
    {0x80728080u,0x306e0040u,0xafac0028u}, /* sw t4, 0x28(sp) */
    {0x80728084u,0x000e182bu,0x0c18c0f1u}, /* jal 0x806303c4 */
    {0x80728088u,0x5460000bu,0x00002825u}, /* move a1, zero */
    {0x8072808cu,0x8fbf0014u,0x1000000cu}, /* b 0x807280c0 */
    {0x80728090u,0x94e30046u,0x27bd0020u}, /* addiu sp, sp, 0x20 */
    {0x80728094u,0x00002025u,0x94c2005cu}, /* lhu v0, 0x5c(a2) */
    {0x80728098u,0x30780020u,0x94f80046u}, /* lhu t8, 0x46(a3) */
    {0x8072809cu,0x0018182bu,0x30420040u}, /* andi v0, v0, 0x40 */
    {0x807280a0u,0x54600005u,0x33180020u}, /* andi t8, t8, 0x20 */
    {0x807280a4u,0x8fbf0014u,0x00581025u}, /* or v0, v0, t8 */
    {0x807280a8u,0x0c194bc9u,0x14400003u}, /* bnez v0, 0x807280b8 */
    {0x807280acu,0x84e50040u,0x00002025u}, /* move a0, zero */
    {0x807280b0u,0x0002182bu,0x0c194bc9u}, /* jal 0x80652f24 */
    {0x807280b4u,0x8fbf0014u,0x84e50040u}, /* lh a1, 0x40(a3) */
    {0x807280b8u,0x27bd0018u,0x1000002fu}, /* b 0x80728178 */
    {0x807280bcu,0x306200ffu,0x0002182bu}, /* sltu v1, zero, v0 */
    {0x807280c0u,0x03e00008u,0x1000002du}, /* b 0x80728178 */
    {0x807280c4u,0x00000000u,0x00001825u}, /* move v1, zero */
    {0x807280d8u,0x8c860018u,0x8e060018u}, /* lw a2, 0x18(s0) */
    {0x807280dcu,0x00803825u,0x02003825u}, /* move a3, s0 */
    {0x8072810cu,0x44859000u,0x44919000u}, /* mtc1 s1, f18 */
    {0x80728128u,0x00000000u,0x13e0ffbau}, /* beqz ra, 0x80728014 */
    {0x8072812cu,0x45000002u,0x240e0014u}, /* addiu t6, zero, 0x14 */
    {0x80728130u,0x00000000u,0x45030012u}, /* bc1tl 0x8072817c */
    {0x80728138u,0x54600010u,0x00000000u}, /* nop  */
    {0x8072813cu,0x8fbf0014u,0x00000000u}, /* nop  */
    {0x80728188u,0x00000000u,0x8e4f0000u}, /* lw t7, (s2) */
};
static const rmgxr_cull_profile dk64_sleep={
    "dk64-isles-suspended-draw","USA retail",RMGXR_DK64_US_MD5,
    0x80727de0u,0x3acu/4u,0xccd43f54u,
    dk64_sleep_words,sizeof(dk64_sleep_words)/sizeof(dk64_sleep_words[0])
};

static int dk64_in_predicate(uint32_t addr)
{
    return (addr>=0x80727eb0u && addr<0x80727ec8u) ||
           (addr>=0x80728004u && addr<0x8072818cu);
}

/* At a VI boundary do not replace instructions under an interrupted
 * predicate or its return address. Retry at the next safe boundary.
 * The signatures include both callers. Also require the unmodified
 * render-list constructor and native section check call. */
static int dk64_sleep_tick(uint32_t *ram,size_t size,const char *md5,int want,
    uint32_t pc,uint32_t ra,uint32_t epc,
    void (*invalidate)(void *,uint32_t,size_t),void *user)
{
    if (!ram || size<0x800000u) return RMGXR_CULL_MEMORY_REFUSED;
    if (!want && ram[0x727ebc/4]!=dk64_sleep_words[0].replacement)
        return RMGXR_CULL_IDLE;
    if (dk64_in_predicate(pc) || dk64_in_predicate(ra) || dk64_in_predicate(epc))
        return RMGXR_CULL_IDLE;
    return rmgxr_cull_apply(&dk64_sleep,ram,size,md5,want,invalidate,user);
}

/* Retail Isles. The distance byte in a spawner descriptor controls
 * activation AND suspension (80727a04). Extending just the render node
 * shows a frozen actor. Keep only the two validated patrol families awake
 * beyond the *end* of their visible range. No forced actor calls, state
 * transitions or writes to combat, collision, animation or despawn flags.
 * State is recognized in guest memory so loading a state needs no cache. */
static unsigned dk64_patrol_alpha(float d2)
{
    const float near2=1200.f*1200.f, far2=1680.f*1680.f;
    if (!(d2>=0.f && d2<far2)) return 0;
    if (d2<=near2) return 255;
    const float t=(far2-d2)/(far2-near2);
    return (unsigned)(255.f*t*t*(3.f-2.f*t)+0.5f);
}

static int dk64_isles_motion(uint32_t *ram,size_t size,int want)
{
    static const uint32_t desc[2][6]={
        {0x00b2001au,0x01f80000u,0x01000001u,0xaa46050cu,0x0e030602u,0x5e5e2319u},
        {0x00b7001cu,0x02500000u,0x00000000u,0xaa460508u,0x08020a0au,0x5e5e0100u}
    };
    static const unsigned slot[6]={0,1,2,7,8,9};
    uint32_t *header,*table=NULL,*cam,*d;
    unsigned i,j;
    int was;
    float eye[3]={0,0,0};
    if (!ram || size<0x800000u) return 0;
    d=ram+0x75eb80/4;
    was=d[3]==0xaa46140cu;
    for (i=0;i<2;++i)
        for (j=0;j<6;++j)
            if (d[i*30+j]!=desc[i][j]+((was && j==3) ? 15u*256u : 0u)) return 0;

    /* Validate the map's 16 spawners before changing a shared descriptor.
     * On level exit restore both descriptors without touching the old heap. */
    if (ram[0x76a0a8/4]==34u) {
        header=dk64_view(ram,ram[0x755694/4],8);
        if (header && (header[0]>>16)==16u)
            table=dk64_view(ram,header[1],16u*72u);
    }
    if (!table) want=0;
    else for (i=0;i<16;++i) {
        unsigned kind=table[i*18+17]>>24;
        if ((kind==0u)!=(i<3) || (kind==5u)!=(i>=7 && i<10)) want=0;
    }
    cam=dk64_view(ram,ram[0x7fc924/4],0x21c);
    if (!cam) want=0;
    else for (j=0;j<3;++j) {
        eye[j]=dk64_coord(cam+0x210/4+j);
        if (!(eye[j]>-65536.f && eye[j]<65536.f)) want=0;
    }
    if (was!=want) {
        d[3]=want ? 0xaa46140cu : desc[0][3];
        d[33]=want ? 0xaa461408u : desc[1][3];
    }
    if (table) for (i=0;i<6;++i) {
        const uint32_t *sp=table+slot[i]*18;
        unsigned state=(sp[16]>>8)&255u, kind=i<3 ? 0u : 5u;
        uint32_t *a,range,flags;
        float d2=0.f;
        if ((sp[17]>>24)!=kind || (state!=5 && state!=6)) continue;
        a=dk64_view(ram,sp[6],0x12c);
        if (!a || a[0x58/4]!=178u+kind || !dk64_view(ram,a[1],4)) continue;
        flags=a[0x60/4];
        range=a[0x128/4]&65535u;
        /* Native distance alpha (80631390) is normally forced opaque by
         * the world visibility fix. Own only tagged, live render fields.
         * Keep other flag bits, including game-controlled invisibility. */
        if (range!=1699u && (range!=500u || !(flags&0x8000u))) continue;
        if (!want || state!=5 || (flags&0x414u)!=0x14u) {
            if (range==1699u) {
                a[0x60/4]=flags|0x8000u;
                a[0x128/4]=(255u<<16)|500u;
            }
            continue;
        }
        for (j=0;j<3;++j) {
            float x=dk64_coord(a+0x7c/4+j)-eye[j];
            d2+=x*x;
        }
        if (!(d2>=0.f && d2<1.e10f)) continue;
        a[0x60/4]=flags&~0x8000u;
        a[0x128/4]=(dk64_patrol_alpha(d2)<<16)|1699u;
    }
    return want-was;
}

/* Ordinary retail adventure encounters outside the Isles. This is not a
 * global AI distance multiplier. Identify the loaded map by its array of
 * (authored kind, spawn id) pairs. Refuse a partially constructed table,
 * a different overlay, minigames, races, bosses and story copies. */
static int dk64_patrol_layout(unsigned scene,unsigned count,uint32_t layout)
{
    switch (scene) {
    case   4: return count==10u && layout==0xe3d24312u;
    case   7: return count==29u && layout==0x45822cceu;
    case  12: return count== 8u && layout==0x54120e85u;
    case  16: return count==33u && layout==0xf6aebad4u;
    case  17: return count==22u && layout==0x524ab3c6u;
    case  19: return count==10u && layout==0xb83225abu;
    case  20: return count==12u && layout==0x7ebffae9u;
    case  21: return count== 8u && layout==0x45b4186bu;
    case  22: return count==10u && layout==0xa796eea2u;
    case  23: return count== 4u && layout==0xd413d97du;
    case  24: return count== 7u && layout==0x0ea07957u;
    case  26: return count==47u && layout==0xbb1db605u;
    case  30: return count==18u && layout==0xd61417d4u;
    case  38: return count==27u && layout==0x93d54d57u;
    case  43: return count== 6u && layout==0x2d7108aau;
    case  46: return count==10u && layout==0x151fd48au;
    case  47: return count== 5u && layout==0xf7ecbab4u;
    case  48: return count==50u && layout==0xc28dd9b2u;
    case  49: return count== 2u && layout==0xd7349a8au;
    case  51: return count== 1u && layout==0x03e0478cu;
    case  52: return count== 4u && layout==0x6396187du;
    case  57: return count== 1u && layout==0x04a50e8cu;
    case  59: return count== 2u && layout==0xd38dd18au;
    case  61: return count== 1u && layout==0x03e0478cu;
    case  62: return count== 1u && layout==0x03e0478cu;
    case  64: return count== 4u && layout==0x6224a37du;
    case  70: return count== 2u && layout==0xa830208au;
    case  72: return count==25u && layout==0x54ac1db3u;
    case  84: return count== 3u && layout==0x7f6b2cabu;
    case  86: return count== 2u && layout==0xd4bea01du;
    case  87: return count==15u && layout==0xc4b0ea23u;
    case  88: return count== 6u && layout==0x0b96aaaau;
    case  94: return count== 2u && layout==0xd3be9e8au;
    case 108: return count== 3u && layout==0x6a3283abu;
    case 112: return count==12u && layout==0xac13e895u;
    case 113: return count== 6u && layout==0xd36ed5aau;
    case 114: return count==14u && layout==0x512df835u;
    case 151: return count== 5u && layout==0x6cc88ab4u;
    case 163: return count== 3u && layout==0xd9f137abu;
    case 164: return count== 4u && layout==0x0d724505u;
    case 169: return count== 2u && layout==0xed74208au;
    case 175: return count== 3u && layout==0xd7016eabu;
    case 179: return count== 4u && layout==0x117ee967u;
    case 183: return count== 7u && layout==0xfab64e56u;
    case 193: return count== 4u && layout==0xe09e197du;
    default: return 0;
    }
}

/* Signature of all six descriptor words with the native radius restored.
 * Actor IDs are not linear in spawner kind. Only regular 500-unit patrols
 * are eligible. Leave scripted spawns, rewards and companions alone. */
static const unsigned char dk64_kinds[]={0,5,6,9,16,27,28,30,59,83,84,85,86,88,89,99,100,101,102,103,61,62,63,64,65};
enum { DK64_ENC_KINDS=sizeof(dk64_kinds), DK64_KIND_COUNT=DK64_ENC_KINDS-5, DK64_MAX_SPAWNS=50,
       DK64_FIELD_TAG=1697, DK64_STEPS=6 };
typedef struct { unsigned id; uint32_t signature; } dk64_patrol_kind;
static const dk64_patrol_kind dk64_patrol_specs[DK64_ENC_KINDS]={
    /*   0 */ {178u,0x46956453u},
    /*   5 */ {183u,0x30002183u},
    /*   6 */ {182u,0x366bd1e3u},
    /*   9 */ {187u,0xf8818521u},
    /*  16 */ {175u,0x188473b5u},
    /*  27 */ {205u,0x569371ffu},
    /*  28 */ {206u,0xa0bb2183u},
    /*  30 */ {208u,0x7edcb420u},
    /*  59 */ {238u,0xbc56406bu},
    /*  83 */ {261u,0xa55976a3u},
    /*  84 */ {262u,0xce81cdd7u},
    /*  85 */ {267u,0x4fe17cddu},
    /*  86 */ {268u,0x78d1e322u},
    /*  88 */ {270u,0xce9f0f63u},
    /*  89 */ {271u,0xe305dbe0u},
    /*  99 */ {285u,0xe5ea044au},
    /* 100 */ {288u,0x6b50dc91u},
    /* 101 */ {289u,0x344aba86u},
    /* 102 */ {290u,0xf25dfd18u},
    /* 103 */ {291u,0xb24efc1du},
    /* Individual live slots only. Never extend these shared descriptors. */
    /*  61 */ {241u,0x0f42c315u},
    /*  62 */ {242u,0x7bb3c315u},
    /*  63 */ {243u,0x6fe4c315u},
    /*  64 */ {244u,0x51cdc315u},
    /*  65 */ {245u,0x31cec315u},
};
static unsigned dk64_patrol_descriptor(const uint32_t *d,unsigned index)
{
    const unsigned radius=(d[3]>>8)&255u;
    uint32_t hash=2166136261u;
    unsigned j;
    /* The Isles use 20. Other maps use odd bins 9..19 for ownership. */
    if (radius!=5 && (radius<9 || radius>19 || !(radius&1u))) return 0;
    for (j=0;j<6;++j) {
        uint32_t w=j==3 ? (d[j]&0xffff00ffu)|0x500u : d[j];
        hash=(hash^w)*16777619u;
    }
    return hash==dk64_patrol_specs[index].signature ? radius : 0;
}

static uint32_t *dk64_patrol_actor(uint32_t *ram,const uint32_t *sp,unsigned index)
{
    const unsigned state=(sp[16]>>8)&255u;
    uint32_t *a;
    /* Unloaded and respawning slots can alias another live actor. */
    if (state!=5 && state!=6) return NULL;
    a=dk64_view(ram,sp[6],0x12c);
    if (!a || a[22]!=dk64_patrol_specs[index].id || !dk64_view(ram,a[1],4)) return NULL;
    return a;
}
static float dk64_patrol_distance2(const uint32_t *sp,const uint32_t *a,const float *eye)
{
    float x,y,z;
    if (a) {
        x=dk64_coord(a+31); y=dk64_coord(a+32); z=dk64_coord(a+33);
    } else {
        x=(float)(int16_t)(sp[1]>>16); y=(float)(int16_t)sp[1];
        z=(float)(int16_t)(sp[2]>>16);
    }
    x-=eye[0]; y-=eye[1]; z-=eye[2];
    return x*x+y*y+z*z;
}
/* Select one stable radius for the cluster. Count ordinary new actors
 * as well as live/sleeping ones. Camera displacement is charged a margin
 * before admitting a wider band, so small movements need not swap tiers.
 * Normal gameplay inside the original radius never spends an extra slot. */
static unsigned dk64_patrol_radius(const float *d2,unsigned n,unsigned previous,
    unsigned commands,unsigned live,int mode)
{
    unsigned step,i;
    const int adaptive=mode==DK64_ADAPTIVE;
    const unsigned budget=adaptive ? 4u : 6u;
    if (!mode || !commands || live>=44u || commands>=2800u ||
        (adaptive && commands>=(previous ? DK64_FIELD_STOP : DK64_FIELD_ADMIT))) return 0;
    for (step=DK64_STEPS;step>0;--step) {
        const unsigned radius=7u+step*2u;
        const float cutoff=(float)(radius*100u+(previous>=radius ? 0u : 100u));
        unsigned needed=0;
        for (i=0;i<n;++i)
            if (d2[i]>=500.f*500.f && d2[i]<cutoff*cutoff && ++needed>budget) break;
        if (needed<=budget) return radius;
    }
    return 0;
}

/* Called only for verified DK64 US. No persistent guest pointers, no
 * allocation, CPU callbacks, forced spawns, sector changes or extra draws.
 * Native state 7 respawn timer, activation rules and attacks stay intact. */
static unsigned dk64_field_motion(uint32_t *ram,size_t size,int mode)
{
    unsigned char lookup[256]={0}, original[DK64_KIND_COUNT]={0};
    unsigned char present[DK64_KIND_COUNT]={0},blocked[DK64_KIND_COUNT]={0};
    unsigned i,n=0,count=0,prior=0,radius=0,scene,touched=0;
    float eye[3]={0},distances[DK64_MAX_SPAWNS];
    uint32_t *table=NULL,*header,*cam;
    if (!ram || size<0x800000u) return 0;
    scene=ram[0x76a0a8/4];
    for (i=0;i<DK64_KIND_COUNT;++i) {
        unsigned kind=dk64_kinds[i];
        const uint32_t *d=ram+0x75eb80/4+kind*6;
        const unsigned r=(d[3]>>8)&255u;
        if (r!=5 && (r<9 || r>19 || !(r&1))) continue;
        if (r==5 && (!mode || scene==34u)) continue;
        original[i]=(unsigned char)dk64_patrol_descriptor(d,i);
        if (!original[i]) continue;
        if (original[i]>5) prior=original[i];
        lookup[kind]=(unsigned char)(i+1);
    }
    if (!prior && (!mode || scene==34u)) return 0;
    header=dk64_view(ram,ram[0x755694/4],8);
    if (header && (count=header[0]>>16)!=0 && count<=DK64_MAX_SPAWNS)
        table=dk64_view(ram,header[1],72u*count);
    if (table) {
        uint32_t layout=2166136261u;
        for (i=0;i<count;++i) {
            const uint32_t *sp=table+i*18;
            layout=(layout^((sp[0]>>24)*256u+(sp[4]&255u)))*16777619u;
        }
        if (!dk64_patrol_layout(scene,count,layout)) table=NULL;
    }
    cam=dk64_view(ram,ram[0x7fc924/4],0x21c);
    if (!cam || !table || !dk64_buffer_pair(ram,3000u) ||
        ram[0x727a04/4]!=0x9171000eu || ram[0x727e50/4]!=0x0c1ca032u)
        mode=DK64_OFF;
    if (mode) for (i=0;i<3;++i) {
        eye[i]=dk64_coord(cam+0x210/4+i);
        if (!(eye[i]>-65536.f && eye[i]<65536.f)) mode=DK64_OFF;
    }
    if (mode) {
        for (i=0;i<count;++i) {
            const uint32_t *sp=table+i*18;
            unsigned kind=sp[17]>>24,index=lookup[kind],state=(sp[16]>>8)&255u;
            uint32_t *a;
            float d2;
            if (!index) continue;
            --index;
            if (state<2) continue;
            /* A class descriptor is shared. Opt the entire family out if
             * another slot of that class is running a scripted encounter. */
            if ((sp[0]>>24)!=kind || ((sp[4]>>8)&255u)!=2 ||
                (state!=2 && state!=5 && state!=6 && state!=7)) {
                blocked[index]=1; continue;
            }
            if (sp[17]&4u) continue;
            a=dk64_patrol_actor(ram,sp,index);
            if ((state==5 || state==6) && !a) { blocked[index]=1; continue; }
            d2=dk64_patrol_distance2(sp,a,eye);
            if (!(d2>=0.f && d2<1.e10f)) { blocked[index]=1; continue; }
            present[index]=1;
            distances[n++]=d2;
        }
        if (n) radius=dk64_patrol_radius(distances,n,prior,ram[0x76a088/4],
                                          ram[0x7fbb34/4]>>16,mode);
    }
    for (i=0;i<DK64_KIND_COUNT;++i) {
        unsigned value;
        uint32_t *d;
        if (!original[i]) continue;
        value=radius && present[i] && !blocked[i] ? radius : 5u;
        if (value==original[i]) continue;
        d=ram+0x75eb80/4+dk64_kinds[i]*6;
        d[3]=(d[3]&0xffff00ffu)|(value<<8);
    }
    if (!table || (!radius && !prior)) return 0;
    for (i=0;i<count;++i) {
        const uint32_t *sp=table+i*18;
        unsigned kind=sp[17]>>24,index=lookup[kind],flags,draw;
        uint32_t *a;
        float d2;
        if (!index) continue;
        --index;
        a=dk64_patrol_actor(ram,sp,index);
        if (!a) continue;
        flags=a[24]; draw=a[74]&65535u;
        if (draw!=DK64_FIELD_TAG && (draw!=500u || !(flags&0x8000u))) continue;
        if (!radius || !present[index] || blocked[index] || (sp[17]&4u) ||
            ((sp[16]>>8)&255u)!=5 || (flags&0x414u)!=0x14u) {
            if (draw==DK64_FIELD_TAG) {
                a[24]=flags|0x8000u; a[74]=(255u<<16)|500u;
            }
            continue;
        }
        d2=dk64_patrol_distance2(sp,a,eye);
        /* Finish fading before suspension. Preserve full opacity at 500. */
        const float end=radius==19u ? 1680.f : (float)(100u*radius-160u);
        const float scale=1680.f/end;
        a[24]=flags&~0x8000u;

        /* Density tiers can change at a fixed camera distance. Bound the
         * opacity step while the same enemy remains active. */
        unsigned alpha=dk64_patrol_alpha(d2*scale*scale);
        const unsigned last=a[74]>>16;
        if (draw==DK64_FIELD_TAG && last<=255u) {
            if (alpha>last+12u) alpha=last+12u;
            if (last>alpha+12u) alpha=last-12u;
        }
        a[74]=(alpha<<16)|DK64_FIELD_TAG;
        ++touched;
    }
    return touched;
}




/* DK64 US: distance after activation. The normal field pass must never
 * extend a shared descriptor in a challenge or a mixed scripted room.
 * Intercept only the distance operand for an already allocated enemy.
 * Keep the classifier (states 5/6), scripted activation, infinite range
 * bypass, native sector checks, hit/death paths and respawn code intact. */
enum { DK64_ENC_SMALL=765, DK64_ENC_LONG=1021, DK64_ENC_MAX=DK64_MAX_SPAWNS };
static const rmgxr_cull_patch dk64_enc_words[]={
    {0x80727a08u,0x00116080u,0x240c0064u}, /* li t4,100 */
    {0x80727a0cu,0x01916023u,0x022c0019u}, /* multu s1,t4 */
    {0x80727a10u,0x000c60c0u,0x00006012u}, /* mflo t4 (native radius) */
    {0x80727a14u,0x01916021u,0x10a00008u}, /* beqz a1,0x80727a38 (not state 5/6) */
    {0x80727a18u,0x000c6080u,0x8e0d0018u}, /* lw t5,24(s0) */
    {0x80727a1cu,0x018c0019u,0x85ae012cu}, /* lh t6,0x12c(t5) */
    {0x80727a20u,0x00008812u,0xa60e0040u}, /* sh t6,0x40(s0) (native sector) */
    {0x80727a24u,0x10a00004u,0x95af012au}, /* lhu t7,0x12a(t5) */
    {0x80727a28u,0x00000000u,0x35f80100u}, /* ori t8,t7,0x100 */
    {0x80727a2cu,0x8e0d0018u,0x2718fc03u}, /* addiu t8,t8,-1021 */
    {0x80727a30u,0x85ae012cu,0x53000001u}, /* beqzl t8,0x80727a38 */
    {0x80727a34u,0xa60e0040u,0x01e06025u}, /* move t4,t7 (only 765 or 1021) */
    {0x80727a38u,0x5220000bu,0x018c0019u}, /* multu t4,t4 */
    {0x80727a3cu,0x3c117fffu,0x00008812u}, /* mflo s1 */
    {0x80727a40u,0x960f0046u,0x12200008u}, /* beqz s1,0x80727a64 */
    {0x80727a44u,0x3c198080u,0x960f0046u}, /* lhu t7,0x46(s0) */
    {0x80727a4cu,0x57000006u,0x17000005u}, /* bnez t8,0x80727a64 */
    {0x80727a50u,0x3c117fffu,0x3c198080u}, /* lui t9,0x8080 */
};
static const rmgxr_cull_profile dk64_enc_code={
    "dk64-live-enemy-distance","USA retail",RMGXR_DK64_US_MD5,
    0x807279c4u,0xdcu/4u,0x41594a2du,dk64_enc_words,
    sizeof(dk64_enc_words)/sizeof(dk64_enc_words[0])
};

/* Only layouts with supported spawners. In an existing field map use
 * only the five extra types that the shared-descriptor pass skips.
 * Rambi Arena (191) keeps native AI. Extra active targets changed
 * the score in identical recorded input runs. The signature covers all authored kinds and IDs.
 * The actor is independently resolved each frame, including after loads. */
static uint32_t dk64_enc_layout(unsigned scene,unsigned count)
{
    switch (scene) {
    case   3: return !count || count==6u ? 0x324a79f8u : 0u;
    case   6: return !count || count==18u ? 0xb67d8f1au : 0u;
    case   7: return !count || count==29u ? 0x45822cceu : 0u;
    case  13: return !count || count==6u ? 0xa682a01au : 0u;
    case  20: return !count || count==12u ? 0x7ebffae9u : 0u;
    case  24: return !count || count==7u ? 0x0ea07957u : 0u;
    case  26: return !count || count==47u ? 0xbb1db605u : 0u;
    case  30: return !count || count==18u ? 0xd61417d4u : 0u;
    case  33: return !count || count==1u ? 0x046f888cu : 0u;
    case  38: return !count || count==27u ? 0x93d54d57u : 0u;
    case  48: return !count || count==50u ? 0xc28dd9b2u : 0u;
    case  53: return !count || count==4u ? 0x579e217du : 0u;
    case  58: return !count || count==3u ? 0xab92e6abu : 0u;
    case  64: return !count || count==4u ? 0x6224a37du : 0u;
    case  66: return !count || count==12u ? 0x2ae8fbd5u : 0u;
    case  67: return !count || count==7u ? 0xc7618963u : 0u;
    case  68: return !count || count==6u ? 0x4badabc4u : 0u;
    case  69: return !count || count==8u ? 0x1112371eu : 0u;
    case  71: return !count || count==1u ? 0x03e0478cu : 0u;
    case  72: return !count || count==25u ? 0x54ac1db3u : 0u;
    case  73: return !count || count==4u ? 0x5ff71c7du : 0u;
    case  74: return !count || count==4u ? 0xebe2547du : 0u;
    case  78: return !count || count==5u ? 0x7c16dba1u : 0u;
    case  79: return !count || count==6u ? 0xa8a1e7aau : 0u;
    case  85: return !count || count==5u ? 0x598631e8u : 0u;
    case  87: return !count || count==15u ? 0xc4b0ea23u : 0u;
    case  91: return !count || count==6u ? 0x733922aau : 0u;
    case  92: return !count || count==9u ? 0x7a4eb6ccu : 0u;
    case  93: return !count || count==5u ? 0x3d2c2ee8u : 0u;
    case  96: return !count || count==5u ? 0x1aba68a1u : 0u;
    case 104: return !count || count==6u ? 0x4b723eaau : 0u;
    case 105: return !count || count==5u ? 0xdaa8d5e8u : 0u;
    case 107: return !count || count==7u ? 0xc8e36857u : 0u;
    case 112: return !count || count==12u ? 0xac13e895u : 0u;
    case 124: return !count || count==11u ? 0x083a623bu : 0u;
    case 125: return !count || count==13u ? 0xb9add41du : 0u;
    case 131: return !count || count==6u ? 0xa8a1e7aau : 0u;
    case 132: return !count || count==6u ? 0x526ba9aau : 0u;
    case 133: return !count || count==6u ? 0xba27b6aau : 0u;
    case 135: return !count || count==7u ? 0xf8f73057u : 0u;
    case 136: return !count || count==5u ? 0xc043a8e8u : 0u;
    case 137: return !count || count==5u ? 0xc043a8e8u : 0u;
    case 151: return !count || count==5u ? 0x6cc88ab4u : 0u;
    case 155: return !count || count==4u ? 0x7b2e8cc9u : 0u;
    case 156: return !count || count==5u ? 0x791869e8u : 0u;
    case 157: return !count || count==5u ? 0xe41edce8u : 0u;
    case 158: return !count || count==4u ? 0xcb5ec57du : 0u;
    case 159: return !count || count==4u ? 0x683b68f1u : 0u;
    case 160: return !count || count==4u ? 0xc620aff1u : 0u;
    case 161: return !count || count==4u ? 0x0b3ff7ecu : 0u;
    case 162: return !count || count==5u ? 0x4e94a540u : 0u;
    case 164: return !count || count==4u ? 0x0d724505u : 0u;
    case 165: return !count || count==9u ? 0xfae7615fu : 0u;
    case 166: return !count || count==5u ? 0x32937fe8u : 0u;
    case 170: return !count || count==1u ? 0x0411148cu : 0u;
    case 173: return !count || count==2u ? 0x521c3a32u : 0u;
    case 174: return !count || count==1u ? 0x046f888cu : 0u;
    case 175: return !count || count==3u ? 0xd7016eabu : 0u;
    case 183: return !count || count==7u ? 0xfab64e56u : 0u;
    case 193: return !count || count==4u ? 0xe09e197du : 0u;
    case 194: return !count || count==1u ? 0x04143a8cu : 0u;
    case 199: return !count || count==11u ? 0x5343a73bu : 0u;
    case 200: return !count || count==3u ? 0xde7205abu : 0u;
    case 201: return !count || count==5u ? 0x8743c0e8u : 0u;
    case 202: return !count || count==6u ? 0x0ec917aau : 0u;
    case 209: return !count || count==5u ? 0x7916d6e8u : 0u;
    case 211: return !count || count==6u ? 0xa8a1e7aau : 0u;
    case 212: return !count || count==10u ? 0xe278248au : 0u;
    default: return 0;
    }
}

static int dk64_enc_range(unsigned r)
{
    return r==DK64_ENC_SMALL || r==DK64_ENC_LONG;
}

typedef struct { uint32_t *a; float score; } dk64_enc_candidate;
static unsigned dk64_enc_tick(uint32_t *ram,size_t size,int mode,const char *md5,
    uint32_t pc,uint32_t ra,uint32_t epc,
    void (*invalidate)(void *,uint32_t,size_t),void *user)
{
    dk64_enc_candidate pool[DK64_ENC_MAX];
    uint32_t *header,*table=NULL,*cam,layout=0,hash=2166136261u;
    unsigned i,j,count=0,n=0,cap,commands,limit,range,kept=0,live,first;
    int active,status,installed;
    float eye[3]={0};
    if (!ram || size<0x800000u || !invalidate || !md5 || strcmp(md5,RMGXR_DK64_US_MD5)) return 0;
    installed=ram[0x727a08/4]==dk64_enc_words[0].replacement;
    if (!installed && (!mode || !dk64_enc_layout(ram[0x76a0a8/4],0))) return 0;
    header=dk64_view(ram,ram[0x755694/4],8);
    if (header && (count=header[0]>>16)!=0 && count<=DK64_ENC_MAX) {
        layout=dk64_enc_layout(ram[0x76a0a8/4],count);
        if (layout) table=dk64_view(ram,header[1],72u*count);
    }
    if (table) {
        for (i=0;i<count;++i) {
            const uint32_t *sp=table+18*i;
            hash=(hash^((sp[0]>>24)*256u+(sp[4]&255u)))*16777619u;
        }
        if (hash!=layout) table=NULL;
    }
    cap=ram[0x76a058/4]; commands=ram[0x76a088/4]; live=ram[0x7fbb34/4]>>16;
    cam=dk64_view(ram,ram[0x7fc924/4],0x21c);
    active=table && cam && (mode==DK64_ENABLED || mode==DK64_ADAPTIVE) &&
        cap==3000 && dk64_buffer_pair(ram,cap) &&
        ram[0x727e50/4]==0x0c1ca032u && ram[0x727e14/4]==0x0c1ca001u &&
        ram[0x727ebc/4]==dk64_sleep_words[0].original;
    if (active) for (i=0;i<3;++i) {
        eye[i]=dk64_coord(cam+0x210/4+i);
        if (!(eye[i]>-65536.f && eye[i]<65536.f)) active=0;
    }
    /* Do not switch instruction streams under an interrupted update. */
    if (!installed && !active) return 0;
    if (installed!=active && ((pc>=0x807279c4u && pc<0x80727aa0u) ||
        (ra>=0x807279c4u && ra<0x80727aa0u) ||
        (epc>=0x807279c4u && epc<0x80727aa0u))) return 0;
    status=rmgxr_cull_apply(&dk64_enc_code,ram,size,md5,active,invalidate,user);
    if (status<0 || !table) return 0;
    first=dk64_patrol_layout(ram[0x76a0a8/4],count,layout) && ram[0x76a0a8/4]!=112u ? DK64_KIND_COUNT : 0u;
    range=mode==DK64_ADAPTIVE ? DK64_ENC_SMALL : DK64_ENC_LONG;
    limit=mode==DK64_ADAPTIVE ? 2u : 4u;
    if (!active || !commands || commands>=2800 || live>=44) limit=0;
    if (mode==DK64_ADAPTIVE && commands>=DK64_FIELD_STOP) limit=0;
    if (commands>=DK64_FIELD_ADMIT || live>=40) limit=limit>1 ? 1 : limit;
    for (i=0;i<count;++i) {
        const uint32_t *sp=table+18*i;
        unsigned kind=sp[17]>>24,draw,act;
        float d2;
        uint32_t *a;
        if ((sp[0]>>24)!=kind) continue;
        for (j=first;j<DK64_ENC_KINDS && kind!=dk64_kinds[j];++j) {}
        if (j==DK64_ENC_KINDS) continue;
        a=dk64_patrol_actor(ram,sp,j);
        if (!a || !dk64_view(ram,sp[6],0x158)) continue;
        draw=a[74]&65535u;
        if (draw!=500 && !dk64_enc_range(draw)) continue;
        act=a[0x154/4]>>24;
        /* Never make an invisible/removed actor visible. Even among the
         * same kind, an explicit script override or custom range wins.
         * Alpha remains owned by the original game throughout. */
        d2=dk64_patrol_distance2(sp,a,eye);
        if (!limit || (sp[17]&4u) || (a[24]&0x8414u)!=0x8014u ||
            act==0x3bu || act==0x3cu || act==0x40u ||
            !(d2>=320.f*320.f && d2<(range+80.f)*(range+80.f)) ||
            dk64_patrol_descriptor(ram+0x75eb80/4+kind*6,j)!=5u ||
            (mode==DK64_ADAPTIVE && commands>=DK64_FIELD_ADMIT && draw==500)) {
            if (dk64_enc_range(draw)) a[74]=(a[74]&0xffff0000u)|500u;
            continue;
        }
        /* Reserve the nearest slots first. Stickiness bounds swaps in a
         * crowd. The cap includes pre-admission just inside 500 units. */
        if (dk64_enc_range(draw)) d2*=0.78f;
        for (j=n;j && pool[j-1].score>d2;--j) pool[j]=pool[j-1];
        pool[j].score=d2; pool[j].a=a; ++n;
    }
    for (i=0;i<n;++i) {
        uint32_t *a=pool[i].a;
        unsigned value=kept<limit ? range : 500u;
        if (value!=500u) ++kept;
        if ((a[74]&65535u)!=value) a[74]=(a[74]&0xffff0000u)|value;
    }
    return kept;
}


#ifndef RMGXR_DK64_TAG_BARRELS_H
#define RMGXR_DK64_TAG_BARRELS_H
/* DK64 US Adventure. The existing actor render patch raises the normal
 * 350 draw distance to 862, but the game recycles tag barrels at 550.
 * Extend only the squared radius of verified spawners to 850. Leave
 * their sectors, interactions, activation flags and actor data alone.
 *
 * US setup table 9 contains 59 entries of kind 82 on 13 maps. New maps
 * must also match the ordered X/Z anchors of every tag barrel in the
 * live list (reverse setup order). Never retain pointers across VIs. */
static unsigned dk64_tag_barrels(uint32_t *ram, int mode)
{
    const uint32_t original=0x4893b480u, extended=0x49306440u; /* 550^2, 850^2 */
    uint32_t *slots[16], link, prev=0, hash=2166136261u, expected;
    unsigned i,n=0,count,prior=0,used,live;
    int keep;
    switch (ram[0x76a0a8/4]) {
        case   7: count=4;  expected=0xdbdd4e63u; break;
        case  20: count=1;  expected=0xafe136fdu; break;
        case  26: count=8;  expected=0x21d5c756u; break;
        case  30: count=8;  expected=0x5f379245u; break;
        case  38: count=4;  expected=0xdfacd658u; break;
        case  48: count=16; expected=0xb77e6747u; break;
        case  61: count=1;  expected=0xba5d23f5u; break;
        case  64: count=2;  expected=0x9283b8a0u; break;
        case  72: count=8;  expected=0; break; /* Keep existing Caves admission. */
        case  87: count=3;  expected=0xab63818au; break;
        case 151: count=2;  expected=0x5aa8e4d1u; break;
        case 163: count=1;  expected=0x8bba3200u; break;
        case 183: count=1;  expected=0x771f0177u; break;
        default: return 0;
    }
    link=ram[0x7fc400/4];
    for (i=0;link && i<64u;++i) {
        uint32_t *sp=dk64_view(ram,link,108);
        if (!sp || sp[25]!=prev) return 0;
        prev=link;
        link=sp[26];
        if (sp[0]>>16!=82u) continue;
        if (n==count || sp[23]!=0x80689ea4u || sp[24]!=0x80689ee4u ||
            sp[18]>>24>1 || (sp[21]!=original && sp[21]!=extended)) return 0;
        hash=((hash^sp[1])*16777619u^sp[3])*16777619u;
        prior+=sp[21]==extended;
        slots[n++]=sp+21;
    }
    if (link || n!=count || (expected && hash!=expected)) return 0;
    used=ram[0x76a088/4];
    live=ram[0x7fbb34/4]>>16;
    keep=used && used<(prior ? 2750u : 2600u) && live<(prior ? 46u : 42u) &&
         (mode==DK64_ENABLED ||
         (mode==DK64_ADAPTIVE && used<(prior ? DK64_FIELD_STOP : DK64_FIELD_ADMIT))) &&
         dk64_buffer_pair(ram,3000u);
    if (keep ? prior!=n : prior!=0) {
        for (i=0;i<n;++i) *slots[i]=keep ? extended : original;
    }
    return keep ? n : 0;
}
#endif

#endif
