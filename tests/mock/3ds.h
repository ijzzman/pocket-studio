/* Deliberately fake hardware API for host adapter tests. NOT a libctru SDK. */
#ifndef PS_MOCK_3DS_H
#define PS_MOCK_3DS_H
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef int32_t Result;
#define R_SUCCEEDED(x) ((x)>=0)
#define R_FAILED(x) ((x)<0)
typedef enum {GFX_TOP,GFX_BOTTOM} gfxScreen_t;
#define GFX_LEFT 0
#define NDSP_OUTPUT_STEREO 0
#define NDSP_INTERP_LINEAR 0
#define NDSP_FORMAT_STEREO_PCM16 0
#define NDSP_WBUF_FREE 0
#define NDSP_WBUF_QUEUED 1
#define NDSP_WBUF_PLAYING 2
#define NDSP_WBUF_DONE 3
typedef struct {const void *data_vaddr;u32 nsamples;u8 status;} ndspWaveBuf;
typedef struct {int16_t dx,dy;} circlePosition;
typedef struct {u16 px,py;} touchPosition;
typedef enum {MICU_SAMPLE_RATE_32730,MICU_SAMPLE_RATE_16360,MICU_SAMPLE_RATE_10910} MICU_SampleRate;
#define MICU_ENCODING_PCM16_SIGNED 3
typedef enum {APTHOOK_ONSUSPEND,APTHOOK_ONSLEEP,APTHOOK_ONRESTORE,APTHOOK_ONWAKEUP} APT_HookType;
typedef struct {int stub;} aptHookCookie;
#define KEY_A (1u<<0)
#define KEY_B (1u<<1)
#define KEY_X (1u<<2)
#define KEY_Y (1u<<3)
#define KEY_START (1u<<4)
#define KEY_SELECT (1u<<5)
#define KEY_L (1u<<6)
#define KEY_UP (1u<<7)
#define KEY_DOWN (1u<<8)
#define KEY_LEFT (1u<<9)
#define KEY_RIGHT (1u<<10)
#define KEY_TOUCH (1u<<11)
static u64 mock_clock;
static u32 mock_offset;static u8 mock_gain=48;
static unsigned char mock_top[400*240*3],mock_bottom[320*240*3];
static inline u64 osGetTime(void){return mock_clock;}
static inline void gfxInitDefault(void){}
static inline void gfxSet3D(bool b){(void)b;}
static inline void gfxExit(void){}
static inline void gfxFlushBuffers(void){}
static inline void gfxSwapBuffers(void){}
static inline u8 *gfxGetFramebuffer(gfxScreen_t s,int eye,u16 *a,u16 *b){(void)eye;if(a)*a=240;if(b)*b=s==GFX_TOP?400:320;return s==GFX_TOP?mock_top:mock_bottom;}
static inline void gspWaitForVBlank(void){mock_clock+=17;}
static inline Result APT_CheckNew3DS(bool *b){*b=false;return 0;}
static inline bool aptMainLoop(void){return false;}
static inline void aptHook(aptHookCookie *c,void(*fn)(APT_HookType,void*),void *a){(void)c;(void)fn;(void)a;}
static inline void aptUnhook(aptHookCookie *c){(void)c;}
static inline Result ndspInit(void){return 0;}
static inline void ndspExit(void){}
static inline void *linearAlloc(size_t n){return malloc(n);}
static inline void linearFree(void *p){free(p);}
static inline void DSP_FlushDataCache(const void *p,u32 n){(void)p;(void)n;}
static inline void ndspSetOutputMode(int x){(void)x;}
static inline void ndspChnReset(int x){(void)x;}
static inline void ndspChnSetRate(int x,float y){(void)x;(void)y;}
static inline void ndspChnSetInterp(int x,int y){(void)x;(void)y;}
static inline void ndspChnSetFormat(int x,int y){(void)x;(void)y;}
static inline void ndspChnSetMix(int x,float *y){(void)x;(void)y;}
static inline void ndspChnWaveBufClear(int x){(void)x;}
static inline void ndspChnWaveBufAdd(int x,ndspWaveBuf *p){(void)x;p->status=NDSP_WBUF_QUEUED;}
static inline Result micInit(u8 *p,u32 n){(void)p;(void)n;return 0;}
static inline void micExit(void){}
static inline u32 micGetSampleDataSize(void){return 508;}
static inline u32 micGetLastSampleOffset(void){return mock_offset;}
static inline Result MICU_StartSampling(int a,MICU_SampleRate b,u32 c,u32 d,bool e){(void)a;(void)b;(void)c;(void)d;(void)e;mock_offset=0;return 0;}
static inline Result MICU_StopSampling(void){return 0;}
static inline Result MICU_GetGain(u8 *g){*g=mock_gain;return 0;}
static inline Result MICU_SetGain(u8 g){mock_gain=g;return 0;}
static inline void hidScanInput(void){}
static inline u32 hidKeysDown(void){return 0;}
static inline u32 hidKeysHeld(void){return 0;}
static inline u32 hidKeysUp(void){return 0;}
static inline void hidCircleRead(circlePosition *c){c->dx=c->dy=0;}
static inline void hidTouchRead(touchPosition *t){t->px=t->py=0;}
#endif
