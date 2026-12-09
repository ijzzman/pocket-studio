#include "sampler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <limits.h>
const char *const ps_fx_names[FX_COUNT]={"DRY","FILTER","DELAY","DRIVE","CRUSH","TREM","REVERB","RING","GATE","REPEAT","REV DLY","FLANGE","RESONATE","FREEZE"};
const char *const ps_fx_params[FX_COUNT][2]={{"BYPASS","BYPASS"},{"CUTOFF","RESO"},{"TIME","FDBK"},{"DRIVE","TONE"},{"BITS","RATE"},{"SPEED","DEPTH"},{"DECAY","DAMP"},{"FREQ","DEPTH"},{"RATE","WIDTH"},{"LENGTH","MIX"},{"LENGTH","FDBK"},{"RATE","FDBK"},{"FREQ","DECAY"},{"GRAIN","POS"}};
const char *const ps_modes[MODE_COUNT]={"TAPE","FREE","SLICE","STRETCH"};
static const unsigned defaults[FX_COUNT][2]={{100,100},{45,20},{25,33},{50,100},{50,25},{40,80},{60,45},{30,80},{50,50},{50,100},{50,30},{35,40},{40,60},{35,50}};
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static int16_t sat(int32_t x){return (int16_t)clamp(x,-32768,32767);}
static unsigned mag(int x){return (unsigned)(x<0?-x:x);}
static bool valid_rate(unsigned rate){return rate==10910||rate==16360||rate==32730;}
static void recalc(Sampler *s){s->beat_step=((uint64_t)s->bpm<<32)/(60u*s->rate);}
void ps_init(Sampler *s,unsigned rate){memset(s,0,sizeof *s);s->rate=valid_rate(rate)?rate:16360;s->selected=-1;s->preview_volume=35;s->master_volume=50;s->monitor_volume=20;s->gain=100;s->limiter=true;s->wet=true;s->bpm=120;s->fx[0]=FX_FILTER;s->fx[1]=FX_DELAY;memcpy(s->param[0],defaults[FX_FILTER],sizeof s->param[0]);memcpy(s->param[1],defaults[FX_DELAY],sizeof s->param[1]);s->last_click_beat=UINT64_MAX;for(unsigned i=0;i<4;i++){s->track[i].sample=-1;s->track[i].volume=65;s->track[i].send=100;}recalc(s);}
void ps_dispose(Sampler *s){for(unsigned i=0;i<s->count;i++)free(s->pool[i].pcm);free(s->take);memset(s,0,sizeof *s);}
void ps_clear_monitor(Sampler *s){s->mon_read=s->mon_count=0;}
void ps_set_monitor(Sampler *s,Monitor mon){if(s->monitor!=mon)ps_clear_monitor(s);s->monitor=mon;}
bool ps_rate(Sampler *s,unsigned rate){if(s->recording||s->pending||!valid_rate(rate))return false;s->rate=rate;recalc(s);ps_clear_monitor(s);memset(s->state,0,sizeof s->state);memset(s->bus_state,0,sizeof s->bus_state);memset(s->rack_state,0,sizeof s->rack_state);s->click_left=0;for(unsigned i=0;i<4;i++)s->track[i].grain_ready=false;return true;}
void ps_tempo(Sampler *s,unsigned bpm){s->bpm=(unsigned)clamp((int)bpm,40,240);recalc(s);for(unsigned i=0;i<4;i++)s->track[i].grain_ready=false;}
void ps_circle(Sampler *s,int x,int y,bool active){if(active){s->x=clamp(x,-100,100);s->y=clamp(y,-100,100);}else if(!s->hold)s->x=s->y=0;}
void ps_set_fx(Sampler *s,unsigned slot,FxType type){if(slot<2&&type<FX_COUNT){s->fx[slot]=type;memcpy(s->param[slot],defaults[type],sizeof s->param[slot]);memset(&s->state[slot],0,sizeof s->state[slot]);memset(&s->bus_state[slot],0,sizeof s->bus_state[slot]);}}
/* Shared musical clock. Seven choices, from 1/32 to 1/2, plus dotted/triplet. */
static const unsigned div_num[]={1,1,1,1,3,1,2},div_den[]={8,4,3,2,4,1,1};
static unsigned division_index(unsigned p){return (p>100?100:p)*7/101;}
const char *ps_division_name(unsigned p){static const char *names[]={"1/32","1/16","1/8T","1/8","1/8D","1/4","1/2"};return names[division_index(p)];}
static unsigned division_ms(unsigned bpm,unsigned p){unsigned j=division_index(p);return (60000u*div_num[j])/(bpm*div_den[j]);}
static unsigned division_frames(unsigned rate,unsigned bpm,unsigned p){unsigned j=division_index(p);return (unsigned)(((uint64_t)rate*60*div_num[j]+bpm*div_den[j]/2)/(bpm*div_den[j]));}
unsigned ps_delay_ms(const Sampler *s,unsigned slot){unsigned p=s->param[slot][0];return s->fx_sync?division_ms(s->bpm,p):10+p*10;}
static unsigned tap(FxState *f,unsigned d){if(d>=PS_DELAY_CAP)d=PS_DELAY_CAP-1;if(!d)d=1;return (f->write+PS_DELAY_CAP-d)%PS_DELAY_CAP;}
static int delay_tap(FxState *f,unsigned d,unsigned rate){if(!f->delay_to)f->delay_from=f->delay_to=d;if(d!=f->delay_to){f->delay_from=f->delay_to;f->delay_to=d;f->delay_fade=rate/100;}int v=f->delay[tap(f,d)];if(f->delay_fade){unsigned n=rate/100;v=(v*(int)(n-f->delay_fade)+f->delay[tap(f,f->delay_from)]*(int)f->delay_fade)/(int)n;f->delay_fade--;}return v;}
static void push(FxState *f,int16_t x){f->delay[f->write]=x;if(++f->write==PS_DELAY_CAP)f->write=0;}
static unsigned phase(FxState *f,unsigned p){if(p<2)p=2;f->phase++;if(f->phase>=p)f->phase=0;return f->phase;}
static int tri(unsigned pos,unsigned p){unsigned h=p/2;if(!h)return 0;unsigned v=pos<h?pos:p-pos;return (int)(v*200/h)-100;}
/* Integer DSP; parameters and feedback coefficients are bounded before use. */
static int16_t effect(FxState *f,FxType type,int16_t x,unsigned rate,unsigned a,unsigned b,unsigned period){
    switch(type){
    case FX_DRY:return x;
    case FX_FILTER:{int coeff=1+(int)a*28/100,damp=120-(int)b;int high=x-f->low-f->band*damp/100;f->band=clamp(f->band+high*coeff/64,-65536,65536);f->low=clamp(f->low+f->band*coeff/64,-65536,65536);return sat(f->low);}
    case FX_DELAY:{unsigned d=period;int v=delay_tap(f,d,rate);push(f,sat(x+v*(int)(b*92/100)/100));return sat(x/2+v/2);}
    case FX_DRIVE:{int v=sat((int32_t)x*(int)(100+4*a)/100);f->low+=(v-f->low)*(int)(4+b*60/100)/64;return sat(f->low);}
    case FX_CRUSH:{unsigned bits=2+a*14/100;int step=1<<(16-bits);if(!f->hold_count){f->held=(int16_t)((x/step)*step);f->hold_count=1+b*31/100;}f->hold_count--;return f->held;}
    case FX_TREM:{unsigned p=period;int t=(tri(phase(f,p),p)+100)/2;return sat((int32_t)x*(100-(int)b+(int)b*t/100)/100);}
    case FX_REVERB:{int v=(f->delay[tap(f,rate*37/1000)]+f->delay[tap(f,rate*53/1000)]+f->delay[tap(f,rate*79/1000)])/3;f->low+=(v-f->low)*(int)(64-b*60/100)/64;push(f,sat(x/2+f->low*(int)(25+a*65/100)/100));return sat(v*2);}
    case FX_RING:{unsigned p=rate/(20+a*10);int t=tri(phase(f,p),p);return sat((int32_t)x*(100-(int)b+(int)b*t/100)/100);}
    case FX_GATE:{unsigned q=phase(f,period),end=period*(10+b*90/100)/100;if(q>=end)return 0;unsigned edge=q+1<end-q?q+1:end-q,ramp=rate/1000+1;return edge<ramp?sat((int32_t)x*(int)edge/(int)ramp):x;}
    case FX_REPEAT:{unsigned d=period;if(d>=PS_DELAY_CAP/2)d=PS_DELAY_CAP/2;unsigned q=phase(f,d*2);int v=q<d?x:f->delay[tap(f,d)];push(f,x);return sat((x*(100-(int)b)+v*(int)b)/100);}
    case FX_REVERSE:{unsigned d=period;if(d>=PS_DELAY_CAP/2)d=PS_DELAY_CAP/2;unsigned q=phase(f,d);int v=f->delay[tap(f,2*q+1)];push(f,sat(x+v*(int)(b*75/100)/100));return sat(v);}
    case FX_FLANGE:{unsigned p=rate/(1+a/20),q=phase(f,p);unsigned d=1+(unsigned)((tri(q,p)+100)*(int)(rate/200)/200);int v=f->delay[tap(f,d)];push(f,sat(x+v*(int)(b*75/100)/100));return sat((x+v)/2);}
    case FX_RESONATE:{unsigned d=rate/(40+a*10);int v=f->delay[tap(f,d)];push(f,sat(x/2+v*(int)(40+b*55/100)/100));return sat(v*2);}
    case FX_FREEZE:{unsigned d=rate*(20+a*180/100)/1000;if(d<2)d=2;if(f->hold_count<d){if(f->hold_count||mag(x)>32){push(f,x);f->hold_count++;}return x;}unsigned q=phase(f,d);unsigned shift=b*(d-1)/100;unsigned k=(q+shift)%d;return f->delay[tap(f,d-k)];}
    default:return x;
    }
}
static unsigned period_for(const Sampler *s,unsigned slot){FxType t=s->fx[slot];unsigned a=s->param[slot][0];if(t==FX_DELAY||t==FX_REPEAT||t==FX_REVERSE||t==FX_GATE)return s->fx_sync?division_frames(s->rate,s->bpm,a):s->rate*(10+a*10)/1000;if(t==FX_TREM)return s->fx_sync?division_frames(s->rate,s->bpm,a):s->rate/(1+a/10);return 1;}
static void weights(const Sampler *s,int *a,int *b){if(s->xy){*a=(s->x+100)/2;*b=(s->y+100)/2;if(*a+*b>100){int sum=*a+*b;*a=*a*100/sum;*b=100-*a;}}else{int depth=(s->y+100)/2;*a=(100-s->x)*depth/200;*b=depth-*a;}}
static int16_t fx_frame(Sampler *s,unsigned slot,FxState *f,int16_t x,unsigned period){return effect(f,s->fx[slot],x,s->rate,s->param[slot][0],s->param[slot][1],period);}
static int16_t wet_frame(Sampler *s,int16_t x,int a,int b,unsigned pa,unsigned pb){
    if(s->fx[0]==FX_FREEZE&&!a){s->state[0].hold_count=s->state[0].phase=0;}
    if(s->fx[1]==FX_FREEZE&&!b){s->state[1].hold_count=s->state[1].phase=0;}
    int16_t fa=a||s->fx[0]!=FX_FREEZE?fx_frame(s,0,&s->state[0],x,pa):x,fb=b||s->fx[1]!=FX_FREEZE?fx_frame(s,1,&s->state[1],x,pb):x;
    int32_t y=((100-a-b)*(int32_t)x+a*(int32_t)fa+b*(int32_t)fb)/100;
    for(unsigned i=0;i<s->rack&&i<PS_RACK_MAX;i++){s->rack_state[i]+=(y-s->rack_state[i])/4;y=s->rack_state[i];}return sat(y);
}
static int16_t soft_limit(int32_t v){int sign=v<0?-1:1;unsigned a=mag(v);if(a>26000)a=26000+(unsigned)((uint64_t)(a-26000)*6500/(a-26000+6500));return (int16_t)(sign*(int)a);}
static int16_t limit_input(Sampler *s,int32_t v){if(v>32767||v<-32768)s->clipping++;if(!s->limiter)return sat(v);if(mag(v)>26000)s->limited++;return soft_limit(v);}
bool ps_begin_take(Sampler *s){if(s->pending||s->recording||s->count>=PS_MAX_SAMPLES||s->bytes>=PS_POOL_BYTES)return false;size_t avail=(PS_POOL_BYTES-s->bytes)/2;size_t cap=(size_t)s->rate*PS_MAX_SECONDS;if(cap>avail)cap=avail;if(cap<2)return false;int16_t *p=malloc(cap*2);if(!p)return false;free(s->take);s->take=p;s->take_len=0;s->take_cap=(uint32_t)cap;s->take_rate=s->rate;s->recording=true;return true;}
void ps_end_take(Sampler *s){if(s->recording){s->recording=false;s->pending=s->take_len>0;if(!s->pending){free(s->take);s->take=NULL;}}}
void ps_capture(Sampler *s,const int16_t *pcm,size_t n){int raw=0,peak=0,wpeak=0,a,b;weights(s,&a,&b);unsigned pa=period_for(s,0),pb=period_for(s,1);for(size_t i=0;i<n;i++){unsigned r=mag(pcm[i]);if(r>=32760)s->raw_clipping++;if((int)r>raw)raw=r;int32_t v=(int32_t)pcm[i]*(int)s->gain/100;int16_t dry=limit_input(s,v),wet=wet_frame(s,dry,a,b,pa,pb);if((int)mag(dry)>peak)peak=mag(dry);if((int)mag(wet)>wpeak)wpeak=mag(wet);s->scope[s->scope_write++%512]=wet;
    if(s->recording){s->take[s->take_len++]=s->wet?wet:dry;if(s->take_len==s->take_cap)ps_end_take(s);}
    if(s->monitor!=MON_OFF){if(s->mon_count==PS_MON_CAP){s->mon_read=(s->mon_read+1)%PS_MON_CAP;s->mon_count--;s->fifo_overflow++;}s->monitor_fifo[(s->mon_read+s->mon_count)%PS_MON_CAP]=s->monitor==MON_WET?wet:dry;s->mon_count++;}
    }if(n){s->raw_peak=raw;s->input_peak=peak;s->wet_peak=wpeak;}}
