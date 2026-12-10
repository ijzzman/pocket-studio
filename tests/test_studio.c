#include "studio.h"
#include "ui.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static PSStudio s;
static PSUI u;
static int16_t out[1024*2];
static void run(size_t n){while(n){size_t k=n>1024?1024:n;ps_render(&s,out,k);n-=k;}}
static int active_voices(int track){int n=0;for(int i=0;i<PS_VOICES;i++)n+=s.voice[i].active&&s.voice[i].track==track&&s.voice[i].remain>0;return n;}
static int peak(void){int p=0;for(int i=0;i<2048;i++)if(abs(out[i])>p)p=abs(out[i]);return p;}
static void ppm(const char *path,const unsigned char *src,int w){FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d 240\n255\n",w);for(int y=0;y<240;y++)for(int x=0;x<w;x++){const unsigned char*p=src+(x*240+239-y)*3;fputc(p[2],f);fputc(p[1],f);fputc(p[0],f);}fclose(f);}
int main(void){ps_init(&s);ui_init(&u);assert(s.p.track[0].count==56);assert(s.p.track[2].count==24);assert(!ps_has_events(&s.p.track[7]));ps_start(&s);run(1);assert(ps_head(&s,0)==0&&ps_head(&s,4)==-1);s.p.track[0].last=8;s.p.track[1].last=12;ps_reset_part(&s,0);ps_reset_part(&s,1);run(4000*8+1);assert(ps_head(&s,0)==0&&ps_head(&s,1)==8);assert(s.p.track[0].count==56);ps_add(&s.p.track[4],0,60,1);run(1);assert(ps_head(&s,4)==0);ps_clear(&s.p.track[4],0,64,-1);run(1);assert(ps_head(&s,4)==-1);puts("PASS: independent loops, retained notes, empty part activation");
 ps_soundcheck(&s);ps_start(&s);ps_render(&s,out,1024);int p1=peak();run(8000-1024);ps_render(&s,out,1024);int p2=peak();assert(p1>0&&p2>p1*12/10);run(16000-9024);run(1);int v=s.clock[1].last_voice;assert(v>=0);uint32_t prev=s.voice[v].inc;run(24000-16001);run(1);assert(s.clock[1].last_voice==v&&s.voice[v].glide>0&&s.voice[v].inc>prev);run(2720);assert(s.voice[v].inc==s.inc[55]);run(32000-24001-2720);run(100);assert(active_voices(1)==3);run(52000-32100);run(1);assert(active_voices(1)==2);puts("PASS: accent amplitude, continuous glide, three-note chord, two-note overlap");
 ps_stop(&s);run(1024);assert(peak()==0);assert(ps_step_samples(&s,1,0)==4000);s.p.track[1].div=1;assert(ps_step_samples(&s,1,0)==8000);s.p.track[1].div=3;s.p.track[1].swing=60;assert(ps_step_samples(&s,1,0)==4800&&ps_step_samples(&s,1,1)==3200);s.p.track[1].swing=50;s.p.track[1].direction=1;ps_start(&s);run(1);assert(ps_head(&s,1)==15);s.p.track[1].direction=2;ps_reset_part(&s,1);run(4000*16+1);assert(ps_head(&s,1)==14);puts("PASS: division, swing, reverse, ping-pong and silence");
 ps_demo(&s);ui_init(&u);ui_tap(&u,&s,60,35);assert(u.part==1);ui_tap(&u,&s,280,58);assert(u.overlay);ui_tap(&u,&s,175,119);assert(s.p.track[1].last==8);ui_tap(&u,&s,254,199);assert(!u.overlay);ui_tap(&u,&s,80,224);assert(u.page==1);ui_tap(&u,&s,68,94);assert(u.step==2);ui_tap(&u,&s,68,133);assert(s.p.track[1].steps[2].accent);ui_tap(&u,&s,68,155);assert(s.p.track[1].steps[2].slide);ui_tap(&u,&s,10,198);assert(ps_find(&s.p.track[1],2,48)>=0);ui_tap(&u,&s,48,12);assert(ps_find(&s.p.track[1],2,48)<0);ui_tap(&u,&s,10,224);assert(u.page==0);ui_draw(&u,&s,true,true);ppm("top.ppm",ps_top,400);ppm("bottom.ppm",ps_bottom,320);ui_tap(&u,&s,235,224);ui_draw(&u,&s,true,true);ppm("timing.ppm",ps_bottom,320);ui_tap(&u,&s,12,35);ui_tap(&u,&s,12,224);ui_draw(&u,&s,true,true);ppm("drums.ppm",ps_bottom,320);puts("PASS: touch hit regions, LAST popup, XOX, accent, slide, note edit, undo and native framebuffer rendering");
 /* Clock and pitch remain consistent at each selectable sample rate. */
 for(unsigned i=0;i<3;i++){unsigned rate=(unsigned[]){16000,24000,32000}[i];ps_set_rate(&s,rate);ps_soundcheck(&s);assert(s.rate==rate);assert(ps_step_samples(&s,1,0)==rate/8);double hz=(double)s.inc[69]*rate/4294967296.0;assert(hz>439.999&&hz<440.001);ps_start(&s);run(rate/8+1);assert(ps_head(&s,1)==1);}
 ui_tap(&u,&s,300,224);assert(u.page==3);ui_tap(&u,&s,90,85);assert(s.rate==16000&&!s.playing);ui_tap(&u,&s,250,114);assert(u.buffer_mode==2);ui_tap(&u,&s,90,140);assert(u.fps_mode==0);ui_tap(&u,&s,60,190);assert(u.reset_stats);ui_draw(&u,&s,true,false);ppm("config.ppm",ps_bottom,320);ui_tap(&u,&s,10,224);assert(u.page==0);puts("PASS: sample-rate pitch and clock, performance settings and navigation");
 ps_demo(&s);ui_init(&u);ps_start(&s);run(1);static PSProject saved;saved=s.p;PSClock clocks[8];memcpy(clocks,s.clock,sizeof clocks);
 for(unsigned theme=0;theme<5;theme++){ui_tap(&u,&s,290,224);ui_tap(&u,&s,20+63*theme,60);assert(u.theme==theme&&s.playing);assert(!memcmp(&saved,&s.p,sizeof saved));assert(!memcmp(clocks,s.clock,sizeof clocks));
 for(int page=0;page<5;page++){u.page=page;u.part=page==0?0:2;ui_draw(&u,&s,true,false);if(theme==2){for(size_t j=0;j<sizeof ps_top;j+=3)assert(ps_top[j]==ps_top[j+1]&&ps_top[j]==ps_top[j+2]);for(size_t j=0;j<sizeof ps_bottom;j+=3)assert(ps_bottom[j]==ps_bottom[j+1]&&ps_bottom[j]==ps_bottom[j+2]);}if(page==4){char path[48];snprintf(path,sizeof path,"keys-theme-%u.ppm",theme);ppm(path,ps_bottom,320);}}
 u.page=0;u.overlay=1;ui_draw(&u,&s,true,false);if(theme==2)for(size_t j=0;j<sizeof ps_bottom;j+=3)assert(ps_bottom[j]==ps_bottom[j+1]&&ps_bottom[j]==ps_bottom[j+2]);u.overlay=0;}
 puts("PASS: all five native themes, strict monochrome framebuffers, playback and project preservation");
 ps_stop(&s);ui_init(&u);ui_part(&u,4);ui_tap(&u,&s,180,224);assert(u.page==4);ui_tap(&u,&s,30,100);assert(ps_find(&s.p.track[4],0,48)>=0);ui_tap(&u,&s,30,100);assert(ps_find(&s.p.track[4],0,48)<0);ui_tap(&u,&s,180,61);ui_tap(&u,&s,180,61);assert(u.chord==2);ui_tap(&u,&s,30,100);assert(ps_find(&s.p.track[4],0,48)>=0&&ps_find(&s.p.track[4],0,51)>=0&&ps_find(&s.p.track[4],0,55)>=0);ui_tap(&u,&s,305,61);assert(u.step==1);puts("PASS: native large keyboard pads, scale/chord step entry and navigation");
 /* Exact native pixel spacing: context [47,61), header [64,75),
    grid [76,202), modifiers [204,216). */
 ps_demo(&s);ui_init(&u);ui_part(&u,4);u.page=0;
 static PSProject spacing_saved;spacing_saved=s.p;
 for(unsigned theme=0;theme<5;theme++){
   u.theme=theme;ui_draw(&u,&s,true,false);
   for(int y=61;y<64;y++)for(int x=0;x<320;x++){
     const unsigned char *p=ps_bottom+(x*240+239-y)*3;
     const unsigned char *bg=ps_bottom+(0*240+239-y)*3;
     assert(!memcmp(p,bg,3));
   }
   for(int y=75;y<76;y++)for(int x=0;x<320;x++){
     const unsigned char *p=ps_bottom+(x*240+239-y)*3;
     assert(!memcmp(p,ps_bottom+(239-y)*3,3));
   }
   for(int y=202;y<204;y++)for(int x=0;x<320;x++){
     assert(!memcmp(ps_bottom+(x*240+239-y)*3,ps_bottom+(239-y)*3,3));
   }
 }
 ui_tap(&u,&s,20,45);assert(u.part==4);
 ui_tap(&u,&s,285,62);assert(!u.overlay);
 ui_tap(&u,&s,285,67);assert(u.step==14);assert(!memcmp(&spacing_saved,&s.p,sizeof spacing_saved));
 ui_tap(&u,&s,280,54);assert(u.overlay);ui_tap(&u,&s,254,199);assert(!u.overlay);
 for(int r=0;r<12;r++){int y=76+r*126/12;ui_tap(&u,&s,35,y);assert(u.pitch==59-r&&ps_find(&s.p.track[4],0,59-r)>=0);}
 assert(s.p.track[4].count==12);ui_tap(&u,&s,35,201);assert(ps_find(&s.p.track[4],0,48)<0);
 ui_tap(&u,&s,35,203);assert(s.p.track[4].count==11);ui_tap(&u,&s,180,210);assert(s.p.track[4].steps[0].accent);
 ui_tap(&u,&s,80,224);ui_tap(&u,&s,71,77);assert(u.step==2&&u.page==1);ui_tap(&u,&s,71,102);assert(u.step==2);
 ui_tap(&u,&s,10,35);assert(u.part==0);ui_tap(&u,&s,45,65);assert(u.lane==1);ui_tap(&u,&s,35,94);assert(u.step==0&&u.lane==1);int was=ps_find(&s.p.track[0],0,38);ui_tap(&u,&s,35,110);assert((ps_find(&s.p.track[0],0,38)>=0)==(was<0));
 puts("PASS: nonoverlapping header and control bands in five themes, all 12 pitch rows, drum/XOX touch alignment");
 /* Restored editor features: ROLL uses identical events and native touch coordinates. */
 ps_demo(&s);ui_init(&u);ui_part(&u,4);ui_tap(&u,&s,130,225);assert(u.page==5&&u.zoom==4);
 ui_tap(&u,&s,125,54);assert(u.zoom==1);ui_touch_begin(&u,&s,35,195);ui_touch_move(&u,89,195);ui_touch_end(&u,&s,89,195);
 int ni=ps_find(&s.p.track[4],0,48);assert(ni>=0&&s.p.track[4].notes[ni].len==4);
 ui_touch_begin(&u,&s,35,195);ui_touch_end(&u,&s,71,185);ni=ps_find(&s.p.track[4],2,49);assert(ni>=0&&s.p.track[4].notes[ni].len==4&&ps_find(&s.p.track[4],0,48)<0);
 ui_tap(&u,&s,48,12);assert(ps_find(&s.p.track[4],0,48)>=0);ui_tap(&u,&s,78,12);assert(ps_find(&s.p.track[4],2,49)>=0);
 ui_tap(&u,&s,160,54);assert(u.tool==1);ui_touch_begin(&u,&s,63,176);ui_touch_end(&u,&s,105,192);
 ui_tap(&u,&s,220,12);assert(u.clip_kind==1&&u.clipboard.count==1&&u.clip_span==4);
 ui_tap(&u,&s,40,54);assert(u.bar==1);ui_tap(&u,&s,255,12);assert(ps_find(&s.p.track[4],16,49)>=0);
 ui_tap(&u,&s,295,12);assert(u.overlay==2);ui_tap(&u,&s,220,125);assert(ps_find(&s.p.track[4],20,49)>=0);
 ui_tap(&u,&s,48,12);assert(ps_find(&s.p.track[4],20,49)<0);ui_tap(&u,&s,78,12);assert(ps_find(&s.p.track[4],20,49)>=0);
 ui_tap(&u,&s,160,54);assert(u.tool==2);ui_touch_begin(&u,&s,35,185);ui_touch_end(&u,&s,143,185);ni=ps_find(&s.p.track[4],16,49);assert(ni>=0&&s.p.track[4].notes[ni].len==7);
 ui_tap(&u,&s,125,54);assert(u.zoom==2);ui_tap(&u,&s,125,54);assert(u.zoom==4);
 for(unsigned th=0;th<5;th++){u.theme=th;ui_draw(&u,&s,true,false);if(th==2)for(size_t j=0;j<sizeof ps_bottom;j+=3)assert(ps_bottom[j]==ps_bottom[j+1]&&ps_bottom[j]==ps_bottom[j+2]);}
 ui_part(&u,0);assert(u.page==0);u.bar=0;u.lane=0;ui_tap(&u,&s,220,12);assert(u.clip_kind==2);
 int original_snare=ps_find(&s.p.track[0],20,38);u.bar=1;u.lane=1;ui_tap(&u,&s,255,12);assert(ps_find(&s.p.track[0],16,38)>=0&&ps_find(&s.p.track[0],16,36)>=0);
 ui_tap(&u,&s,48,12);assert(ps_find(&s.p.track[0],20,38)==original_snare||ps_find(&s.p.track[0],20,38)>=0);
 /* A fresh edit after undo invalidates redo, and history remains bounded. */
 ui_part(&u,4);u.page=0;for(int j=0;j<12;j++)ui_tap(&u,&s,100,210);ui_tap(&u,&s,48,12);ui_tap(&u,&s,100,210);assert(u.hist_pos==u.hist_count);
 assert(u.hist_pos<=8&&u.hist_count<=8);
 puts("PASS: native ROLL 1/2/4 bars, draw/move/resize, rectangular selection, clipboard, repeat paste and undo/redo");
 /* Configurable generation, mutation, locks, LAST, capacity and live playback. */
 ps_demo(&s);ui_init(&u);ui_part(&u,4);PSTrack *t=&s.p.track[4];
 t->last=15;PSRandom r;ps_random_defaults(&r);r.density=100;r.voices=3;r.octaves=2;r.len_min=r.len_max=4;
 assert(ps_add(t,0,48,2)&&ps_add(t,15,66,2)&&ps_add(t,32,70,2));t->steps[0].accent=1;
 PSTrack original=*t,other=*t;
 assert(ps_random_apply(t,&r,0,16,1u,false,12345));
 assert(ps_random_apply(&other,&r,0,16,1u,false,12345));assert(!memcmp(t,&other,sizeof *t));
 assert(ps_find(t,0,48)>=0&&t->steps[0].accent==1&&t->notes[ps_find(t,0,48)].len==2);
 assert(ps_find(t,15,66)>=0&&ps_find(t,32,70)>=0);
 for(int k=1;k<15;k++){int count=0;for(unsigned j=0;j<t->count;j++){PSNote n=t->notes[j];if(n.step==k){assert(ps_random_in_scale(n.pitch,r.root,r.scale));assert(n.len<=15-k);count++;}}assert(count==3);}
 int note_count=t->count;PSTrack generated=*t;r.variation=100;r.scale=1;r.vel_min=r.vel_max=60;
 assert(ps_random_apply(t,&r,0,16,1u,true,55));assert(t->count==note_count);
 assert(ps_find(t,0,48)>=0&&ps_find(t,15,66)>=0&&ps_find(t,32,70)>=0);
 for(int k=1;k<15;k++){int count=0;for(unsigned j=0;j<t->count;j++)if(t->notes[j].step==k){assert(ps_random_in_scale(t->notes[j].pitch,0,1));count++;}assert(count==3&&t->steps[k].vel==60);}
 r.variation=0;other=*t;assert(!ps_random_apply(t,&r,0,16,1u,true,55));assert(!memcmp(t,&other,sizeof *t));
 assert(!ps_random_apply(t,&r,16,32,0,false,55));assert(!memcmp(t,&other,sizeof *t));
 /* A completely full track with no writable capacity remains byte-identical. */
 memset(&other,0,sizeof other);other.last=64;for(int k=1;k<=6;k++)for(int p=0;p<128;p++)assert(ps_add(&other,k,p,1));
 original=other;r.density=100;r.voices=1;r.rhythm=0;assert(!ps_random_apply(&other,&r,0,1,0,false,7));assert(!memcmp(&other,&original,sizeof other));
 /* Direct random panel interaction, in-place changes while playing and undo. */
 ps_demo(&s);ui_init(&u);ui_part(&u,4);t=&s.p.track[4];t->last=15;ps_add(t,0,48,1);
 u.selected[48][0]=1;ps_start(&s);run(1);PSClock clock=s.clock[4];
 ui_tap(&u,&s,145,12);assert(u.overlay==3);ui_tap(&u,&s,150,102);assert(u.random[4].density==75);
 ui_tap(&u,&s,60,194);assert(u.random_result==1&&s.playing&&ps_find(t,0,48)>=0);assert(!memcmp(&clock,&s.clock[4],sizeof clock));
 assert(t->count>1);ui_tap(&u,&s,48,12);assert(t->count==1);ui_tap(&u,&s,78,12);assert(t->count>1);
 ui_tap(&u,&s,235,194);assert(u.random_result==2&&s.playing);
 for(unsigned th=0;th<5;th++){u.theme=th;ui_draw(&u,&s,true,false);if(th==2)for(size_t j=0;j<sizeof ps_bottom;j+=3)assert(ps_bottom[j]==ps_bottom[j+1]&&ps_bottom[j]==ps_bottom[j+2]);}
 /* Isolate a one-step pattern: live output differs in the actual voice and
    never modifies project notes or timing, even across audio rates. */
 ps_soundcheck(&s);ui_init(&u);ui_part(&u,4);for(int k=0;k<8;k++)ps_clear(&s.p.track[k],0,64,-1);
 t=&s.p.track[4];t->last=1;assert(ps_add(t,0,48,1));t->steps[0].vel=100;
 PSLiveRandom *live=&s.live[4];ps_random_defaults(&live->settings);live->settings.base=60;live->settings.vel_min=live->settings.vel_max=60;live->amount=100;live->seed=123;
 saved=s.p;
 for(unsigned z=0;z<3;z++){ps_set_rate(&s,(unsigned[]){16000,24000,32000}[z]);ps_start(&s);run(1);
  PSLiveChange expected=ps_random_live(live,4,0,0,48,48,1,100);int v=s.clock[4].last_voice;
  assert(v>=0&&s.voice[v].pitch==48+expected.delta&&s.voice[v].pitch>=60&&s.voice[v].pitch<72);
  assert(s.voice[v].gain==60*1900/127);run(s.rate/8);assert(ps_head(&s,4)==0);assert(!memcmp(&saved,&s.p,sizeof saved));}
 live->locks=1;assert(ps_random_live(live,4,0,3,48,48,1,100).delta==0);
 live->locks=0;live->amount=0;ps_start(&s);run(1);assert(s.voice[s.clock[4].last_voice].pitch==48);
 live->amount=100;live->settings.base=48;live->settings.octaves=3;for(uint32_t k=0;k<100;k++){PSLiveChange m=ps_random_live(live,4,0,k,60,67,3,100);assert(m.delta%12==0&&60+m.delta>=48&&67+m.delta<=83);}
 assert(!memcmp(&saved,&s.p,sizeof saved));
 (void)generated;
 puts("PASS: scale randomisation, locked steps, LAST, capacity, mutate, live UI and rate-independent non-destructive playback");
 return 0;}
