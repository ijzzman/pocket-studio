#ifndef PS_UI_H
#define PS_UI_H
#include "studio.h"
typedef struct {int part,bar,step,base,lane,page,overlay,pitch; unsigned theme,root,scale,chord,octave; bool has_undo; PSProject undo; unsigned buffer_mode,fps_mode,draw_ms,mix_ms,queue_min,queue_empty; bool reset_stats;} PSUI;
extern unsigned char ps_top[400*240*3],ps_bottom[320*240*3];
void ui_init(PSUI*u);
void ui_draw(PSUI*u,PSStudio*s,bool audio_ok,bool is_new);
void ui_tap(PSUI*u,PSStudio*s,int x,int y);
void ui_part(PSUI*u,int i);
#endif