void ps_grid(Sample *p,unsigned bars){if(!p||p->end<=p->start)return;unsigned max=(p->end-p->start)/4;if(max>PS_MAX_BEATS/4)max=PS_MAX_BEATS/4;if(!max){p->bars=0;return;}p->bars=(unsigned)clamp((int)bars,1,(int)max);unsigned n=p->bars*4;for(unsigned i=0;i<=n;i++)p->marks[i]=p->start+(uint32_t)(((uint64_t)(p->end-p->start)*i)/n);}
void ps_trim(Sample *p,uint32_t start,uint32_t end){if(!p||!p->frames)return;if(start>=p->frames)start=p->frames-1;if(end>p->frames)end=p->frames;if(end<=start)end=start+1;if(p->frames>=4&&end-start<4){if(start+4<=p->frames)end=start+4;else{end=p->frames;start=end-4;}}if(start==p->start&&end==p->end)return;p->start=start;p->end=end;p->mapped=false;ps_grid(p,p->bars?p->bars:1);}
bool ps_trim_preserve(Sample *p,uint32_t start,uint32_t end){
    if(!p||!p->frames||start>=end||end>p->frames)return false;
    bool anchored=p->mapped||p->bars>1;
    if(p->bars==1&&!anchored)for(unsigned i=0;i<=4;i++)if(p->marks[i]!=p->start+(uint32_t)((uint64_t)(p->end-p->start)*i/4)){anchored=true;break;}
    if(!anchored||!p->bars){ps_trim(p,start,end);return true;}
    unsigned n=p->bars*4;if(start>=p->marks[1]||end<=p->marks[n-1]||end-start<n)return false;
    p->start=start;p->end=end;
    if(p->marks[0]<start)p->marks[0]=start;
    if(p->marks[n]>end)p->marks[n]=end;
    return true;
}
void ps_normalize_live(Sample *p,bool enabled){
    if(!p)return;
    p->edit.gain=PS_GAIN_ONE;if(!enabled)return;
    unsigned peak=0;uint32_t a=p->start,b=p->end;
    for(uint32_t i=a;i<b;i++){unsigned v=mag(p->pcm[i]);if(v>peak)peak=v;}
    if(peak){uint64_t g=30000ULL*PS_GAIN_ONE/peak;p->edit.gain=(uint32_t)(g>PS_GAIN_MAX?PS_GAIN_MAX:g);}
}
uint32_t ps_nearest_zero(const Sample *p,uint32_t frame,unsigned radius){
    if(!p||!p->frames)return frame;
    uint32_t best=frame;unsigned dmin=radius+1;
    uint32_t a=frame>radius?frame-radius:0,b=frame+radius;if(b>=p->frames)b=p->frames-1;
    if(a>=p->frames)return frame;
    for(uint32_t i=a;i<=b;i++){int v=p->pcm[i],prev=i?p->pcm[i-1]:v;unsigned d=i>frame?i-frame:frame-i;
        if((v==0||(i&&((prev<0&&v>=0)||(prev>0&&v<=0))))&&d<dmin){dmin=d;best=i;}}
    return best;
}
bool ps_marker(Sample *p,unsigned marker,uint32_t frame){unsigned n=p->bars*4;if(!n||marker>n)return false;uint32_t lo=marker?p->marks[marker-1]+1:p->start;uint32_t hi=marker<n?p->marks[marker+1]-1:p->end;if(lo>hi)return false;if(frame<lo)frame=lo;if(frame>hi)frame=hi;p->marks[marker]=frame;return true;}
bool ps_grid_marker(Sample *p,unsigned marker,uint32_t frame){unsigned n=p->bars*4;if(!n||marker>n||p->end-p->start<n)return false;uint32_t a=p->marks[0],z=p->marks[n],span=z-a;if(marker==0){if(frame<p->start)frame=p->start;if(frame>p->end-n)frame=p->end-n;a=frame;if(span>p->end-a)span=p->end-a;}else{uint64_t raw=frame>a?((uint64_t)(frame-a)*n)/marker:0;span=raw>p->end-a?p->end-a:(uint32_t)raw;if(span<n)span=n;}for(unsigned i=0;i<=n;i++)p->marks[i]=a+(uint32_t)((uint64_t)span*i/n);return true;}
static bool append_owned(Sampler *s,unsigned id,int16_t *pcm,uint32_t n,unsigned rate){if(!pcm||!n||!valid_rate(rate)||n>rate*PS_MAX_SECONDS||s->count==PS_MAX_SAMPLES||s->bytes+n*2u>PS_POOL_BYTES)return false;Sample *p=&s->pool[s->count++];memset(p,0,sizeof *p);p->pcm=pcm;p->id=id;p->rate=rate;p->frames=n;p->end=n;p->edit.gain=PS_GAIN_ONE;ps_grid(p,1);s->bytes+=n*2u;return true;}
bool ps_add_copy(Sampler *s,unsigned id,const int16_t *pcm,uint32_t n,unsigned rate){if(!n||!valid_rate(rate)||n>rate*PS_MAX_SECONDS||s->count==PS_MAX_SAMPLES||s->bytes+n*2u>PS_POOL_BYTES)return false;int16_t *d=malloc(n*2u);if(!d)return false;memcpy(d,pcm,n*2u);if(!append_owned(s,id,d,n,rate)){free(d);return false;}return true;}
void ps_select(Sampler *s,int i,bool audition){s->preview_ramp=(VoiceRamp){0};if(i>=0&&(unsigned)i<s->count){s->selected=i;s->preview=audition;s->preview_pos=(uint64_t)s->pool[i].start<<16;s->preview_beat=0;s->last_click_beat=UINT64_MAX;s->click_left=0;}else{s->selected=-1;s->preview=false;}}
bool ps_assign(Sampler *s,unsigned i){if(i>=4||s->selected<0||(unsigned)s->selected>=s->count)return false;s->track[i].ramp=(VoiceRamp){0};s->track[i].sample=s->selected;s->track[i].enabled=true;s->track[i].free_pos=0;s->track[i].grain_ready=s->track[i].tape_ready=false;return true;}
void ps_start(Sampler *s){s->beat=0;for(unsigned i=0;i<4;i++){s->track[i].ramp=(VoiceRamp){0};s->track[i].free_pos=0;s->track[i].grain_ready=s->track[i].tape_ready=false;}s->playing=true;s->preview=false;s->last_click_beat=UINT64_MAX;s->click_left=0;}
static int32_t interpolate(const Sample *p,uint32_t pos,uint32_t end,uint16_t frac){uint32_t next=pos+1<end?pos+1:pos;return p->pcm[pos]+(int32_t)(((int64_t)(p->pcm[next]-p->pcm[pos])*frac)>>16);}
uint32_t ps_fade_weight(uint32_t q,unsigned curve){
    if(q>=PS_GAIN_ONE)return PS_GAIN_ONE;
    if(curve==1){uint64_t z=(uint64_t)q*q>>16;return (uint32_t)(z*(3u*PS_GAIN_ONE-2u*q)>>16);}
    if(curve==2){static const uint32_t sine[]={0,6424,12785,19024,25080,30893,36410,41576,46341,50660,54491,57798,60547,62714,64277,65220,65536};unsigned i=q>>12,f=q&4095;return sine[i]+((sine[i+1]-sine[i])*f>>12);}
    return q;
}
uint32_t ps_envelope(const Sample *p,uint32_t pos,uint32_t lo,uint32_t hi){
    if(hi<=lo||pos<lo||pos>=hi)return 0;
    unsigned a=p->edit.fade_in*p->rate/1000,b=p->edit.fade_out*p->rate/1000,len=hi-lo;
    if(a>len)a=len;
    if(b>len)b=len;
    uint32_t g=PS_GAIN_ONE;
    if(a&&pos-lo<a)g=ps_fade_weight((uint32_t)((uint64_t)(pos-lo)*PS_GAIN_ONE/a),p->edit.curve);
    if(b&&hi-1-pos<b){uint32_t w=ps_fade_weight((uint32_t)((uint64_t)(hi-1-pos)*PS_GAIN_ONE/b),p->edit.curve);g=(uint32_t)((uint64_t)g*w>>16);}
    return g;
}
uint32_t ps_source_head(const Sample *p,uint32_t pos,uint32_t lo,uint32_t hi){return p->edit.reverse&&hi>lo&&pos>=lo&&pos<hi?hi-1-(pos-lo):pos;}
static int32_t raw_voice(const Sample *p,uint64_t q,uint32_t lo,uint32_t hi,uint32_t end){
    if(p->edit.reverse){uint64_t z=(uint64_t)(hi-1)<<16,off=q-((uint64_t)lo<<16);q=off>z-((uint64_t)lo<<16)?(uint64_t)lo<<16:z-off;end=hi;}
    return interpolate(p,(uint32_t)(q>>16),end,(uint16_t)q);
}
/* Length-preserving mirrored seam blend, not a time-shortening overlap. Both sides
   converge on the same average of the boundary samples; phase stays unchanged. */
