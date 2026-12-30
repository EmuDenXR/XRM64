#ifndef RMGXR_TOOIE_H
#define RMGXR_TOOIE_H
#include "RmgXrBanjoGroup.h"

/* Banjo-Tooie US 1.0. Set only the arguments to the clipping-plane
 * normal rotations. The aspect setter rebuilds the sides at +0xf8.
 * The FOV setter rebuilds both +0x104 and +0xf8 and can otherwise undo
 * the side margin. Keep the rendered camera, projection, near/far,
 * and object update radii unchanged. Both angular limits
 * remain strictly inside the front hemisphere, even in cutscenes. */
#define RMGXR_TOOIE_US_MD5 "40E98FAA24AC3EBE1D25CB5E5DDF49E4"
static const rmgxr_cull_patch rmgxr_tooie_planes[] = {
    {0x800ca1fcU, 0x44068000U, 0x3c0642a8U}, /* horizontal 84 deg */
    {0x800ca248U, 0x8fa60024U, 0x3c06429cU}, /* vertical 78 deg */
    {0x800ca28cU, 0x44064000U, 0x3c0642a8U}  /* horizontal 84 deg */
};
static const rmgxr_cull_profile rmgxr_tooie_camera = {
    "tooie-camera-planes", "US 1.0", RMGXR_TOOIE_US_MD5,
    0x800ca1b0U, 62, 0xc7913468U, rmgxr_tooie_planes, 3
};

/* Tooie's 3800-entry list already has a safety budget. Tooie
 * can miss game frames well before that point. Reduce the extra area
 * under sustained load, then wait for spare room. Ignore audio samples.
 * The gap between the thresholds avoids toggling when the list shrinks
 * as a result of decreasing the margin. */
typedef struct { unsigned compact, streak, heavy, settle, scene, tripped; } rmgxr_tooie_load;
static int rmgxr_tooie_range(rmgxr_tooie_load *load, unsigned used)
{
    if (used) {
        /* Shed only extra draw distance on dense views. Avoid switching
         * back until the reduced workload stays below a lower threshold. */
        if(load->heavy){
            if(used>=1350U)load->settle=0;
            else if(++load->settle>=36U)load->heavy=load->settle=0;
            return load->heavy?3:2;
        }
        if(load->compact && used>=2000U){
            if(++load->settle>=6U){
                load->heavy=1;
                load->settle=load->streak=0;
                return 3;
            }
        }else load->settle=0;
        int change=load->compact ? used<720U : used>=1380U;
        if (!change) load->streak=0;
        else if (++load->streak >= (load->compact ? 36U : 6U)) {
            load->compact=!load->compact;
            load->streak=0;
        }
    }
    return load->heavy ? 3 : load->compact ? 2 : 1;
}
/* Switching directly from the wide range to stock culling can remove
 * most of the terrain when looking away from the original camera. Shed
 * distance before the 2660-command guard instead of waiting up to 12 VIs.
 * If a list does trip the guard, retry only the dense tier in that room.
 * Never interpret a short audio-only gap as a room change or a trip. */
static int rmgxr_tooie_adaptive(rmgxr_tooie_load *load, unsigned scene,
                                unsigned used, int allowed)
{
    if (scene && scene!=load->scene) {
        load->scene=scene;
        load->tripped=0;
    }
    if (used>=2660U) load->tripped=1;
    if (used>=2300U || load->tripped) {
        load->heavy=load->compact=1;
        load->settle=load->streak=0;
    }
    return allowed ? rmgxr_tooie_range(load,used) : 0;
}
/* Keep side scenery in the compact tier. Restore old save states
 * through the same full-window verifier before selecting either tier. */
