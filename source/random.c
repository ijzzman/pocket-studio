#include "studio.h"
#include <string.h>

const char *const ps_random_scale_names[7]={"CHROM","MAJOR","MINOR","DORIAN","MIXO","PENTA","H.MIN"};
static const uint16_t masks[7]={0xFFF,0xAB5,0x5AD,0x6AD,0x6B5,0x4A9,0x9AD};
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static uint32_t next(uint32_t *s){uint32_t x=*s;if(!x)x=0x9e3779b9u;x^=x<<13;x^=x>>17;x^=x<<5;return *s=x;}
static unsigned draw(uint32_t *s,unsigned n){return n?next(s)%n:0;}
static bool chance(uint32_t *s,unsigned percent){return draw(s,100)<percent;}
static bool locked(uint64_t mask,int step){return step>=0&&step<64&&((mask>>step)&1u);}
bool ps_random_in_scale(int pitch,unsigned root,unsigned scale){
 if(pitch<0||pitch>127)return false;
 return (masks[scale<7?scale:0]>>((pitch+12-(int)(root%12))%12))&1u;
}
void ps_random_defaults(PSRandom *r){
 *r=(PSRandom){.root=0,.scale=2,.base=48,.octaves=1,.density=50,.rhythm=0,.voices=1,.len_min=1,.len_max=2,.vel_min=60,.vel_max=120,.accent=25,.slide=25,.jump=25,.variation=50};
}
static int pool(const PSRandom *r,int *p){
 int low=clamp(r->base,0,116),high=clamp(low+12*clamp(r->octaves,1,3)-1,low,127),n=0;
 for(int k=low;k<=high;k++)if(ps_random_in_scale(k,r->root,r->scale))p[n++]=k;
 return n;
}
static int value(uint32_t *seed,int a,int b,int max){
 a=clamp(a,1,max);b=clamp(b,a,max);return a+(int)draw(seed,(unsigned)(b-a+1));
}
/* Prefer first octave unless an octave jump is requested. Reserve enough
   scale degrees above the selected root for the requested voicing. */
static int choose_root(const PSRandom *r,const int *p,int n,int voices,uint32_t *seed){
 int roots=n-2*(voices-1);if(roots<1)roots=n-voices+1;
 if(roots<=1)return 0;
 int first=0;while(first<roots&&p[first]<r->base+12)first++;
 if(first>0&&first<roots&&chance(seed,r->jump))return first+(int)draw(seed,(unsigned)(roots-first));
 return (int)draw(seed,(unsigned)(first?first:roots));
}
static int onset_count(const PSTrack *t,int step){
 int n=0;for(unsigned i=0;i<t->count;i++)n+=t->notes[i].step==step;return n;
}
bool ps_random_apply(PSTrack *t,const PSRandom *r,int first,int end,uint64_t locks,bool mutate,uint32_t seed){
 if(!t||!r||t->count>PS_MAX_NOTES)return false;
 first=clamp(first,0,64);end=clamp(end,first,64);if(end>t->last)end=t->last;
 if(first>=end)return false;
 PSTrack w=*t;int p[36],n=pool(r,p);if(!n)return false;
 bool changed=false;
 if(!mutate){
  for(int step=first;step<end;step++)if(!locked(locks,step)){
   if(onset_count(&w,step))changed=true;
   ps_clear(&w,step,step+1,-1);
   PSStep clean={.vel=100};
   if(memcmp(&w.steps[step],&clean,sizeof clean))changed=true;
   w.steps[step]=clean;
  }
 }
 for(int step=first;step<end;step++){
  if(locked(locks,step))continue;
  int voices=mutate?onset_count(t,step):clamp(r->voices,1,3);
  if(mutate){
   if(!voices||voices>n||!chance(&seed,r->variation))continue;
  }else{
   int density=clamp(r->density,0,100);
   if(r->rhythm==1)density=step%4?density/2:clamp(density+density/2,0,100);
   if(r->rhythm==2)density=step%4?clamp(density+density/3,0,100):density/3;
   if(!chance(&seed,(unsigned)density))continue;
   if(voices>n)voices=n;
  }
  /* Use adjacent scale degrees if a dense existing chord cannot fit thirds. */
  int stride=n>=1+2*(voices-1)?2:1;
  int root=choose_root(r,p,n,voices,&seed);
  if(root+stride*(voices-1)>=n)root=n-1-stride*(voices-1);
  if(root<0)root=0;
  if(mutate)ps_clear(&w,step,step+1,-1);
  int length=value(&seed,r->len_min,r->len_max,64);
  if(length>end-step)length=end-step;
  for(int i=0;i<voices;i++)if(!ps_add(&w,step,p[root+i*stride],length))return false;
  w.steps[step]=(PSStep){.vel=(uint8_t)value(&seed,r->vel_min,r->vel_max,127),
    .accent=chance(&seed,r->accent),.slide=voices==1&&chance(&seed,r->slide)};
  changed=true;
 }
 if(!changed)return false;
 *t=w;return true;
}
PSLiveChange ps_random_live(const PSLiveRandom *r,int track,int step,uint32_t ordinal,int lo,int hi,int count,int velocity){
 PSLiveChange result={0,velocity};
 if(!r||!r->amount||!track||count<=0||locked(r->locks,step)||lo<0||hi>127||lo>hi)return result;
 uint32_t seed=r->seed ^ (ordinal*0x85ebca6bu) ^ ((uint32_t)track*0xc2b2ae35u) ^ ((uint32_t)step*0x27d4eb2du);
 if(!chance(&seed,r->amount))return result;
 if(count==1){
  int p[36],n=pool(&r->settings,p);
  if(n)result.delta=p[choose_root(&r->settings,p,n,1,&seed)]-lo;
 }else{
  /* Chords retain their interval structure, only safe octave shifts. */
  int d[3],n=0;int low=clamp(r->settings.base,0,116),high=clamp(low+12*clamp(r->settings.octaves,1,3)-1,low,127);
  for(int k=-12;k<=12;k+=12)if(lo+k>=low&&hi+k<=high)d[n++]=k;
  if(n)result.delta=d[draw(&seed,(unsigned)n)];
 }
 result.velocity=value(&seed,r->settings.vel_min,r->settings.vel_max,127);
 return result;
}