static int32_t voice_read(const Sample *p,uint64_t q,uint32_t lo,uint32_t hi,uint32_t end){
    uint32_t pos=q>>16;int32_t v=raw_voice(p,q,lo,hi,end);
    if(p->edit.seam&&hi-lo>=2){unsigned n=p->edit.seam*p->rate/1000;if(n>(hi-lo)/2)n=(hi-lo)/2;
        if(n&&(pos-lo<n||hi-1-pos<n)){bool head=pos-lo<n;uint32_t d=head?pos-lo:hi-1-pos,other=head?hi-1-d:lo+d;
            uint32_t w=(uint32_t)((uint64_t)(n-d)*32768/n);int32_t v2=raw_voice(p,(uint64_t)other<<16,lo,hi,hi);v=(int32_t)(((int64_t)v*(PS_GAIN_ONE-w)+(int64_t)v2*w)>>16);}}
    if(p->edit.fade_in||p->edit.fade_out)v=(int32_t)((int64_t)v*ps_envelope(p,pos,lo,hi)>>16);
    if(p->edit.gain!=PS_GAIN_ONE)v=(int32_t)((int64_t)v*p->edit.gain>>16);
    return sat(v);
}
/* Reflected marker intervals retain their true reversed durations. */
static uint32_t boundary(const Sample *p,unsigned k,unsigned first,unsigned count){
    if(!p->edit.reverse)return p->marks[first+k];
    return p->marks[first]+p->marks[first+count]-p->marks[first+count-k];
}
void ps_stop_preview(Sampler *s){if(s->selected>=0&&(unsigned)s->selected<s->count){Sample *p=&s->pool[s->selected];s->preview_pos=(uint64_t)(s->preview_mapped&&p->bars?p->marks[(s->preview_bar<p->bars?s->preview_bar:0)*4]:p->start)<<16;}s->preview=false;s->preview_beat=0;s->preview_ramp=(VoiceRamp){0};}
static uint64_t pitch_q16(int semitones){
    static const unsigned ratio[]={65536,69433,73562,77936,82570,87480,92682,98193,104032,110218,116772,123715};
    int st=clamp(semitones,PS_PITCH_MIN,PS_PITCH_MAX),oct=st/12,rem=st%12;if(rem<0){rem+=12;oct--;}
    return oct<0?ratio[rem]>>(-oct):(uint64_t)ratio[rem]<<oct;
}
/* A short dezipper on metadata/transport changes. Render runs on the same thread as
   touch edits, so a change is applied between generated audio blocks. This avoids
   an instantaneous jump to a new sample value without restarting other voices. */