static const rmgxr_cull_patch rmgxr_tooie_compact_planes[] = {
    {0x800ca1fcU, 0x44068000U, 0x3c064280U}, /* 64 deg */
    {0x800ca248U, 0x8fa60024U, 0x3c064280U}, /* 64 deg */
    {0x800ca28cU, 0x44064000U, 0x3c064280U}
};
static const rmgxr_cull_patch rmgxr_tooie_old_planes[] = {
    {0x800ca1fcU, 0x44068000U, 0x3c064258U}, /* 54 deg */
    {0x800ca248U, 0x8fa60024U, 0x3c064234U}, /* 45 deg */
    {0x800ca28cU, 0x44064000U, 0x3c064258U}
};
static int rmgxr_tooie_select(const rmgxr_cull_profile *normal,
    uint32_t *ram, size_t bytes, const char *md5, int mode,
    void (*invalidate)(void *,uint32_t,size_t),void *opaque)
{
    rmgxr_cull_profile compact=*normal;
    const int wantCompact=mode==2 || mode==3 || mode==5;
    int hasCompact=0, legacy=RMGXR_CULL_IDLE, result;
    size_t i;
    compact.patches=rmgxr_tooie_compact_planes;
    if (ram && bytes>=0xca290U) {
        for (i=0;i<compact.patch_count;++i) {
            const rmgxr_cull_patch *word=compact.patches+i;
            const uint32_t value=ram[(word->address-0x80000000U)/4];
            if (value==word->replacement) hasCompact=1;
            if (value==rmgxr_tooie_old_planes[i].replacement) {
                rmgxr_cull_profile old=*normal;
                old.patches=rmgxr_tooie_old_planes;
                legacy=rmgxr_cull_apply(&old,ram,bytes,md5,0,invalidate,opaque);
                if (legacy<0) return legacy;
                break;
            }
        }
    }
    /* Restore the previously active set only after verifying the entire
     * function. No guest instructions execute between these two calls. */
    if (mode && hasCompact!=wantCompact) {
        result=rmgxr_cull_apply(hasCompact?&compact:normal,ram,bytes,md5,0,invalidate,opaque);
        if (result<0) return result;
    }
    result=rmgxr_cull_apply((mode?wantCompact:hasCompact)?&compact:normal,
        ram,bytes,md5,mode!=0,invalidate,opaque);
    return result==RMGXR_CULL_IDLE && legacy==RMGXR_CULL_RESTORED ? legacy : result;
}

/* A state from the first test may still carry the single side patch.
 * Undo it only after authenticating its complete original window. */
static const rmgxr_cull_patch rmgxr_tooie_sides[] = {
    {0x800ca1dcU, 0x3c013f00U, 0x3c013f20U}
};
static const rmgxr_cull_profile rmgxr_tooie_horizontal = {
    "tooie-horizontal", "US 1.0", RMGXR_TOOIE_US_MD5,
    0x800ca1b0U, 26, 0xe850bfe0U, rmgxr_tooie_sides, 1
};
/* US 1.0. Float box rejection in the render path. The four callers
 * (BCA7C, E3D28, E3DA0, E3E6C) feed display-list draw decisions.
 * Keep the normal-sign tests at zero. Only the two final plane-distance
 * comparisons get padding. AT is unused across the corner selection.
 * Reuse f14 after its Z component has been consumed. Advance t0 once
 * per iteration in the old compare bubble, before any branch. */
static const rmgxr_cull_patch rmgxr_tooie_box_words[] = {
    {0x800caa48U,0U,0x3c014618U}, /* 9728 */
    {0x800caaacU,0x25080020U,0x44817000U},
    {0x800caab8U,0x460a903eU,0x460a703eU},
    {0x800caabcU,0U,0x25080020U},
    {0x800cab44U,0x460a903eU,0x460a703eU}
};
static const rmgxr_cull_profile rmgxr_tooie_boxes = {
    "tooie-geometry-margin","US 1.0",RMGXR_TOOIE_US_MD5,
    0x800caa24U,0x14cU/4U,0x3878f801U,rmgxr_tooie_box_words,5
};

