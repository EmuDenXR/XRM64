#ifndef RMGXR_VISIBILITY_POLICY_H
#define RMGXR_VISIBILITY_POLICY_H
/* Common activation policy for independently verified visibility adapters.
 * This grants no ROM/code identity: each adapter must still validate its own
 * game revision, resident code, memory bounds and cache invalidation. */
static int rmgxr_visibility_requested(const char* common,const char* adapter,
    const char* native_camera,const char* direct_eyes)
{
    if(!native_camera||native_camera[0]!='1'||!direct_eyes||direct_eyes[0]!='1')return 0;
    if(common&&common[0]!='1')return 0;
    if(adapter&&adapter[0]!='1')return 0;
    return 1;
}
#endif