static void ramp_begin(VoiceRamp *r,unsigned rate){if(r->valid){r->from=r->last;r->left=rate/200+1;}}
static int32_t ramp_frame(VoiceRamp *r,int32_t v,unsigned rate){if(r->left){unsigned n=rate/200+1;if(r->left>n)r->left=n;v=(int32_t)(((int64_t)r->from*r->left+(int64_t)v*(n-r->left))/n);r->left--;}r->last=v;r->valid=true;return v;}
void ps_smooth_track(Sampler *s,unsigned i){if(i<4)ramp_begin(&s->track[i].ramp,s->rate);}
void ps_smooth_sample(Sampler *s,int sample_index){if(sample_index<0||(unsigned)sample_index>=s->count)return;if(s->preview&&s->selected==sample_index)ramp_begin(&s->preview_ramp,s->rate);for(unsigned i=0;i<4;i++)if(s->track[i].sample==sample_index){ramp_begin(&s->track[i].ramp,s->rate);s->track[i].grain_ready=false;}}
static void route_frame(int32_t v,unsigned route,int a,int b,int32_t *dry,int32_t *ba,int32_t *bb){int wa=(route&1)?a:0,wb=(route&2)?b:0;*dry+=v*(100-wa-wb)/100;*ba+=v*wa/100;*bb+=v*wb/100;}
static uint64_t phase_wrap(uint64_t beat,int64_t offset,uint64_t period){int64_t ph=(int64_t)(beat%period)-offset;ph%=(int64_t)period;if(ph<0)ph+=period;return (uint64_t)ph;}
static uint64_t mapped_q16(const Sample *p,uint64_t ph){unsigned k=(unsigned)(ph>>32);uint32_t a=boundary(p,k,0,p->bars*4),e=boundary(p,k+1,0,p->bars*4);return ((uint64_t)a<<16)+(((uint64_t)(e-a)*(uint32_t)ph)>>16);}
static uint64_t wrap_pos(int64_t q,uint64_t lo,uint64_t hi){int64_t len=(int64_t)(hi-lo);if(q>=(int64_t)lo&&q<(int64_t)hi)return (uint64_t)q;q=(q-(int64_t)lo)%len;if(q<0)q+=len;return lo+(uint64_t)q;}
/* Two 20 ms overlapping grains. Natural-rate grain readers preserve local pitch;
   mapped anchors advance on the session clock. Experimental, not phase-vocoder quality. */
