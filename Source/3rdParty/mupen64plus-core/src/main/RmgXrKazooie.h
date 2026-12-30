#ifndef RMGXR_KAZOOIE_H
#define RMGXR_KAZOOIE_H
#include "RmgXrBanjoGroup.h"

#define RMGXR_KAZOOIE_US_MD5 "B29599651A13F681C9923D69354BF4A3"

/* The Rare logo and the band both stage props outside the original camera.
 * Match the loaded map, including fades and repeats, never an elapsed timer
 * or a pending map request. Recordings and live play use other maps. */
enum { BK_OPENING_SONG=0x1e, BK_RARE_LOGO=0x1f };
static unsigned rmgxr_bk_opening_map(const uint32_t *ram,size_t bytes)
{
    if (!ram || bytes<0x3835d8U) return 0;
    const unsigned map=ram[0x3835d4U/4U];
    return map==BK_OPENING_SONG || map==BK_RARE_LOGO ? map : 0;
}

/* Native draws of props in already traversed cubes. The 16 callers of
 * 8024D9B0 are all in the two prop render traversals. Keep their sorting,
 * the special cube and a bounded center distance. The 4,000-unit test
 * could reject a whole cell while its near side was still in range.
 * Allow ~9,715 units and widen the margin from 150 to 2572 per face.
 * This does not change the separate cube query used outside rendering. */
static const rmgxr_cull_patch bk_prop_cube_words[] = {
    {0x8024d9ecU,0x3c018027U,0x3c014cb4U}, /* squared cell distance */
    {0x8024da64U,0xc4287a28U,0x44814000U}, /* mtc1 at,f8 */
    {0x8024daa4U,0x3c018027U,0x3c0145c0U}, /* 6144 = 1000 + 2*2572 */
    {0x8024daa8U,0xc4207a2cU,0x44810000U},
    {0x8024dac0U,0x252aff6aU,0x252af5f4U},
    {0x8024daecU,0x25cfff6aU,0x25cff5f4U},
    {0x8024db20U,0x252aff6aU,0x252af5f4U}
};
static const rmgxr_cull_profile bk_prop_cubes = {
    "bk-prop-cube-margin","USA 1.0",RMGXR_KAZOOIE_US_MD5,
    0x8024d9b0U,0x1a0U/4U,0x130bff41U,bk_prop_cube_words,7
};

/* Widen the radius argument to the model renderer's own frustum
 * test. Other callers of 8024DB50 include particle and actor behavior.
 * Preserve the original scale, fade and far-distance rejection. Two NOPs
 * supply a 3328-unit margin in volatile f16. AT is overwritten at 3394F8.
 * Retain both native branches, the unculled option and the original JAL. */
static const rmgxr_cull_patch bk_model_words[] = {
    /* Small models normally lose their range at 4000. Skip that one
     * reduction only with the new 9216 draw limit. Keep the final range
     * check, including for actors with their own maximum. t8=80380000
     * on this path. t9 and t0 are volatile, and f8 still holds the scale. */
    {0x80339488U,0U,0x3c194610U},
    {0x80339490U,0x3c018038U,0x8f083708U},
    {0x80339494U,0xc428370cU,0xc708370cU},
    {0x803394acU,0x3c018038U,0x13280006U},
    {0x803394d4U,0x00000000U,0x3c014550U}, /* lui at,0x4550 */
    {0x803394dcU,0x00000000U,0x44818000U}, /* mtc1 at,f16 */
    {0x80339508U,0x27a400e0U,0x46103180U}, /* add.s f6,f6,f16 */
    {0x80339514U,0x00000000U,0x27a400e0U}  /* a0=sp+0xe0 in call delay */
};
static const rmgxr_cull_profile bk_model_margin = {
    "bk-model-frustum-margin","USA 1.0",RMGXR_KAZOOIE_US_MD5,
    0x80339464U,0xecU/4U,0xd27114f9U,bk_model_words,8
};

