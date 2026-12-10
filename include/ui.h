#ifndef PS_UI_H
#define PS_UI_H
#include "studio.h"
typedef struct {int part,bar,step,base,lane,page,overlay,pitch; unsigned theme,root,scale,chord,octave; unsigned hist_start,hist_pos,hist_count; PSProject history[8]; PSTrack clipboard; unsigned clip_kind,clip_span; int last_paste; unsigned zoom,tool; uint8_t selected[128][8]; bool dragging; int x0,y0,x1,y1; unsigned buffer_mode,fps_mode,draw_ms,mix_ms,queue_min,queue_empty; bool reset_stats; PSRandom random[PS_TRACKS]; uint8_t random_lock[PS_TRACKS],live_amount[PS_TRACKS]; uint32_t random_seed; int random_result;} PSUI;
extern unsigned char ps_top[400*240*3],ps_bottom[320*240*3];
void ui_init(PSUI*u);
void ui_draw(PSUI*u,PSStudio*s,bool audio_ok,bool is_new);
void ui_tap(PSUI*u,PSStudio*s,int x,int y);
void ui_part(PSUI*u,int i);
void ui_touch_begin(PSUI*u,PSStudio*s,int x,int y);
void ui_touch_move(PSUI*u,int x,int y);
void ui_touch_end(PSUI*u,PSStudio*s,int x,int y);
void ui_touch_cancel(PSUI*u);
#endif