/* Exact previous render signature for save-state rollback. */
static const rmgxr_cull_patch rmgxr_tooie_model_old_words[] = {
    {0x800de6a8U,0x3c198013U,0x3c084548U},
    {0x800de6b8U,0x00000000U,0x8fa900dcU},
    {0x800de6ccU,0x8f39c828U,0x8c39c828U},
    {0x800de6d0U,0x24090001U,0x0128402bU},
    {0x800de6d4U,0x3c018013U,0x24090001U},
    {0x800de6e0U,0x46127102U,0x15000007U},
    {0x800de6e4U,0x27a400e0U,0x46127102U},
    {0x800de6e8U,0x44052000U,0x27a400e0U},
    {0x800de6f0U,0x00000000U,0x44052000U}
};
static const rmgxr_cull_profile rmgxr_tooie_model_old = {
    "tooie-model-near","US 1.0",RMGXR_TOOIE_US_MD5,
    0x800de68cU,39,0x02d0ccfdU,rmgxr_tooie_model_old_words,9
};


/* Preserve the retail far rejection at DE6AC. Only the side-plane
 * test is relaxed. Compare the signed bits of model Y - camera Y
 * (sp+F0) against +1600. An elevated model gets one extra exponent
 * bit on the 3456 near radius. The distance at sp+DC is nonnegative.
 * The normal path keeps the original sphere arguments and the result
 * of both paths is stored via v0. No actor state or time-step edits. */
static const rmgxr_cull_patch rmgxr_tooie_model_words[] = {
    {0x800de6a0U,0xc7ae00d4U,0x8fa800f0U}, /* lw $t0, 0xf0($sp) */
    {0x800de6a8U,0x3c198013U,0x3c0944c8U}, /* lui $t1, 0x44c8 */
    {0x800de6b8U,0x00000000U,0x0128402aU}, /* slt $t0, $t1, $t0 */
    {0x800de6ccU,0x8f39c828U,0x8c39c828U}, /* lw $t9, -0x37d8($at) */
    {0x800de6d0U,0x24090001U,0x8fa900dcU}, /* lw $t1, 0xdc($sp) */
    {0x800de6d4U,0x3c018013U,0x3c0a4558U}, /* lui $t2, 0x4558 */
    {0x800de6d8U,0x13200009U,0x1320000bU}, /* beqz $t9, 0x800de708 */
    {0x800de6dcU,0xc7b20104U,0x24020001U}, /* addiu $v0, $zero, 1 */
    {0x800de6e0U,0x46127102U,0x000845c0U}, /* sll $t0, $t0, 0x17 */
    {0x800de6e4U,0x27a400e0U,0x01485021U}, /* addu $t2, $t2, $t0 */
    {0x800de6e8U,0x44052000U,0x012a502bU}, /* sltu $t2, $t1, $t2 */
    {0x800de6ecU,0x0c038fa3U,0x15400006U}, /* bnez $t2, 0x800de708 */
    {0x800de6f0U,0x00000000U,0xc7b20104U}, /* lwc1 $f18, 0x104($sp) */
    {0x800de6f4U,0x3c018013U,0xc7ae00d4U}, /* lwc1 $f14, 0xd4($sp) */
    {0x800de6f8U,0x10000002U,0x46127102U}, /* mul.s $f4, $f14, $f18 */
    {0x800de6fcU,0xac22c940U,0x27a400e0U}, /* addiu $a0, $sp, 0xe0 */
    {0x800de700U,0xac29c940U,0x0c038fa3U}, /* jal 0x800e3e8c */
    {0x800de704U,0x3c0a8013U,0x44052000U}, /* mfc1 $a1, $f4 */
    {0x800de708U,0x8d4ac940U,0x3c018013U}, /* lui $at, 0x8013 */
    {0x800de70cU,0x3c028013U,0xac22c940U}, /* sw $v0, -0x36c0($at) */
    {0x800de710U,0x15400005U,0x14400005U}, /* bnez $v0, 0x800de728 */
    {0x800de714U,0x00000000U,0x3c028013U}, /* lui $v0, 0x8013 */
};
static const rmgxr_cull_profile rmgxr_tooie_model = {
    "tooie-model-near","US 1.0",RMGXR_TOOIE_US_MD5,
    0x800de68cU,39,0x02d0ccfdU,rmgxr_tooie_model_words,22
};