/* Prop traversal also shortens the X/Z loops by heading before testing
 * individual cubes. Keep the map clamps and sort, extend
 * the four-cell radius to ten and omit the nine heading shortcuts. */
static const rmgxr_cull_patch bk_traversal_words[] = {
    {0x80302dd0U,0xafac0044U,0U},
    {0x80302e1cU,0xafad0038U,0U},
    {0x80302e9cU,0xafa3004cU,0U},
    {0x80302eccU,0xafb90040U,0U},
    {0x80302f14U,0xafa90044U,0U},
    {0x80302f50U,0xafaa0038U,0U},
    {0x80302fc8U,0xafa3004cU,0U},
    {0x80302fd8U,0xafad0040U,0U},
    {0x80302fecU,0xafad0040U,0U},
    {0x8030300cU,0x2458fffcU,0x2458fff6U},
    {0x80303014U,0x29e10005U,0x29e1000bU},
    {0x8030301cU,0x244a0004U,0x244a000aU},
    {0x8030302cU,0x29210005U,0x2921000bU}
};
static const rmgxr_cull_profile bk_prop_traversal = {
    "bk-prop-traversal","USA 1.0",RMGXR_KAZOOIE_US_MD5,
    0x80302d1cU,0x32cU/4U,0xd3dd090dU,bk_traversal_words,13
};

/* Only propModelList_drawModel. A later start of the existing
 * 500-unit fade keeps static models visible near the old cell cutoff.
 * Do not change global model limits or actor activation radii. */
static const rmgxr_cull_patch bk_static_range_words[] = {
    {0x8030a2f0U,0x3c018037U,0x3c014610U}, /* 3700 -> 9216 */
    {0x8030a2fcU,0xc42c7730U,0x44816000U}
};
static const rmgxr_cull_profile bk_static_range = {
    "bk-static-range","USA 1.0",RMGXR_KAZOOIE_US_MD5,
    0x8030a2d0U,0x80U/4U,0xcbe4a8c7U,bk_static_range_words,2
};

/* __marker_draw: the normal model draw distance for markers such as
 * Quarries. Leave their update distance, scripted state, scale and
 * existing fade alone. */
static const rmgxr_cull_patch bk_marker_range_words[] = {
    {0x8032d224U,0x3c018038U,0x3c014610U}, /* 3700 -> 9216 */
    {0x8032d230U,0xc42c8ea0U,0x44816000U}
};
static const rmgxr_cull_profile bk_marker_range = {
    "bk-marker-range","USA 1.0",RMGXR_KAZOOIE_US_MD5,
    0x8032d190U,0x1a0U/4U,0xe58a7d03U,bk_marker_range_words,2
};

/* This sprite renderer is shared. Compare the saved caller at sp+0x14
 * with the return address of propModelList_drawSprite. Only this caller
 * gets 9216 instead of 3000. Keep the camera-facing and size tests and
 * the original threshold for actors. t0..t2 are dead across these slots.
 * The lh occupies the branch delay slot. Delay the independent a1 addiu
 * until after the texture dimensions have been converted. */
static const rmgxr_cull_patch bk_static_sprite_words[] = {
    {0x803441ccU,0U,0x8fa80014U}, /* lw t0,0x14(sp) */
    {0x803441d4U,0U,0x3c098031U},
    {0x803441e4U,0U,0x2529a410U}, /* t1 = 8030a410 */
    {0x803441ecU,0U,0x8c2a9084U}, /* original threshold bits */
    {0x80344240U,0x3c018038U,0x15090002U}, /* bne t0,t1,8034424c */
    {0x80344244U,0x24a51ec0U,0x844f0008U},
    {0x80344248U,0x844f0008U,0x3c0a4610U},
    {0x80344264U,0U,0x24a51ec0U},
    {0x80344288U,0xc4249084U,0x448a2000U} /* mtc1 t2,f4 */
};
static const rmgxr_cull_profile bk_static_sprites = {
    "bk-static-sprites","USA 1.0",RMGXR_KAZOOIE_US_MD5,
    0x80344138U,0x2ecU/4U,0x5f3559a9U,bk_static_sprite_words,9
};

