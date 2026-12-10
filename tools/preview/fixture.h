#pragma once
#include "ui.h"
#define PREVIEW_CASES 11
static void fixture(PSStudio*s,PSUI*u,int theme,int test){
 ps_init(s);ui_init(u);ui_part(u,test==5?0:1);u->theme=(unsigned)theme;
 if(test<5)u->page=test;
 else if(test==5)u->page=0;
 else if(test<=8){u->page=5;u->zoom=(unsigned)(1<<(test-6));}
 else{u->page=0;u->overlay=test==9?2:3;}
 ui_draw(u,s,true,false);
}
