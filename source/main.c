#include <3ds.h>
#include <string.h>
#include "studio.h"
#include "ui.h"
#define BUF_FRAMES 1024
static PSStudio studio;
static PSUI ui;
static ndspWaveBuf waves[2];
static int16_t *audio;
static bool sound;
static void submit(int i){ps_render(&studio,audio+i*BUF_FRAMES*2,BUF_FRAMES);DSP_FlushDataCache(audio+i*BUF_FRAMES*2,BUF_FRAMES*2*sizeof(*audio));ndspChnWaveBufAdd(0,&waves[i]);}
static void restart_audio(void){if(!sound)return;ndspChnWaveBufClear(0);for(int i=0;i<2;i++){memset(&waves[i],0,sizeof waves[i]);waves[i].data_vaddr=audio+i*BUF_FRAMES*2;waves[i].nsamples=BUF_FRAMES;submit(i);}}
static void service_audio(void){if(sound)for(int i=0;i<2;i++)if(waves[i].status==NDSP_WBUF_DONE)submit(i);}
static void present(gfxScreen_t screen,const unsigned char*src,int w){u16 a=0,b=0;u8*dst=gfxGetFramebuffer(screen,GFX_LEFT,&a,&b);if(dst&&a==240&&b==w)memcpy(dst,src,w*240*3);}
int main(void){bool newer=false;APT_CheckNew3DS(&newer);gfxInitDefault();gfxSet3D(false);ps_init(&studio);ui_init(&ui);Result result=ndspInit();if(R_SUCCEEDED(result)){audio=linearAlloc(BUF_FRAMES*2*2*sizeof(*audio));if(audio){sound=true;ndspSetOutputMode(NDSP_OUTPUT_STEREO);ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);ndspChnSetRate(0,PS_RATE);ndspChnSetFormat(0,NDSP_FORMAT_STEREO_PCM16);float mix[12]={1.0f,1.0f};ndspChnSetMix(0,mix);restart_audio();}else ndspExit();}
 while(aptMainLoop()){hidScanInput();u32 down=hidKeysDown();if(down&KEY_START)break;bool was=studio.playing;if(down&KEY_A){if(was)ps_stop(&studio);else ps_start(&studio);}if(down&KEY_L)ui_part(&ui,(ui.part+7)%8);if(down&KEY_R)ui_part(&ui,(ui.part+1)%8);if(down&KEY_TOUCH){touchPosition p;hidTouchRead(&p);ui_tap(&ui,&studio,p.px,p.py);}if(was!=studio.playing)restart_audio();service_audio();if(!sound&&studio.playing){static int16_t dummy[534*2];ps_render(&studio,dummy,533);}ui_draw(&ui,&studio,sound,newer);present(GFX_TOP,ps_top,400);present(GFX_BOTTOM,ps_bottom,320);gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();}
 if(sound){ndspChnWaveBufClear(0);ndspExit();linearFree(audio);}gfxExit();return 0;}