/* Bounded tiers use the same verified guest windows. Adjust
 * spatial bins, cell padding, and per-model limits together. Never
 * change actor updates or the gameplay collision query. */
static const rmgxr_cull_profile *const bk_draw_windows[]={
    &bk_prop_cubes,&bk_model_margin,&bk_static_range,&bk_static_sprites,&bk_marker_range,&bk_prop_traversal
};
static void bk_tier_words(const rmgxr_cull_profile *base,rmgxr_cull_patch *p,int mode)
{
    int light=mode==3 || mode==5;
    memcpy(p,base->patches,sizeof(*p)*base->patch_count);
    if (mode!=2 && mode!=4 && !light) return;
    switch(base->window_address){
        case 0x8024d9b0U:
            /* 11585 or 5793 units. 1000 + 2 * (3596 or 1204). */
            p[0].replacement=light?0x3c014d00U:0x3c014c00U;
            p[2].replacement=light?0x3c014600U:0x3c014555U;
            p[4].replacement=p[6].replacement=light?0x252af1f4U:0x252afb4cU;
            p[5].replacement=light?0x25cff1f4U:0x25cffb4cU;
            break;
        case 0x80339464U:
            p[0].replacement=light?0x3c194630U:mode==4?0x3c194598U:0x3c194590U;
            p[4].replacement=light?0x3c014590U:0x3c0144c8U;
            /* Keep the traversal grid unchanged. A wider frustum margin
             * for already visited models costs less than another cube ring. */
            if (mode==5) p[4].replacement=0x3c0145a0U; /* 5120 */
            if (mode==4) p[4].replacement=0x3c0144e0U; /* 1792 */
            break;
        case 0x8030a2d0U:case 0x8032d190U:
            p[0].replacement=light?0x3c014630U:mode==4?0x3c014598U:0x3c014590U;
            break;
        case 0x80344138U:p[6].replacement=light?0x3c0a4630U:mode==4?0x3c0a4598U:0x3c0a4590U;break;
        case 0x80302d1cU:
            p[9].replacement=light?0x2458fff4U:0x2458fffaU;
            p[10].replacement=light?0x29e1000dU:0x29e10007U;
            p[11].replacement=light?0x244a000cU:0x244a0006U;
            p[12].replacement=light?0x2921000dU:0x29210007U;
            break;
    }
}

/* Optional fixes can be present in saved RDRAM. Interpret only the
 * exact older margins at their original sites, subject to the full
 * original window signature before restoring any words. */
