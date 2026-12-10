#ifndef RMGXR_PAPER_GENERAL_H
#define RMGXR_PAPER_GENERAL_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void rmgxr_paper_general_begin(const char *md5);
int rmgxr_paper_general_selected(void);
int rmgxr_paper_general_state_blocked(const char *md5);
int rmgxr_paper_general_dma(uint32_t*,size_t,uint32_t,uint32_t,uint32_t,const char*,int,void(*)(void*,uint32_t,size_t),void*);
int rmgxr_paper_general_restore(uint32_t*,size_t,const char*,int,void(*)(void*,uint32_t,size_t),void*);
void rmgxr_paper_general_tick(uint32_t*,size_t,const char*,void(*)(void*,uint32_t,size_t),void*,void(*)(const char*));
#ifdef __cplusplus
}
#endif
#endif
