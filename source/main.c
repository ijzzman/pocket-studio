#include <3ds.h>
#include <string.h>
#include "studio.h"
#include "ui.h"

/* Audio is serviced first and after any UI work. No concurrent mutations of
   the sequencer; the NDSP queue provides the decoupling in this test. */
#define QUEUE 3
#define MAX_FRAMES 1536
static PSStudio studio;
static PSUI ui;
static ndspWaveBuf waves[QUEUE];
static int16_t *audio;
static bool sound;
static unsigned frames, next_buffer;

static void reset_stats(void) {
    ui.mix_ms=ui.draw_ms=ui.queue_empty=0;
    ui.queue_min=QUEUE;
    ui.reset_stats=false;
}

static unsigned elapsed_ms(u64 start) {
    u64 now=osGetTime();
    return now>=start?(unsigned)(now-start):0;
}

static void submit(unsigned i) {
    u64 start=osGetTime();
    int16_t *dst=audio+i*MAX_FRAMES*2;
    ps_render(&studio,dst,frames);
    DSP_FlushDataCache(dst,frames*2*sizeof(*dst));
    ndspChnWaveBufAdd(0,&waves[i]);
    if(studio.playing) {
        unsigned ms=elapsed_ms(start);
        if(ms>ui.mix_ms)ui.mix_ms=ms;
    }
}

static void restart_audio(void) {
    if(!sound)return;
    ndspChnWaveBufClear(0);
    ndspChnSetRate(0,(float)studio.rate);
    frames=studio.rate*(unsigned[]){16,32,48}[ui.buffer_mode]/1000;
    next_buffer=0;
    for(unsigned i=0;i<QUEUE;i++) {
        memset(&waves[i],0,sizeof waves[i]);
        waves[i].data_vaddr=audio+i*MAX_FRAMES*2;
        waves[i].nsamples=frames;
        submit(i);
    }
}

static void service_audio(void) {
    if(!sound)return;
    unsigned queued=0;
    for(unsigned i=0;i<QUEUE;i++) {
        unsigned status=waves[i].status;
        queued+=status==NDSP_WBUF_PLAYING||status==NDSP_WBUF_QUEUED;
    }
    if(studio.playing) {
        if(queued<ui.queue_min)ui.queue_min=queued;
        if(!queued)ui.queue_empty++;
    }
    /* Always refill in chronological ring order, even after two buffers finish. */
    for(unsigned n=0;n<QUEUE;n++){
        unsigned i=next_buffer;
        if(waves[i].status!=NDSP_WBUF_DONE&&waves[i].status!=NDSP_WBUF_FREE)break;
        submit(i);
        next_buffer=(i+1)%QUEUE;
    }
}

static void present(gfxScreen_t screen,const unsigned char*src,int w){
    u16 a=0,b=0;u8*dst=gfxGetFramebuffer(screen,GFX_LEFT,&a,&b);
    if(dst&&a==240&&b==w)memcpy(dst,src,w*240*3);
}

int main(void){
    bool newer=false;
    APT_CheckNew3DS(&newer);
    gfxInitDefault();gfxSet3D(false);
    ps_init(&studio);ui_init(&ui);
    Result result=ndspInit();
    if(R_SUCCEEDED(result)){
        audio=linearAlloc(MAX_FRAMES*QUEUE*2*sizeof(*audio));
        if(audio){
            sound=true;ndspSetOutputMode(NDSP_OUTPUT_STEREO);
            ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
            ndspChnSetFormat(0,NDSP_FORMAT_STEREO_PCM16);
            float mix[12]={1.0f,1.0f};ndspChnSetMix(0,mix);
            restart_audio();
        }else ndspExit();
    }
    unsigned tick=0;int touch_x=0,touch_y=0;
    while(aptMainLoop()){
        service_audio();
        hidScanInput();u32 down=hidKeysDown(),held=hidKeysHeld(),up=hidKeysUp();bool gesture_dirty=false;
        if(down&KEY_START)break;
        bool was=studio.playing;
        unsigned old_rate=studio.rate, old_buffer=ui.buffer_mode;
        if(down&KEY_A){if(was)ps_stop(&studio);else ps_start(&studio);}
        if(down&KEY_L)ui_part(&ui,(ui.part+7)%8);
        if(down&KEY_R)ui_part(&ui,(ui.part+1)%8);
        if(down&KEY_SELECT){ui.page=3;ui.overlay=0;ui_touch_cancel(&ui);}
        if(held&KEY_TOUCH){touchPosition p;hidTouchRead(&p);if(down&KEY_TOUCH){touch_x=p.px;touch_y=p.py;ui_touch_begin(&ui,&studio,touch_x,touch_y);}else if(ui.dragging&&(p.px!=touch_x||p.py!=touch_y)){touch_x=p.px;touch_y=p.py;ui_touch_move(&ui,touch_x,touch_y);gesture_dirty=true;}}
        if(up&KEY_TOUCH){gesture_dirty=ui.dragging;ui_touch_end(&ui,&studio,touch_x,touch_y);}
        if(old_rate!=studio.rate||old_buffer!=ui.buffer_mode||ui.reset_stats)reset_stats();
        if(was!=studio.playing||old_rate!=studio.rate||old_buffer!=ui.buffer_mode)restart_audio();
        service_audio();
        if(!sound&&studio.playing){
            static int16_t dummy[534*2];
            ps_render(&studio,dummy,studio.rate/60);
        }
        /* Input remains at VBlank cadence; limit expensive redraws, especially
           while playing. Stopped screens redraw only for edits or diagnostics. */
        unsigned interval=(unsigned[]){4,2,1}[ui.fps_mode];
        bool draw=tick==0||down||gesture_dirty||(studio.playing&&tick%interval==0)||(ui.page==3&&tick%15==0);
        if(draw){
            u64 start=osGetTime();
            ui_draw(&ui,&studio,sound,newer);
            present(GFX_TOP,ps_top,400);present(GFX_BOTTOM,ps_bottom,320);
            gfxFlushBuffers();gfxSwapBuffers();
            unsigned ms=elapsed_ms(start);
            if(ms>ui.draw_ms)ui.draw_ms=ms;
            service_audio();
        }
        gspWaitForVBlank();tick++;
    }
    if(sound){ndspChnWaveBufClear(0);ndspExit();linearFree(audio);}
    gfxExit();return 0;
}