static int32_t stretch_frame(Sampler *s,Track *tr,const Sample *p,uint64_t ph,uint64_t period,uint64_t step){unsigned hop=s->rate/100;if(!hop)hop=1;uint64_t lo=(uint64_t)p->marks[0]<<16,hi=(uint64_t)p->marks[p->bars*4]<<16;if(hi<=lo)return 0;
    if(!tr->grain_ready||tr->grain_tick>=hop){uint64_t anchor=mapped_q16(p,(ph+s->beat_step*hop)%period);tr->grain[0]=tr->grain_ready?tr->grain[1]:mapped_q16(p,ph);tr->grain[1]=wrap_pos((int64_t)anchor-(int64_t)(step*hop),lo,hi);tr->grain_tick=0;tr->grain_ready=true;}
    for(unsigned j=0;j<2;j++){tr->grain[j]=wrap_pos((int64_t)tr->grain[j],lo,hi);}
    int32_t v0=voice_read(p,tr->grain[0],lo>>16,hi>>16,hi>>16);int32_t v1=voice_read(p,tr->grain[1],lo>>16,hi>>16,hi>>16);unsigned t=tr->grain_tick++;tr->grain[0]+=step;tr->grain[1]+=step;tr->head=ps_source_head(p,(uint32_t)(mapped_q16(p,ph)>>16),lo>>16,hi>>16);return (v0*(int)(hop-t)+v1*(int)t)/(int)hop;
}
static void sync_bus_phase(Sampler *s,unsigned slot,unsigned d,uint64_t clock){if(!s->fx_sync)return;FxType t=s->fx[slot];if(t!=FX_GATE&&t!=FX_REPEAT&&t!=FX_REVERSE&&t!=FX_TREM)return;unsigned j=division_index(s->param[slot][0]),num=div_num[j]*(t==FX_REPEAT?2u:1u),den=div_den[j];uint64_t cyc=((uint64_t)num<<32),q=(clock%cyc)*den/num;unsigned period=t==FX_REPEAT?2*(d>=PS_DELAY_CAP/2?PS_DELAY_CAP/2:d):t==FX_REVERSE&&d>=PS_DELAY_CAP/2?PS_DELAY_CAP/2:d;if(period<2)period=2;unsigned pos=(unsigned)(((uint64_t)(uint32_t)q*period)>>32);s->bus_state[slot].phase=pos?pos-1:period-1;}
void ps_render(Sampler *s,int16_t *out,size_t n){
    Sample *preview=s->preview&&s->selected>=0&&(unsigned)s->selected<s->count?&s->pool[s->selected]:NULL;
    uint64_t advance=preview?((uint64_t)preview->rate<<16)/s->rate:0;
    int a,b;weights(s,&a,&b);unsigned pa=period_for(s,0),pb=period_for(s,1);uint64_t local[4]={0},period[4]={0},step[4]={0},slice[4]={0},free_shift[4]={0},free_len[4]={0},clock_step[4]={0};bool use_bus[2]={false,false};Sample *samples[4]={0};
    for(unsigned t=0;t<4;t++){Track *tr=&s->track[t];if(tr->sample<0||(unsigned)tr->sample>=s->count)continue;Sample *p=samples[t]=&s->pool[tr->sample];step[t]=pitch_q16(tr->pitch)*p->rate/s->rate;slice[t]=pitch_q16(tr->pitch)*p->rate*60/s->bpm;period[t]=(uint64_t)p->bars*4<<32;int64_t offset=(int64_t)tr->nudge_ms*s->bpm*(int64_t)PS_Q32/60000;if(period[t]){bool rate_mode=tr->mode==MODE_TAPE&&tr->pitch!=0;
        if(rate_mode){if(!tr->tape_ready)tr->tape_phase=s->beat%period[t];tr->tape_phase%=period[t];tr->tape_ready=true;clock_step[t]=s->beat_step*pitch_q16(tr->pitch)>>16;local[t]=phase_wrap(tr->tape_phase,offset,period[t]);}
        else{tr->tape_ready=false;clock_step[t]=s->beat_step;local[t]=phase_wrap(s->beat,offset,period[t]);}}free_len[t]=(uint64_t)(p->end-p->start)<<16;if(free_len[t]){int64_t shift=(int64_t)tr->nudge_ms*p->rate*65536/1000;free_shift[t]=phase_wrap(0,shift,free_len[t]);tr->free_pos%=free_len[t];}if(s->playing&&tr->enabled){use_bus[0]|=(tr->route&1)!=0;use_bus[1]|=(tr->route&2)!=0;}}
    if(preview){use_bus[0]|=(s->preview_route&1)!=0;use_bus[1]|=(s->preview_route&2)!=0;}
    int peak=0;
    for(size_t i=0;i<n;i++){
        int32_t mix=0,mon=0,pv=0,ba=0,bb=0,pba=0,pbb=0;unsigned click_beat=0;bool clock_running=false;uint64_t fx_clock=s->playing?s->beat:s->preview_beat;
        if(s->monitor!=MON_OFF){if(s->mon_count){mon=(int32_t)s->monitor_fifo[s->mon_read]*(int)s->monitor_volume/100;s->mon_read=(s->mon_read+1)%PS_MON_CAP;s->mon_count--;}else s->fifo_missing++;}
        if(preview){int32_t v;
            if(s->preview_mapped&&preview->bars){unsigned bar=s->preview_bar<preview->bars?s->preview_bar:preview->bars-1;unsigned beat=(unsigned)(s->preview_beat>>32);unsigned k=beat%4;uint32_t a0=boundary(preview,k,bar*4,4),e=boundary(preview,k+1,bar*4,4);uint64_t q=(uint64_t)(e-a0)*(uint32_t)s->preview_beat;uint32_t pos=a0+(uint32_t)(q>>32);v=voice_read(preview,((uint64_t)pos<<16)+(uint16_t)(q>>16),preview->marks[bar*4],preview->marks[bar*4+4],e);s->preview_pos=((uint64_t)pos<<16)+(uint16_t)(q>>16);click_beat=beat;clock_running=true;s->preview_beat+=s->beat_step;
            }else{uint64_t start=(uint64_t)preview->start<<16,end=(uint64_t)preview->end<<16,len=end-start;if(s->preview_pos<start||s->preview_pos>=end)s->preview_pos=start;v=voice_read(preview,s->preview_pos,preview->start,preview->end,preview->end);s->preview_pos+=advance;if(s->preview_pos>=end)s->preview_pos=start+(s->preview_pos-start)%len;}
            v=ramp_frame(&s->preview_ramp,v,s->rate);route_frame(v*(int)s->preview_volume/100,s->preview_route,a,b,&pv,&pba,&pbb);
        }
        if(s->playing){unsigned beat=(unsigned)(s->beat>>32);for(unsigned t=0;t<4;t++){Track *tr=&s->track[t];Sample *p=samples[t];if(!p)continue;uint32_t pos=0,e;uint16_t frac;int32_t v=0;
            if(tr->mode==MODE_FREE){uint64_t len=free_len[t];if(!len)continue;uint64_t q=tr->free_pos+free_shift[t];if(q>=len)q-=len;pos=p->start+(uint32_t)(q>>16);frac=(uint16_t)q;e=p->end;tr->free_pos+=step[t];if(tr->free_pos>=len)tr->free_pos%=len;if(tr->enabled)v=voice_read(p,((uint64_t)pos<<16)|frac,p->start,p->end,e);tr->head=ps_source_head(p,pos,p->start,p->end);}
            else {if(!period[t])continue;uint64_t ph=local[t];local[t]+=clock_step[t];if(local[t]>=period[t])local[t]-=period[t];if(tr->tape_ready){tr->tape_phase+=clock_step[t];if(tr->tape_phase>=period[t])tr->tape_phase-=period[t];}if(!tr->enabled){tr->grain_ready=false;tr->ramp.valid=false;tr->ramp.left=0;tr->head=ps_source_head(p,(uint32_t)(mapped_q16(p,ph)>>16),p->marks[0],p->marks[p->bars*4]);continue;}if(tr->mode==MODE_STRETCH){v=stretch_frame(s,tr,p,ph,period[t],step[t]);}
            else{unsigned k=(unsigned)(ph>>32);uint32_t start=boundary(p,k,0,p->bars*4);e=boundary(p,k+1,0,p->bars*4);uint64_t q=tr->mode==MODE_SLICE?(slice[t]*((uint32_t)ph>>16))>>16:((uint64_t)(e-start)*(uint32_t)ph)>>16;pos=start+(uint32_t)(q>>16);frac=(uint16_t)q;if(pos<e){v=voice_read(p,((uint64_t)pos<<16)|frac,p->marks[0],p->marks[p->bars*4],e);if(tr->mode==MODE_SLICE){unsigned ramp=p->rate/500+1;unsigned edge=e-pos<pos-start+1?e-pos:pos-start+1;if(edge<ramp)v=v*(int)edge/(int)ramp;}}else pos=e-1;tr->head=ps_source_head(p,pos,p->marks[0],p->marks[p->bars*4]);}}
            if(tr->enabled){v=ramp_frame(&tr->ramp,v,s->rate);route_frame(v*(int)tr->volume/100,tr->route,a*(int)tr->send/100,b*(int)tr->send/100,&mix,&ba,&bb);}else{tr->ramp.valid=false;tr->ramp.left=0;}
        }click_beat=beat;clock_running=true;s->beat+=s->beat_step;}
        if(clock_running&&s->metronome){if(s->last_click_beat!=click_beat){s->last_click_beat=click_beat;s->click_left=s->rate/60;}if(s->click_left){unsigned p=s->rate/(click_beat%4==0?1760:880);mix+=((s->click_left%p)<p/2?2000:-2000);s->click_left--;}}
        int32_t bus=0;if(use_bus[0]){if(clock_running)sync_bus_phase(s,0,pa,fx_clock);if(s->fx[0]==FX_FREEZE&&!a)s->bus_state[0].hold_count=s->bus_state[0].phase=0;else bus+=fx_frame(s,0,&s->bus_state[0],soft_limit(ba*(int)s->master_volume/100+pba),pa);}if(use_bus[1]){if(clock_running)sync_bus_phase(s,1,pb,fx_clock);if(s->fx[1]==FX_FREEZE&&!b)s->bus_state[1].hold_count=s->bus_state[1].phase=0;else bus+=fx_frame(s,1,&s->bus_state[1],soft_limit(bb*(int)s->master_volume/100+pbb),pb);}
        int32_t sum=mon+pv+mix*(int)s->master_volume/100+bus;if(mag(sum)>26000)s->output_limited++;int16_t v=soft_limit(sum);if((int)mag(v)>peak)peak=mag(v);out[2*i]=out[2*i+1]=v;
    }s->output_peak=peak;
}
/* WAVs intentionally restricted to our own canonical little-endian PCM16 mono header. */
static void put16(uint8_t *p,unsigned x){p[0]=(uint8_t)x;p[1]=(uint8_t)(x>>8);}
static void put32(uint8_t *p,uint32_t x){put16(p,x);put16(p+2,x>>16);}
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static bool path_for(char *p,size_t n,const char *folder,unsigned id,const char *ext){int r=snprintf(p,n,"%s/TAKE%04u.%s",folder,id,ext);return r>0&&(size_t)r<n;}
static bool exists(const char *p){struct stat st;return stat(p,&st)==0;}
static unsigned next_id(const char *folder){static const char *exts[]={"wav","tmp","map","mbak","mnew"};char path[256];for(unsigned id=1;id<=9999;id++){bool used=false;for(unsigned j=0;j<sizeof exts/sizeof exts[0];j++){if(!path_for(path,sizeof path,folder,id,exts[j]))return 0;if(exists(path)){used=true;break;}}if(!used)return id;}return 0;}
static bool write_wav(const char *p,const int16_t *pcm,uint32_t n,unsigned rate){uint8_t h[44]={0};memcpy(h,"RIFF",4);put32(h+4,36+n*2);memcpy(h+8,"WAVEfmt ",8);put32(h+16,16);put16(h+20,1);put16(h+22,1);put32(h+24,rate);put32(h+28,rate*2);put16(h+32,2);put16(h+34,16);memcpy(h+36,"data",4);put32(h+40,n*2);FILE *f=fopen(p,"wb");if(!f)return false;bool ok=fwrite(h,1,44,f)==44&&fwrite(pcm,2,n,f)==n;return fclose(f)==0&&ok;}
bool ps_save_take(Sampler *s,const char *folder){if(!s->pending||!s->take||!s->take_len||s->count==PS_MAX_SAMPLES)return false;char p[256],tmp[256];unsigned id=next_id(folder);if(!id||!path_for(p,sizeof p,folder,id,"wav")||!path_for(tmp,sizeof tmp,folder,id,"tmp"))return false;int16_t *take=malloc(s->take_len*2u);if(!take)return false;memcpy(take,s->take,s->take_len*2u);if(!write_wav(tmp,take,s->take_len,s->take_rate)||rename(tmp,p)!=0){remove(tmp);free(take);return false;}if(!append_owned(s,id,take,s->take_len,s->take_rate)){remove(p);free(take);return false;}free(s->take);s->take=NULL;s->take_len=s->take_cap=0;s->pending=false;ps_select(s,(int)s->count-1,false);return true;}
static bool write_edit(FILE *f,const SampleEdit *e){return fprintf(f,"PSEDIT1 %u %u %u %u %u %u\n",e->gain,e->fade_in,e->fade_out,e->seam,e->curve,(unsigned)e->reverse)>0;}
static bool read_edit(FILE *f,SampleEdit *e){unsigned gain,fi,fo,seam,curve,rev;if(fscanf(f," %u %u %u %u %u %u",&gain,&fi,&fo,&seam,&curve,&rev)!=6||gain==0||gain>PS_GAIN_MAX||fi>PS_FADE_MAX||fo>PS_FADE_MAX||seam>PS_FADE_MAX||curve>=PS_CURVES||rev>1)return false;
    *e=(SampleEdit){.gain=gain,.fade_in=fi,.fade_out=fo,.seam=seam,.curve=curve,.reverse=rev};return true;}