/* Skip the dominant-axis heading cut only. The scaled
 * neighborhood and each cell's distance and box tests remain. */
static const rmgxr_cull_patch rmgxr_tooie_traversal_words[] = {
    {0x800d31acU,0x1440002dU,0x1000002dU}
};
static const rmgxr_cull_profile rmgxr_tooie_traversal = {
    "tooie-cell-heading","US 1.0",RMGXR_TOOIE_US_MD5,
    0x800d3104U,0x39cU/4U,0xafbf5610U,rmgxr_tooie_traversal_words,1
};

/* The render scale getter is called only by the draw traversal, cell
 * distance, model draw and sprite draw. Keep its dynamic camera scale
 * and multiply by 3/2, 39/32 or 9/8 under sustained load. Inline the accessor
 * (camera+0x164), using volatile f2 and the return delay slot. No change
 * to the projection, actor update distances or the shared accessor. */
static const rmgxr_cull_patch rmgxr_tooie_range_words[] = {
    {0x800e42c0U,0x27bdffe8U,0x3c013fc0U},
    {0x800e42c4U,0xafbf0014U,0x44811000U},
    {0x800e42ccU,0x0c0329baU,0U},
    {0x800e42d4U,0x8fbf0014U,0xc4800164U},
    {0x800e42d8U,0x27bd0018U,0U},
    {0x800e42e0U,0U,0x46001002U}
};
static const rmgxr_cull_profile rmgxr_tooie_distance = {
    "tooie-draw-range","US 1.0",RMGXR_TOOIE_US_MD5,
    0x800e42c0U,9,0x8adee4f0U,rmgxr_tooie_range_words,6
};

/* The 4992-unit box margin and the old 19/16 scale can be in saves.
 * Only the first instruction varies between the recognized versions.
 * Revert that family through its complete signature before switching.
 * No guest code runs between validation, restoration and application. */
static int rmgxr_tooie_revert_variant(const rmgxr_cull_profile *profile,
    uint32_t *ram, size_t bytes, const char *md5, uint32_t first,
    void (*invalidate)(void *,uint32_t,size_t),void *opaque)
{
    rmgxr_cull_patch old[6];
    rmgxr_cull_profile prior=*profile;
    size_t i=(profile->patches[0].address-0x80000000U)/4U;
    if(!ram || i>=bytes/4 || ram[i]!=first || first==profile->patches[0].replacement)
        return RMGXR_CULL_IDLE;
    if(profile->patch_count>sizeof(old)/sizeof(old[0]))return RMGXR_CULL_DESCRIPTOR_REFUSED;
    memcpy(old,profile->patches,profile->patch_count*sizeof(*old));
    old[0].replacement=first;
    prior.patches=old;
    return rmgxr_cull_apply(&prior,ram,bytes,md5,0,invalidate,opaque);
}

/* In the dense fixed tier, leave the game's distance getter intact.
 * Keep the terrain, traversal, model and wide-plane fixes. The range
 * is last so the same verified group can roll back on any failure. */
