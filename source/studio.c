#include "studio.h"
#include <math.h>
#include <string.h>
const char *const ps_names[8]={"DRUMS","BASS","CHORDS","LEAD","PAD","ARP","SAMPLE 1","SAMPLE 2"};
const char *const ps_drum_names[12]={"BD","SD","LT","MT","HT","RS","CPS","CB","CY","CH","OH","AC"};
const int ps_drum_pitch[12]={36,38,45,48,50,37,39,56,51,42,46,-1};
const char *const ps_div_names[6]={"1/4","1/8","1/8T","1/16","1/16T","1/32"};
const char *const ps_dir_names[4]={"FWD","REV","PING","RAND"};
static int clampi(int x,int a,int b){return x<a?a:x>b?b:x;}
static uint32_t rng(PSStudio *s){uint32_t x=s->noise;x^=x<<13;x^=x>>17;x^=x<<5;return s->noise=x;}
int ps_find(const PSTrack*t,int step,int pitch){for(unsigned n=0;n<t->count;n++)if(t->notes[n].step==step&&t->notes[n].pitch==pitch)return (int)n;return -1;}
bool ps_add(PSTrack*t,int step,int pitch,int len){if(step<0||step>=64||pitch<0||pitch>127||len<1||t->count>=PS_MAX_NOTES||ps_find(t,step,pitch)>=0)return false;t->notes[t->count++]=(PSNote){step,pitch,clampi(len,1,64-step)};return true;}
bool ps_toggle(PSTrack*t,int step,int pitch){int n=ps_find(t,step,pitch);if(n>=0){t->notes[n]=t->notes[--t->count];return false;}return ps_add(t,step,pitch,1);}
void ps_clear(PSTrack*t,int start,int end,int pitch){for(unsigned n=0;n<t->count;){PSNote v=t->notes[n];if(v.step>=start&&v.step<end&&(pitch<0||pitch==v.pitch))t->notes[n]=t->notes[--t->count];else n++;}}
bool ps_has_events(const PSTrack*t){for(unsigned n=0;n<t->count;n++)if(t->notes[n].step<t->last)return true;return false;}
void ps_reset_part(PSStudio*s,int t){for(int i=0;i<PS_VOICES;i++)if(s->voice[i].active&&s->voice[i].track==t)s->voice[i].active=0;s->clock[t]=(PSClock){.head=-1,.last_voice=-1};}
void ps_stop(PSStudio*s){s->playing=false;for(int i=0;i<8;i++)ps_reset_part(s,i);}
void ps_start(PSStudio*s){ps_stop(s);s->playing=true;}
static void blank(PSStudio*s,int len){ps_stop(s);memset(&s->p,0,sizeof(s->p));memset(s->live,0,sizeof s->live);s->p.bpm=120;for(int i=0;i<8;i++){PSTrack*t=&s->p.track[i];t->last=len;t->div=3;t->swing=50;for(int j=0;j<64;j++)t->steps[j].vel=100;}}
void ps_demo(PSStudio*s){blank(s,64);for(int b=0;b<4;b++){int q=b*16;PSTrack*d=&s->p.track[0];for(int j=0;j<16;j+=4)ps_add(d,q+j,36,1);ps_add(d,q+4,38,1);ps_add(d,q+12,38,1);for(int j=0;j<16;j+=2)ps_add(d,q+j,42,1);d->steps[q].accent=d->steps[q+4].accent=d->steps[q+12].accent=1;PSTrack*t=&s->p.track[1];ps_add(t,q,48,3);ps_add(t,q+6,55,2);ps_add(t,q+9,51,2);ps_add(t,q+12,46,3);t=&s->p.track[2];for(int j=0;j<3;j++){int a[]={48,51,55},z[]={50,53,57};ps_add(t,q,a[j],6);ps_add(t,q+8,z[j],6);}if(b%2==0){t=&s->p.track[3];ps_add(t,q+3,60,2);ps_add(t,q+7,63,3);ps_add(t,q+13,67,2);}}}
void ps_soundcheck(PSStudio*s){blank(s,16);PSTrack*t=&s->p.track[1];t->steps[0].vel=t->steps[2].vel=60;t->steps[2].accent=1;t->steps[6].slide=1;const int n[][3]={{0,48,1},{2,48,1},{4,48,2},{6,55,2},{8,48,3},{8,51,3},{8,55,3},{12,50,3},{13,53,2}};for(unsigned i=0;i<sizeof(n)/sizeof(n[0]);i++)ps_add(t,n[i][0],n[i][1],n[i][2]);}
void ps_set_rate(PSStudio*s,unsigned rate){if(rate!=16000&&rate!=24000&&rate!=32000)return;if(s->rate==rate)return;ps_stop(s);s->rate=rate;for(int i=0;i<128;i++){double f=440.0*pow(2.,(i-69)/12.0);s->inc[i]=(uint32_t)(f*4294967296.0/rate);}}
void ps_init(PSStudio*s){memset(s,0,sizeof(*s));s->noise=0x75ef9d21u;ps_set_rate(s,PS_RATE);for(int i=0;i<256;i++)s->wave[i]=(int16_t)(sin(i*6.283185307179586/256.)*32767.);ps_demo(s);}
unsigned ps_step_samples(const PSStudio*s,int track,unsigned ordinal){const PSTrack*t=&s->p.track[track];static const unsigned num[]={1,1,1,1,1,1},den[]={1,2,3,4,6,8};unsigned d=t->div<6?t->div:3;unsigned swing=clampi(t->swing,50,70);unsigned weight=ordinal&1?100-swing:swing;return (unsigned)(((uint64_t)s->rate*60*num[d]*weight)/(clampi(s->p.bpm,40,240)*den[d]*50u));}
static int phase(PSStudio*s,int i,unsigned k){PSTrack*t=&s->p.track[i];unsigned l=clampi(t->last,1,64);switch(t->direction){case 1:return l-1-k%l;case 2:if(l>1){unsigned a=k%(2*l-2);return a<l?a:2*l-2-a;}return 0;case 3:return rng(s)%l;default:return k%l;}}
int ps_head(const PSStudio*s,int track){return s->playing&&s->clock[track].running?s->clock[track].head:-1;}
static int alloc_voice(PSStudio*s){int best=0;for(int i=0;i<PS_VOICES;i++){if(!s->voice[i].active)return i;if(s->voice[i].remain<s->voice[best].remain)best=i;}for(int t=0;t<8;t++)if(s->clock[t].last_voice==best)s->clock[t].last_voice=-1;return best;}
static void trigger(PSStudio*s,int i,int step,unsigned k){PSTrack*t=&s->p.track[i];PSClock*c=&s->clock[i];if(t->mute){c->last_voice=-1;return;}int count=0,lo=127,hi=0;for(unsigned j=0;j<t->count;j++)if(t->notes[j].step==step){int p=t->notes[j].pitch;if(p<lo)lo=p;if(p>hi)hi=p;count++;}if(!count)return;int prior=c->last_voice;c->last_voice=-1;PSStep st=t->steps[step];
 PSLiveChange variation=ps_random_live(&s->live[i],i,step,k,lo,hi,count,st.vel);
 st.vel=(uint8_t)variation.velocity;
 for(unsigned j=0;j<t->count;j++){PSNote n=t->notes[j];if(n.step!=step)continue;n.pitch=(uint8_t)((int)n.pitch+variation.delta);int len=clampi(n.len,1,t->last-step);unsigned dur=0;for(int l=0;l<len;l++)dur+=ps_step_samples(s,i,k+l);int vel=clampi(st.vel+(st.accent?20:0),1,127);int gain=vel*1900/127;
 int use=-1;if(i&&st.slide&&count==1&&prior>=0){PSVoice*v=&s->voice[prior];if(v->active&&v->track==i&&v->remain>=-(int32_t)(s->rate/100)){bool alone=true;for(int a=0;a<PS_VOICES;a++)if(a!=prior&&s->voice[a].active&&s->voice[a].track==i&&s->voice[a].remain>0)alone=false;if(alone)use=prior;}}
 if(use>=0){PSVoice*v=&s->voice[use];v->target=s->inc[n.pitch];v->glide=(uint16_t)clampi((int)(dur/2),1,(int)(s->rate*85/1000));v->glide_delta=(int32_t)(((int64_t)v->target-v->inc)/v->glide);v->pitch=n.pitch;v->remain=(int32_t)dur;v->gain=gain;}
 else {use=alloc_voice(s);PSVoice*v=&s->voice[use];*v=(PSVoice){.active=1,.track=i,.pitch=n.pitch,.drum=i==0,.inc=s->inc[n.pitch],.target=s->inc[n.pitch],.remain=(int32_t)dur,.gain=gain};if(i==0){v->inc=s->inc[n.pitch==36?33:n.pitch==38?48:n.pitch==42||n.pitch==46?100:n.pitch];v->target=v->inc;v->remain=(int32_t)clampi((int)dur,1,(int)((n.pitch==46||n.pitch==51?6400u:n.pitch==42?1700u:4000u)*s->rate/PS_RATE));v->gain=gain*2;}}
 if(i&&count==1)c->last_voice=use;
 }}