bool ps_save_map(Sample *p,const char *folder){if(!p->bars)return false;char file[256],tmp[256],bak[256];if(!path_for(file,sizeof file,folder,p->id,"map")||!path_for(tmp,sizeof tmp,folder,p->id,"mnew")||!path_for(bak,sizeof bak,folder,p->id,"mbak"))return false;FILE *f=fopen(tmp,"wb");if(!f)return false;bool ok=fprintf(f,"PSMAP1 %u %u %u %u\n",(unsigned)p->frames,(unsigned)p->start,(unsigned)p->end,p->bars)>0;for(unsigned i=0;i<=p->bars*4&&ok;i++)ok=fprintf(f,"%u\n",(unsigned)p->marks[i])>0;if(ok)ok=write_edit(f,&p->edit);ok=fclose(f)==0&&ok;if(!ok){remove(tmp);return false;}bool old=exists(file);if(old){if(exists(bak)&&remove(bak)!=0)return false;if(rename(file,bak)!=0)return false;}if(rename(tmp,file)!=0){if(old)rename(bak,file);return false;}p->mapped=true;return true;}
static void read_map(Sample *p,const char *folder){char path[256];if(!path_for(path,sizeof path,folder,p->id,"map"))return;FILE *f=fopen(path,"rb");if(!f&&path_for(path,sizeof path,folder,p->id,"mbak"))f=fopen(path,"rb");if(!f)return;unsigned frames,a,b,bars;uint32_t m[PS_MAX_BEATS+1];bool ok=fscanf(f,"PSMAP1 %u %u %u %u",&frames,&a,&b,&bars)==4&&frames==p->frames&&a<b&&b<=frames&&bars<=PS_MAX_BEATS/4&&bars>0;for(unsigned i=0;ok&&i<=bars*4;i++){unsigned v=0;ok=fscanf(f,"%u",&v)==1&&v>=a&&v<=b&&(!i||v>m[i-1]);m[i]=v;}SampleEdit edit={.gain=PS_GAIN_ONE};char tag[16];if(ok&&fscanf(f,"%15s",tag)==1)ok=!strcmp(tag,"PSEDIT1")&&read_edit(f,&edit);fclose(f);if(ok){p->edit=edit;p->mapped=true;p->start=a;p->end=b;p->bars=bars;memcpy(p->marks,m,(bars*4+1)*sizeof *m);}}
static bool read_wav(Sampler *s,const char *folder,unsigned id){char path[256];if(!path_for(path,sizeof path,folder,id,"wav"))return false;FILE *f=fopen(path,"rb");if(!f)return false;uint8_t h[44];bool ok=fread(h,1,44,f)==44;unsigned rate=0,n=0;if(ok){rate=get32(h+24);n=get32(h+40)/2;ok=!memcmp(h,"RIFF",4)&&!memcmp(h+8,"WAVEfmt ",8)&&get32(h+16)==16&&h[20]==1&&!h[21]&&h[22]==1&&!h[23]&&h[34]==16&&!h[35]&&!memcmp(h+36,"data",4)&&!(get32(h+40)&1)&&valid_rate(rate)&&n&&n<=rate*PS_MAX_SECONDS&&s->bytes+n*2u<=PS_POOL_BYTES&&s->count<PS_MAX_SAMPLES;}
    int16_t *d=ok?malloc(n*2u):NULL;if(d)ok=fread(d,2,n,f)==n;else ok=false;fclose(f);if(ok&&append_owned(s,id,d,n,rate)){read_map(&s->pool[s->count-1],folder);return true;}free(d);return false;}
