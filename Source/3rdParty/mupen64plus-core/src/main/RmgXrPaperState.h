#ifndef RMGXR_PAPER_STATE_H
#define RMGXR_PAPER_STATE_H
#include <stdint.h>
#include <stddef.h>
/* Native M64+SAVE v2 offsets, relative to the body after its 44-byte header.
 * Checked against the actual serializer by the compiled state-path fixture. */
#define RMGXR_PAPER_STATE_RAM 0x190U
#define RMGXR_PAPER_STATE_RA 0x10022E4U
#define RMGXR_PAPER_STATE_PC 0x1002B04U
#define RMGXR_PAPER_STATE_META 32U
int rmgxr_paper_general_seed_rom(const unsigned char*,size_t);
void rmgxr_paper_state_job_done(void);
int rmgxr_paper_state_ready(const uint32_t*,size_t,const char*,uint32_t,uint32_t);
int rmgxr_paper_state_snapshot(uint32_t*,size_t,const char*,unsigned char*);
int rmgxr_paper_state_preload(unsigned char*,size_t,const char*,const unsigned char*,unsigned*);
void rmgxr_paper_state_loaded(const char*,unsigned,void(*)(void*,uint32_t,size_t),void*);
void rmgxr_paper_state_boundary(uint32_t*,size_t,const char*,uint32_t,uint32_t,void(*)(void*,uint32_t,size_t),void*,void(*)(const char*));
const char* rmgxr_paper_state_reason(int);
#endif
