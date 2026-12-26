#include <ultra64.h>
#include <string.h>
#include "sm64.h"
#include "audio/heap.h"
#include "audio/internal.h"
#include "audio/external.h"
#include "audio/data.h"
s16 gCurrAreaIndex = 1, gCurrLevelNum = 9; s16 gMarioCurrentRoom = 0; struct MarioState gMarioStates[1];
#ifdef HEAP
ALIGNED8 u8 gAudioHeap[HEAP];
#endif
void osWritebackDCacheAll(void) {} void osWritebackDCache(void *a, size_t b) {} void osInvalDCache(void *a, size_t b) {}
s32 osAiSetFrequency(u32 f) { u32 r = 48681812 / f; return 48681812 / r; }
void osCreateMesgQueue(OSMesgQueue *q, OSMesg *b, s32 n) { q->validCount = 0; q->first = 0; q->msgCount = n; q->msg = b; }
s32 osRecvMesg(OSMesgQueue *q, OSMesg *m, s32 f) { return 0; }
s32 osPiStartDma(OSIoMesg *mb, s32 p, s32 d, uintptr_t a, void *v, size_t n, OSMesgQueue *q) { memcpy(v, (void *)a, n); return 0; }
s32 core_mute(u32 bits, f32 *pos) { return 0; }          /* (the core has the real one: here everything is heard) */