static int cmp_id(const void *a,const void *b){const unsigned x=*(const unsigned*)a,y=*(const unsigned*)b;return x>y?1:x<y?-1:0;}
bool ps_load_pool(Sampler *s,const char *folder){if(s->count||s->recording||s->pending)return false;DIR *dir=opendir(folder);if(!dir)return false;unsigned ids[PS_MAX_SAMPLES],n=0;struct dirent *e;while((e=readdir(dir))){unsigned id;char tail;if(strlen(e->d_name)==12&&sscanf(e->d_name,"TAKE%4u.wav%c",&id,&tail)==1&&id&&id<=9999&&!strcmp(e->d_name+8,".wav")){if(n<PS_MAX_SAMPLES)ids[n++]=id;else{unsigned max=0;for(unsigned i=1;i<n;i++)if(ids[i]>ids[max])max=i;if(id<ids[max])ids[max]=id;}}}closedir(dir);qsort(ids,n,sizeof *ids,cmp_id);bool ok=true;for(unsigned i=0;i<n;i++)if(!read_wav(s,folder,ids[i]))ok=false;if(s->count)ps_select(s,0,false);return ok;}

/* Edited copies never overwrite the source WAV. */
static bool crop_copy(Sampler *s,const char *folder,bool normalize,bool preserve,unsigned first,unsigned count){
    if(s->recording||s->pending||s->selected<0||(unsigned)s->selected>=s->count||s->count>=PS_MAX_SAMPLES)return false;
    Sample *p=&s->pool[s->selected];uint32_t start=p->start,end=p->end;
    if(preserve){if(!count||first>=p->bars||count>p->bars-first)return false;start=p->marks[first*4];end=p->marks[(first+count)*4];}
    uint32_t n=end-start;if(!n||s->bytes+2u*n>PS_POOL_BYTES)return false;
    char path[256],tmp[256];unsigned id=next_id(folder);if(!id||!path_for(path,sizeof path,folder,id,"wav")||!path_for(tmp,sizeof tmp,folder,id,"tmp"))return false;
    int16_t *d=malloc(n*2u);if(!d)return false;memcpy(d,p->pcm+start,n*2u);if(normalize){unsigned peak=1;for(uint32_t i=0;i<n;i++)if(mag(d[i])>peak)peak=mag(d[i]);for(uint32_t i=0;i<n;i++)d[i]=sat((int32_t)d[i]*30000/(int)peak);}
    struct stat st;if(!write_wav(tmp,d,n,p->rate)||stat(tmp,&st)!=0||st.st_size!=(off_t)(44+2u*n)||rename(tmp,path)!=0){remove(tmp);free(d);return false;}if(!append_owned(s,id,d,n,p->rate)){remove(path);free(d);return false;}
    Sample *q=&s->pool[s->count-1];q->edit=p->edit;if(normalize)q->edit.gain=PS_GAIN_ONE;
    bool keep=preserve||(p->mapped&&p->bars&&p->marks[0]>=start&&p->marks[p->bars*4]<=end);
    if(keep){q->bars=preserve?count:p->bars;for(unsigned j=0;j<=q->bars*4;j++)q->marks[j]=p->marks[(preserve?first*4:0)+j]-start;}
    if((keep||q->edit.gain!=PS_GAIN_ONE||q->edit.reverse||q->edit.fade_in||q->edit.fade_out||q->edit.seam)&&q->bars&&!ps_save_map(q,folder)){
        char orphan[256];const char *exts[]={"map","mbak","mnew"};for(unsigned j=0;j<3;j++)if(path_for(orphan,sizeof orphan,folder,id,exts[j]))remove(orphan);remove(path);free(q->pcm);memset(q,0,sizeof *q);s->count--;s->bytes-=2u*n;return false;
    }ps_select(s,(int)s->count-1,false);return true;
}
bool ps_crop_copy(Sampler *s,const char *folder,bool normalize){return crop_copy(s,folder,normalize,false,0,0);}
bool ps_map_copy_range(Sampler *s,const char *folder,unsigned first,unsigned count){return crop_copy(s,folder,false,true,first,count);}
bool ps_map_copy(Sampler *s,const char *folder){if(s->selected<0||(unsigned)s->selected>=s->count)return false;return ps_map_copy_range(s,folder,0,s->pool[s->selected].bars);}

