#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "probe.h"
/* Standalone diagnostic; never opens MIDI, wireless, codec registers or
   Pocket Studio project data. Only one sound service active at a time. */
static int16_t *samples;
static ndspWaveBuf wave;
static int backend,channel=-1;
static bool playing;
static unsigned rate;
static Result status;
static u64 started;
static const char *label="Idle";

static void stop_probe(void){
    if(backend==1){ndspChnWaveBufClear(0);ndspExit();}
    if(backend==2){if(channel>=0){CSND_SetPlayState((u32)channel,0);csndExecCmds(true);}csndExit();}
    backend=0;channel=-1;playing=false;
}
static void start_probe(int kind,unsigned fs){
    stop_probe();
    rate=fs;status=0;
    label=kind==1?"NDSP":"CSND";
    size_t n=probe_frames(rate),bytes=n*sizeof(*samples);
    if(!samples||!probe_fill(samples,PROBE_MAX_RATE*PROBE_SECONDS,rate)){status=-1;return;}
    if(kind==1){
        status=ndspInit();if(R_FAILED(status))return;backend=1;
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);ndspChnReset(0);
        ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
        ndspChnSetRate(0,(float)rate);
        float mix[12]={1.0f,0.0f};ndspChnSetMix(0,mix);
        memset(&wave,0,sizeof wave);wave.data_vaddr=samples;wave.nsamples=(u32)n;
        DSP_FlushDataCache(samples,(u32)bytes);ndspChnWaveBufAdd(0,&wave);
    }else{
        status=csndInit();if(R_FAILED(status))return;backend=2;
        for(int i=0;i<32;i++)if(csndChannels&BIT(i)){channel=i;break;}
        if(channel<0){status=-1;stop_probe();return;}
        status=GSPGPU_FlushDataCache(samples,(u32)bytes);
        if(R_FAILED(status)){stop_probe();return;}
        status=csndPlaySound(channel,SOUND_FORMAT_16BIT|SOUND_ONE_SHOT|SOUND_LINEAR_INTERP,rate,1.0f,-1.0f,samples,samples,(u32)bytes);
        if(R_FAILED(status)||status!=0){stop_probe();return;}
    }
    playing=true;started=osGetTime();
}
int main(void){
    bool newer=false;APT_CheckNew3DS(&newer);
    gfxInitDefault();consoleInit(GFX_TOP,NULL);
    samples=linearAlloc(PROBE_MAX_RATE*PROBE_SECONDS*sizeof(*samples));
    bool redraw=true;
    while(aptMainLoop()){
        hidScanInput();u32 down=hidKeysDown();
        if(down&KEY_START)break;
        if(down&KEY_B){stop_probe();label="Stopped";redraw=true;}
        if(down&KEY_A){start_probe(1,32000);redraw=true;}
        if(down&KEY_L){start_probe(1,32728);redraw=true;}
        if(down&KEY_X){start_probe(2,32000);redraw=true;}
        if(down&KEY_Y){start_probe(2,47605);redraw=true;}
        if(playing&&(osGetTime()-started>=13000||(backend==1&&wave.status==NDSP_WBUF_DONE))){
            stop_probe();label="Finished";redraw=true;
        }
        if(redraw){
            consoleClear();
            printf("POCKET STUDIO / MIDI LINK PROBE\n%s  |  PCM16 / LEFT ONLY\n\n",newer?"New 3DS":"Original 3DS");
            printf("Connect to LINE INPUT, not MIDI IN.\nNo headphones or speakers.\nStart with low physical volume.\n\n");
            printf("A  NDSP 32000 Hz\nL  NDSP 32728 Hz\nX  CSND 32000 Hz\nY  CSND 47605 Hz\nB  Stop   START  Exit\n\n");
            printf("State: %s %s\nRate: %u Hz\nResult: 0x%08lX\n",label,playing?"(12 s test)":"",rate,(unsigned long)(u32)status);
            printf("Buffer: %s\n",samples?"ready":"allocation failed");
            redraw=false;
        }
        gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
    }
    stop_probe();if(samples)linearFree(samples);gfxExit();return 0;
}
