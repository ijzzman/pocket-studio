#include "sampler.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static Sampler s,t;
static int16_t pcm[32730],out[32730*2];
static int nonzero(const int16_t *d,unsigned n){for(unsigned i=0;i<n;i++)if(d[i])return 1;return 0;}
int main(void){
 char dir[]="/tmp/pocketsampler-XXXXXX";assert(mkdtemp(dir));
 ps_init(&s,16360);assert(s.monitor==MON_OFF&&s.preview_volume==35);ps_set_fx(&s,0,FX_DRIVE);ps_set_fx(&s,1,FX_DRY);ps_circle(&s,-100,100,true);s.hold=true;ps_circle(&s,0,0,false);assert(s.x==-100&&s.y==100);ps_set_monitor(&s,MON_WET);assert(ps_begin_take(&s));assert(!ps_rate(&s,32730));
 for(unsigned i=0;i<16360;i++){pcm[i]=(i%100<50)?4000:-4000;}ps_capture(&s,pcm,4096);assert(s.take[0]==12000);ps_render(&s,out,4096);assert(nonzero(out,8192));assert(out[0]==1200&&out[1]==1200);ps_capture(&s,pcm+4096,16360-4096);ps_end_take(&s);assert(s.pending&&s.take_len==16360);assert(!ps_save_take(&s,"/no/such/folder"));assert(s.pending&&s.take);assert(ps_save_take(&s,dir));assert(s.count==1&&s.pool[0].frames==16360&&s.pool[0].pcm[0]==12000&&s.bytes==32720);assert(!s.pending&&!s.take);ps_set_monitor(&s,MON_OFF);
 puts("PASS wet capture, HOLD, monitor, blocked rate change, failed save retained, PCM WAV save");
 s.hold=false;ps_circle(&s,0,0,false);assert(s.x==0&&s.y==0);s.wet=false;assert(ps_begin_take(&s));ps_capture(&s,pcm,16360);ps_end_take(&s);assert(ps_save_take(&s,dir));assert(s.count==2&&s.pool[1].pcm[0]==4000&&s.pool[1].id==2);
 ps_select(&s,0,true);ps_render(&s,out,2048);assert(nonzero(out,4096));ps_select(&s,1,true);s.preview_volume=0;ps_render(&s,out,2048);assert(!nonzero(out,4096));s.preview_volume=100;ps_trim(&s.pool[1],200,8000);assert(s.pool[1].start==200&&s.pool[1].end==8000);ps_render(&s,out,10000);assert(s.preview_pos>=((uint64_t)200<<16)&&s.preview_pos<((uint64_t)8000<<16));
 puts("PASS raw capture, no name collision, selection autoplay, independent preview volume, live trim loop");
 Sample *p=&s.pool[1];ps_grid(p,2);assert(p->bars==2&&p->marks[0]==200&&p->marks[8]==8000);assert(ps_grid_marker(p,4,3800));assert(p->marks[4]==3800&&p->marks[8]==7400);uint32_t neighbor=p->marks[5];assert(ps_marker(p,4,3900));assert(p->marks[4]==3900&&p->marks[5]==neighbor);assert(ps_marker(p,4,UINT32_MAX)&&p->marks[4]==neighbor-1);assert(ps_save_map(p,dir));assert(ps_marker(p,4,3900)&&ps_save_map(p,dir));
 ps_init(&t,16360);assert(ps_load_pool(&t,dir));assert(t.count==2&&t.pool[1].start==200&&t.pool[1].end==8000&&t.pool[1].bars==2&&t.pool[1].marks[4]==3900&&t.pool[1].pcm[0]==4000);assert(t.pool[0].pcm[0]==12000);
 ps_select(&s,1,true);s.preview_mapped=true;s.preview_bar=1;s.metronome=true;ps_render(&s,out,1000);assert((s.preview_pos>>16)>=p->marks[4]&&(s.preview_pos>>16)<p->marks[5]);assert(nonzero(out,2000));s.preview_mapped=false;s.metronome=false;
 puts("PASS GRID length, WARP independent marker, boundary clamp, mapped-bar audition and click, metadata persistence, untouched source WAV");
 for(unsigned i=0;i<4;i++){ps_select(&s,i%2,false);assert(ps_assign(&s,i));}ps_start(&s);ps_tempo(&s,120);ps_render(&s,out,16360);assert(nonzero(out,32720));assert((s.beat>>32)==1);uint64_t beat=s.beat;assert(ps_rate(&s,32730));ps_render(&s,out,32730);assert(s.beat>beat&&s.beat/PS_Q32>=3);s.playing=false;
 puts("PASS four mapped voices, common clock, rate change preserves phase");
 s.rack=8;ps_set_monitor(&s,MON_WET);ps_capture(&s,pcm,16360);assert(s.fifo_overflow>0);ps_render(&s,out,10000);assert(s.fifo_missing>0);ps_set_monitor(&s,MON_OFF);assert(s.mon_count==0);assert(ps_rate(&s,10910));s.pool[0].start=0;s.pool[0].end=s.pool[0].frames;ps_trim(&s.pool[0],16359,16360);assert(s.pool[0].end-s.pool[0].start>=4);ps_grid(&s.pool[0],16);for(unsigned i=1;i<=s.pool[0].bars*4;i++)assert(s.pool[0].marks[i]>s.pool[0].marks[i-1]);
 puts("PASS stress-filter processing, FIFO diagnostics, short-loop marker safety");
 ps_dispose(&s);ps_dispose(&t);char pth[256];const char *files[]={"TAKE0001.wav","TAKE0002.wav","TAKE0002.map","TAKE0002.mbak"};for(unsigned i=0;i<4;i++){snprintf(pth,sizeof pth,"%s/%s",dir,files[i]);assert(!unlink(pth));}assert(!rmdir(dir));puts("HOST ENGINE TESTS PASSED (host only)");return 0;}