static bool session_paths(const char *folder,char *path,char *tmp){int a=snprintf(path,256,"%s/session1.txt",folder),b=snprintf(tmp,256,"%s/session1.new",folder);return a>0&&a<256&&b>0&&b<256;}
bool ps_save_session(const Sampler *s,const char *folder){char path[256],tmp[256];if(!session_paths(folder,path,tmp))return false;FILE *f=fopen(tmp,"wb");if(!f)return false;bool ok=fprintf(f,"PSSESSION2 %u %u %u %u %u %u %u %d %d %u %u %u %u %u\n",s->bpm,s->master_volume,s->preview_volume,s->monitor_volume,s->gain,s->fx_sync,s->xy,s->x,s->y,s->hold,s->preview_route,s->metronome,s->limiter,s->wet)>0;
    for(unsigned i=0;i<2&&ok;i++)ok=fprintf(f,"%u %u %u\n",s->fx[i],s->param[i][0],s->param[i][1])>0;
    for(unsigned i=0;i<4&&ok;i++){const Track *t=&s->track[i];const Sample *p=t->sample>=0&&(unsigned)t->sample<s->count?&s->pool[t->sample]:NULL;ok=fprintf(f,"%u %u %u %d %d %u %u %u\n",p?p->id:0,t->volume,t->enabled,t->nudge_ms,t->pitch,t->mode,t->route,t->send)>0;if(p&&ok){ok=fprintf(f,"%u %u %u %u\n",p->frames,p->start,p->end,p->bars)>0;for(unsigned j=0;ok&&p->bars&&j<=p->bars*4;j++)ok=fprintf(f,"%u ",p->marks[j])>0;ok=ok&&fprintf(f,"\n")>0;}}
    if(ok){ok=fprintf(f,"PSEDITS1\n")>0;for(unsigned i=0;i<4&&ok;i++){const Track *t=&s->track[i];if(t->sample>=0&&(unsigned)t->sample<s->count)ok=write_edit(f,&s->pool[t->sample].edit);else ok=write_edit(f,&(SampleEdit){.gain=PS_GAIN_ONE});}}
    ok=fclose(f)==0&&ok;if(!ok){remove(tmp);return false;}char bak[256];int z=snprintf(bak,sizeof bak,"%s/session1.bak",folder);if(z<0||z>=256)return false;bool old=exists(path);if(old){if(exists(bak)&&remove(bak)!=0)return false;if(rename(path,bak)!=0)return false;}if(rename(tmp,path)!=0){if(old)rename(bak,path);return false;}return true;
}
typedef struct {uint32_t frames,start,end;unsigned bars;uint32_t marks[PS_MAX_BEATS+1];} MapSnapshot;
bool ps_load_session(Sampler *s,const char *folder){if(s->recording||s->pending)return false;char path[256],tmp[256];if(!session_paths(folder,path,tmp))return false;FILE *f=fopen(path,"rb");if(!f){int z=snprintf(path,sizeof path,"%s/session1.bak",folder);if(z<0||z>=256)return false;f=fopen(path,"rb");}if(!f)return false;
    unsigned bpm,master,pv,mv,gain,sync,xy,hold,pr,click,limiter,wet,fx[2],pa[2],pb[2];int x,y;Track tracks[4]={0};MapSnapshot maps[4]={0};bool ok=fscanf(f,"PSSESSION2 %u %u %u %u %u %u %u %d %d %u %u %u %u %u",&bpm,&master,&pv,&mv,&gain,&sync,&xy,&x,&y,&hold,&pr,&click,&limiter,&wet)==14&&bpm>=40&&bpm<=240&&master<=100&&pv<=100&&mv<=100&&gain<=3200&&sync<=1&&xy<=1&&x>=-100&&x<=100&&y>=-100&&y<=100&&hold<=1&&pr<=3&&click<=1&&limiter<=1&&wet<=1;
    for(unsigned i=0;i<2&&ok;i++)ok=fscanf(f,"%u %u %u",&fx[i],&pa[i],&pb[i])==3&&fx[i]<FX_COUNT&&pa[i]<=100&&pb[i]<=100;
    for(unsigned i=0;i<4&&ok;i++){unsigned id,vol,on,mode,route,send;int nudge,pitch;ok=fscanf(f,"%u %u %u %d %d %u %u %u",&id,&vol,&on,&nudge,&pitch,&mode,&route,&send)==8&&vol<=100&&on<=1&&nudge>=-2000&&nudge<=2000&&pitch>=PS_PITCH_MIN&&pitch<=PS_PITCH_MAX&&mode<MODE_COUNT&&route<=3&&send<=100;if(!ok)break;tracks[i].sample=-1;for(unsigned j=0;j<s->count;j++)if(s->pool[j].id==id)tracks[i].sample=(int)j;if(id&&tracks[i].sample<0){ok=false;break;}tracks[i].volume=vol;tracks[i].enabled=on&&id;tracks[i].nudge_ms=nudge;tracks[i].pitch=pitch;tracks[i].mode=mode;tracks[i].route=route;tracks[i].send=send;if(id){MapSnapshot *m=&maps[i];Sample *p=&s->pool[tracks[i].sample];ok=fscanf(f,"%u %u %u %u",&m->frames,&m->start,&m->end,&m->bars)==4&&m->frames==p->frames&&m->start<m->end&&m->end<=m->frames&&m->bars<=PS_MAX_BEATS/4&&(m->bars||m->end-m->start<4);for(unsigned j=0;ok&&m->bars&&j<=m->bars*4;j++)ok=fscanf(f,"%u",&m->marks[j])==1&&m->marks[j]>=m->start&&m->marks[j]<=m->end&&(!j||m->marks[j]>m->marks[j-1]);for(unsigned k=0;ok&&k<i;k++)if(tracks[k].sample==tracks[i].sample)ok=memcmp(m,&maps[k],sizeof *m)==0;}}
    SampleEdit edits[4]={0};bool has_edits=false;char tag[16];if(ok&&fscanf(f,"%15s",tag)==1){has_edits=true;ok=!strcmp(tag,"PSEDITS1");for(unsigned i=0;i<4&&ok;i++)ok=fscanf(f,"%15s",tag)==1&&!strcmp(tag,"PSEDIT1")&&read_edit(f,&edits[i]);for(unsigned i=0;i<4&&ok;i++)for(unsigned j=0;j<i&&ok;j++)if(tracks[i].sample>=0&&tracks[i].sample==tracks[j].sample){const SampleEdit *a=&edits[i],*b=&edits[j];ok=a->gain==b->gain&&a->fade_in==b->fade_in&&a->fade_out==b->fade_out&&a->seam==b->seam&&a->curve==b->curve&&a->reverse==b->reverse;}}
    fclose(f);if(!ok)return false;s->playing=false;ps_stop_preview(s);ps_set_monitor(s,MON_OFF);ps_tempo(s,bpm);s->master_volume=master;s->preview_volume=pv;s->monitor_volume=mv;s->gain=gain;s->fx_sync=sync;s->xy=xy;s->x=x;s->y=y;s->hold=hold;s->preview_route=pr;s->metronome=click;s->limiter=limiter;s->wet=wet;for(unsigned i=0;i<2;i++){ps_set_fx(s,i,(FxType)fx[i]);s->param[i][0]=pa[i];s->param[i][1]=pb[i];}for(unsigned i=0;i<4;i++){if(tracks[i].sample<0)continue;Sample *p=&s->pool[tracks[i].sample];MapSnapshot *m=&maps[i];bool changed=p->start!=m->start||p->end!=m->end||p->bars!=m->bars||memcmp(p->marks,m->marks,m->bars?(m->bars*4+1)*sizeof(uint32_t):0);if(changed)p->mapped=false;p->start=m->start;p->end=m->end;p->bars=m->bars;memcpy(p->marks,m->marks,sizeof p->marks);if(has_edits)p->edit=edits[i];}memcpy(s->track,tracks,sizeof tracks);s->beat=0;return true;
}