static int bk_restore_prior(const rmgxr_cull_profile *profile,
    uint32_t *ram,size_t bytes,const char *md5,
    void (*invalidate)(void *,uint32_t,size_t),void *opaque)
{
    rmgxr_cull_patch words[13];
    rmgxr_cull_profile prev;
    size_t i;
    if(!ram || profile->patch_count>13)return RMGXR_CULL_IDLE;
    for(i=0;i<profile->patch_count;++i){
        const size_t index=(profile->patches[i].address-0x80000000U)/4;
        uint32_t word;
        if(index>=bytes/4)return RMGXR_CULL_MEMORY_REFUSED;
        word=ram[index];
        if(word==profile->patches[i].original || word==profile->patches[i].replacement)continue;
        prev=*profile;
        /* Switch only from a fully recognized tier. This also handles
         * loading a state captured on another map while the fix is off. */
        {
            size_t j;
            for(j=0;j<sizeof(bk_draw_windows)/sizeof(bk_draw_windows[0]);++j){
                int tier;
                const rmgxr_cull_profile *base=bk_draw_windows[j];
                if(base->window_address!=profile->window_address || base->patch_count!=profile->patch_count)continue;
                prev.patches=words;
                for(tier=1;tier<=5;tier++){
                    bk_tier_words(base,words,tier);
                    if(words[i].replacement==word && banjo_window_ready(&prev,ram,bytes)==RMGXR_CULL_ACTIVE)
                        return rmgxr_cull_apply(&prev,ram,bytes,md5,0,invalidate,opaque);
                }
                break;
            }
        }
        memcpy(words,profile->patches,sizeof(words[0])*profile->patch_count);
        prev.patches=words;
        switch(profile->window_address){
        case 0x8024d9b0U:{
            int early;
            if(bytes<0x24daa8U)return RMGXR_CULL_MEMORY_REFUSED;
            if(word==0x3c014c20U || word==0x3c014584U ||
               word==0x252af9b4U || word==0x25cff9b4U){
                words[0].replacement=0x3c014c20U;
                words[2].replacement=0x3c014584U;
                words[4].replacement=words[6].replacement=0x252af9b4U;
                words[5].replacement=0x25cff9b4U;
                break;
            }
            early=ram[0x24daa4U/4]==0x3c014502U;
            words[0].replacement=0x3c014bb0U;
            words[2].replacement=early?0x3c014502U:0x3c014555U;
            words[4].replacement=words[6].replacement=early?0x252afde4U:0x252afb4cU;
            words[5].replacement=early?0x25cffde4U:0x25cffb4cU;
            break;
        }
        case 0x80339464U:
            words[0].replacement=0x3c1945c0U;
            words[4].replacement=word==0x3c0143c0U ? word :
                (word==0x3c0144c8U ? word : 0x3c014510U);
            break;
        case 0x80302d1cU:
            words[9].replacement=0x2458fffaU;
            words[10].replacement=0x29e10007U;
            words[11].replacement=0x244a0006U;
            words[12].replacement=0x29210007U;
            break;
        case 0x8030a2d0U:words[0].replacement=word==0x3c0145c0U?word:0x3c014584U;break;
        case 0x8032d190U:words[0].replacement=word==0x3c0145c0U?word:0x3c01457aU;break;
        case 0x80344138U:words[6].replacement=word==0x3c0a45c0U?word:0x3c0a456aU;break;
        default:return RMGXR_CULL_IDLE;
        }
        return rmgxr_cull_apply(&prev,ram,bytes,md5,0,invalidate,opaque);
    }
    return RMGXR_CULL_IDLE;
}

static int rmgxr_kazooie_tick(uint32_t *ram,size_t bytes,const char *md5,int enabled,
    void (*invalidate)(void *,uint32_t,size_t),void *opaque)
{
    enum { count=sizeof(bk_draw_windows)/sizeof(bk_draw_windows[0]) };
    rmgxr_cull_profile variants[count];
    rmgxr_cull_patch words[count][13];
    const rmgxr_cull_profile *list[count];
    size_t i;
    int restored=0,result;
    if(!md5 || strcmp(md5,RMGXR_KAZOOIE_US_MD5))
        return enabled?RMGXR_CULL_ROM_REFUSED:RMGXR_CULL_IDLE;
    /* The visited bitset has 91 words, indexed by absolute cube number. */
    if(ram && bytes>=0x381fccU && ram[0x381fc8U/4]>91U*32U)enabled=0;
    for(i=0;i<sizeof(list)/sizeof(list[0]);++i){
        list[i]=bk_draw_windows[i];
        if(enabled>=2 && enabled<=5){
            if(list[i]->patch_count>13)return RMGXR_CULL_DESCRIPTOR_REFUSED;
            variants[i]=*list[i];
            bk_tier_words(list[i],words[i],enabled);
            variants[i].patches=words[i];
            list[i]=variants+i;
        }
        if(bk_restore_prior(list[i],ram,bytes,md5,invalidate,opaque)==RMGXR_CULL_RESTORED)restored=1;
    }
    result=banjo_apply_group(list,sizeof(list)/sizeof(list[0]),ram,bytes,md5,enabled,invalidate,opaque);
    return result==RMGXR_CULL_IDLE && restored?RMGXR_CULL_RESTORED:result;
}
#endif