void ps_render(PSStudio*s,int16_t*out,size_t frames){if(!s->playing){memset(out,0,frames*2*sizeof(*out));return;}for(int i=0;i<8;i++){bool has=ps_has_events(&s->p.track[i]);if(!has&&s->clock[i].running)ps_reset_part(s,i);else if(has&&!s->clock[i].running){s->clock[i]=(PSClock){.running=1,.head=-1,.last_voice=-1};}}
 /* Rate-independent envelope times, with precomputed integer reciprocal factors. */
 int release=(int)(s->rate/100),attack=(int)(s->rate*3/1000),drum_fade=(int)(s->rate/8);
 int rr=((1<<20)+release/2)/release,ar=((1<<20)+attack/2)/attack,dr=((1<<20)+drum_fade/2)/drum_fade;
 for(size_t f=0;f<frames;f++){for(int i=0;i<8;i++){PSClock*c=&s->clock[i];if(!c->running)continue;if(!c->wait){c->head=(int8_t)phase(s,i,c->ordinal);trigger(s,i,c->head,c->ordinal);c->wait=ps_step_samples(s,i,c->ordinal++);}c->wait--;}
 int32_t sum=0;for(int i=0;i<PS_VOICES;i++){PSVoice*v=&s->voice[i];if(!v->active)continue;if(v->remain<=-release){v->active=0;continue;}if(v->glide){if(--v->glide)v->inc=(uint32_t)((int64_t)v->inc+v->glide_delta);else v->inc=v->target;}v->phase+=v->inc;int32_t val=s->wave[v->phase>>24];int32_t g=v->gain;if(v->drum){if(v->pitch!=36&&v->pitch!=45&&v->pitch!=48&&v->pitch!=50)val=(int16_t)(rng(s)>>16);g=(g*((clampi(v->remain,0,drum_fade)*dr)>>10))>>10;}else {if(v->age<attack)g=(g*((v->age*ar)>>10))>>10;if(v->remain<0)g=(g*(((release+v->remain)*rr)>>10))>>10;}
 if(!s->p.track[v->track].mute)sum+=val*g/32768;
 if(v->age<65535){v->age++;}v->remain--;}
 int16_t sample=(int16_t)clampi(sum,-32767,32767);out[2*f]=out[2*f+1]=sample;
 }}