static int rmgxr_tooie_draw(const rmgxr_cull_profile *const *draw, size_t count,
    uint32_t *ram, size_t bytes, const char *md5, int mode,
    void (*invalidate)(void *, uint32_t, size_t), void *opaque)
{
    if (mode==6 && count) {
        const rmgxr_cull_profile *range=draw[count-1];
        const int ready=banjo_window_ready(range,ram,bytes);
        if (ready<=0 || rmgxr_cull_apply(range,ram,bytes,md5,0,invalidate,opaque)<0) {
            banjo_apply_group(draw,count,ram,bytes,md5,0,invalidate,opaque);
            return ready<=0 ? ready : RMGXR_CULL_SIGNATURE_REFUSED;
        }
        --count;
    }
    return banjo_apply_group(draw,count,ram,bytes,md5,mode!=0,invalidate,opaque);
}

static int rmgxr_tooie_tick(uint32_t *ram, size_t bytes, const char *md5, int enabled,
    void (*invalidate)(void *, uint32_t, size_t), void *opaque)
{
    int legacy=RMGXR_CULL_IDLE;
    rmgxr_cull_profile range=rmgxr_tooie_distance;
    rmgxr_cull_patch compact[sizeof(rmgxr_tooie_range_words)/sizeof(rmgxr_tooie_range_words[0])];
    const rmgxr_cull_profile *const draw[]={
        &rmgxr_tooie_boxes,&rmgxr_tooie_traversal,&rmgxr_tooie_model,&range
    };
    const size_t count=sizeof(draw)/sizeof(draw[0]);
    int result,extra;
    if (ram && bytes>=0xca1e0U && ram[0xca1dcU/4]==rmgxr_tooie_sides[0].replacement) {
        legacy=rmgxr_cull_apply(&rmgxr_tooie_horizontal,ram,bytes,md5,0,invalidate,opaque);
        if (legacy<0) return legacy;
    }
    if (ram && bytes>=0xde6acU && ram[0xde6a8U/4]==0x3c084548U) {
        legacy=rmgxr_cull_apply(&rmgxr_tooie_model_old,ram,bytes,md5,0,invalidate,opaque);
        if (legacy<0) return legacy;
    }
    if(enabled>=2 && enabled!=6){
        memcpy(compact,rmgxr_tooie_range_words,sizeof(compact));
        /* Fixed wide angles with 11/8 range avoid a known 3/2
         * guard trip in the first outdoor scene. */
        /* A light compact view can afford one extra sixteenth of
         * distance without switching back to the wide camera planes. */
        compact[0].replacement=enabled==5?0x3c013fa4U:enabled==4?0x3c013fb0U:enabled==3?0x3c013f90U:0x3c013f9cU;
        range.patches=compact;
    }
    if(ram && bytes>=0xe42c4U){
        uint32_t factor=ram[0xe42c0U/4];
        if(factor==0x3c013fa4U || factor==0x3c013fb0U || factor==0x3c013f90U || factor==0x3c013f98U || factor==0x3c013f9cU || factor==0x3c013fc0U){
            result=rmgxr_tooie_revert_variant(&range,ram,bytes,md5,factor,invalidate,opaque);
            if(result==RMGXR_CULL_RESTORED)legacy=result;
        }
    }
    result=rmgxr_tooie_revert_variant(&rmgxr_tooie_boxes,ram,bytes,md5,
        0x3c01459cU,invalidate,opaque);
    if(result==RMGXR_CULL_RESTORED)legacy=result;
    extra=rmgxr_tooie_draw(draw,count,ram,bytes,md5,enabled,invalidate,opaque);
    result=rmgxr_tooie_select(&rmgxr_tooie_camera,ram,bytes,md5,extra>0?enabled:0,invalidate,opaque);
    if(enabled && result<=0 && extra>0)
        banjo_apply_group(draw,count,ram,bytes,md5,0,invalidate,opaque);
    if(extra<0)return extra;
    if(result<0)return result;
    if(extra==RMGXR_CULL_APPLIED && result==RMGXR_CULL_ACTIVE)return extra;
    if(extra==RMGXR_CULL_RESTORED)return extra;
    return result==RMGXR_CULL_IDLE && legacy==RMGXR_CULL_RESTORED ? legacy : result;
}
#endif
