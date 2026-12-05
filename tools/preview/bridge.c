#include "fixture.h"
static PSStudio studio;
static PSUI ui;
static int16_t pcm[4096*2];
static int generation;
void preview_init(void){ps_init(&studio);ui_init(&ui);ui_part(&ui,1);generation++;}
void preview_draw(int is_new){ui_draw(&ui,&studio,true,is_new!=0);}
static void sync(int play,unsigned rate,unsigned buf){if(play!=studio.playing||rate!=studio.rate||buf!=ui.buffer_mode)generation++;if(ui.reset_stats){ui.draw_ms=ui.mix_ms=ui.queue_empty=0;ui.queue_min=3;ui.reset_stats=false;}}
void preview_tap(int x,int y){int play=studio.playing;unsigned rate=studio.rate,buf=ui.buffer_mode;ui_tap(&ui,&studio,x,y);sync(play,rate,buf);}
void preview_begin(int x,int y){int play=studio.playing;unsigned rate=studio.rate,buf=ui.buffer_mode;ui_touch_begin(&ui,&studio,x,y);sync(play,rate,buf);}
void preview_move(int x,int y){ui_touch_move(&ui,x,y);}
void preview_end(int x,int y){ui_touch_end(&ui,&studio,x,y);}
void preview_cancel(void){ui_touch_cancel(&ui);}
void preview_part(int p){ui_part(&ui,p);}
void preview_theme(unsigned t){if(t<5)ui.theme=t;}
void preview_play(void){if(studio.playing)ps_stop(&studio);else ps_start(&studio);generation++;}
void preview_stop(void){if(studio.playing){ps_stop(&studio);generation++;}}
void preview_config(void){ui.page=3;ui.overlay=0;ui_touch_cancel(&ui);}
unsigned preview_top(void){return (unsigned)(uintptr_t)ps_top;}
unsigned preview_bottom(void){return (unsigned)(uintptr_t)ps_bottom;}
unsigned preview_rate(void){return studio.rate;}
unsigned preview_pcm(int n){if(n<0||n>4096)n=0;ps_render(&studio,pcm,(size_t)n);return (unsigned)(uintptr_t)pcm;}
int preview_playing(void){return studio.playing;}
int preview_theme_id(void){return ui.theme;}
int preview_generation(void){return generation;}
int preview_page(void){return ui.page;}
int preview_active(void){return ui.part;}
int preview_head(int t){return t>=0&&t<8?ps_head(&studio,t):-1;}
int preview_note_count(int t){return t>=0&&t<8?studio.p.track[t].count:0;}
int preview_last(int t){return t>=0&&t<8?studio.p.track[t].last:0;}
int preview_fps(void){return (int[]){15,30,60}[ui.fps_mode];}
unsigned preview_buffer_ms(void){return (unsigned[]){16,32,48}[ui.buffer_mode];}
void preview_fixture(int theme,int test){fixture(&studio,&ui,theme,test);}
