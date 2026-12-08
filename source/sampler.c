#include "sampler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <limits.h>
const char *const ps_fx_names[FX_COUNT]={"DRY","FILTER","DELAY","DRIVE","CRUSH","TREM"};
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static int16_t sat(int32_t x){return (int16_t)clamp(x,-32768,32767);}
static unsigned mag(int x){return (unsigned)(x<0?-x:x);}
static bool valid_rate(unsigned rate){return rate==10910||rate==16360||rate==32730;}
static void recalc(Sampler *s){s->beat_step=((uint64_t)s->bpm<<32)/(60u*s->rate);}
void ps_init(Sampler *s,unsigned rate){memset(s,0,sizeof *s);s->rate=valid_rate(rate)?rate:16360;s->selected=-1;s->preview_volume=35;s->master_volume=50;s->monitor_volume=20;s->gain=100;s->wet=true;s->bpm=120;s->fx[0]=FX_FILTER;s->fx[1]=FX_DELAY;s->last_click_beat=UINT64_MAX;for(unsigned i=0;i<4;i++){s->track[i].sample=-1;s->track[i].volume=65;}recalc(s);}
void ps_dispose(Sampler *s){for(unsigned i=0;i<s->count;i++)free(s->pool[i].pcm);free(s->take);memset(s,0,sizeof *s);}
void ps_clear_monitor(Sampler *s){s->mon_read=s->mon_count=0;}
void ps_set_monitor(Sampler *s,Monitor mon){if(s->monitor!=mon)ps_clear_monitor(s);s->monitor=mon;}
bool ps_rate(Sampler *s,unsigned rate){if(s->recording||s->pending||!valid_rate(rate))return false;s->rate=rate;recalc(s);ps_clear_monitor(s);memset(s->state,0,sizeof s->state);memset(s->rack_state,0,sizeof s->rack_state);s->click_left=0;return true;}
void ps_tempo(Sampler *s,unsigned bpm){s->bpm=(unsigned)clamp((int)bpm,40,240);recalc(s);}
void ps_circle(Sampler *s,int x,int y,bool active){if(active){s->x=clamp(x,-100,100);s->y=clamp(y,-100,100);}else if(!s->hold)s->x=s->y=0;}
void ps_set_fx(Sampler *s,unsigned slot,FxType type){if(slot<2&&type<FX_COUNT){s->fx[slot]=type;memset(&s->state[slot],0,sizeof s->state[slot]);}}
static int16_t effect(FxState *f,FxType type,int16_t x,unsigned rate){
    switch(type){
    case FX_FILTER:f->low+=(x-f->low)/8;return (int16_t)f->low;
    case FX_DELAY:{unsigned d=rate/4;unsigned r=(f->write+PS_DELAY_CAP-d)%PS_DELAY_CAP;int v=f->delay[r];f->delay[f->write]=sat((int)x+v/3);f->write=(f->write+1)%PS_DELAY_CAP;return sat(x/2+v/2);}
    case FX_DRIVE:return sat((int32_t)x*3);
    case FX_CRUSH:if(!f->hold_count){f->held=(int16_t)((x/1024)*1024);f->hold_count=4;}f->hold_count--;return f->held;
    case FX_TREM:{unsigned p=rate/4;f->phase=(f->phase+1)%p;unsigned h=p/2;unsigned tri=f->phase<h?f->phase:p-f->phase;return (int16_t)((int32_t)x*(int)(20+80*tri/h)/100);}
    default:return x;
    }
}
static int16_t wet_frame(Sampler *s,int16_t x){int a,b;if(s->xy){a=(s->x+100)/2;b=(s->y+100)/2;if(a+b>100){int sum=a+b;a=a*100/sum;b=100-a;}}else{int depth=(s->y+100)/2;a=(100-s->x)*depth/200;b=depth-a;}
    int16_t fa=effect(&s->state[0],s->fx[0],x,s->rate),fb=effect(&s->state[1],s->fx[1],x,s->rate);
    int32_t y=((100-a-b)*(int32_t)x+a*(int32_t)fa+b*(int32_t)fb)/100;
    for(unsigned i=0;i<s->rack&&i<PS_RACK_MAX;i++){s->rack_state[i]+=(y-s->rack_state[i])/4;y=s->rack_state[i];}return sat(y);
}
bool ps_begin_take(Sampler *s){if(s->pending||s->recording||s->count>=PS_MAX_SAMPLES||s->bytes>=PS_POOL_BYTES)return false;size_t avail=(PS_POOL_BYTES-s->bytes)/2;size_t cap=(size_t)s->rate*PS_MAX_SECONDS;if(cap>avail)cap=avail;if(cap<2)return false;int16_t *p=malloc(cap*2);if(!p)return false;free(s->take);s->take=p;s->take_len=0;s->take_cap=(uint32_t)cap;s->take_rate=s->rate;s->recording=true;return true;}
void ps_end_take(Sampler *s){if(s->recording){s->recording=false;s->pending=s->take_len>0;if(!s->pending){free(s->take);s->take=NULL;}}}
void ps_capture(Sampler *s,const int16_t *pcm,size_t n){int peak=0,wpeak=0;for(size_t i=0;i<n;i++){int32_t v=(int32_t)pcm[i]*(int)s->gain/100;if(v>32767||v<-32768)s->clipping++;int16_t dry=sat(v),wet=wet_frame(s,dry);if((int)mag(dry)>peak)peak=mag(dry);if((int)mag(wet)>wpeak)wpeak=mag(wet);s->scope[s->scope_write++%512]=wet;
    if(s->recording){s->take[s->take_len++]=s->wet?wet:dry;if(s->take_len==s->take_cap)ps_end_take(s);}
    if(s->monitor!=MON_OFF){if(s->mon_count==PS_MON_CAP){s->mon_read=(s->mon_read+1)%PS_MON_CAP;s->mon_count--;s->fifo_overflow++;}s->monitor_fifo[(s->mon_read+s->mon_count)%PS_MON_CAP]=s->monitor==MON_WET?wet:dry;s->mon_count++;}
    }if(n){s->input_peak=peak;s->wet_peak=wpeak;}}
void ps_grid(Sample *p,unsigned bars){if(!p||p->end<=p->start)return;unsigned max=(p->end-p->start)/4;if(max>PS_MAX_BEATS/4)max=PS_MAX_BEATS/4;if(!max){p->bars=0;return;}p->bars=(unsigned)clamp((int)bars,1,(int)max);unsigned n=p->bars*4;for(unsigned i=0;i<=n;i++)p->marks[i]=p->start+(uint32_t)(((uint64_t)(p->end-p->start)*i)/n);}
void ps_trim(Sample *p,uint32_t start,uint32_t end){if(!p||!p->frames)return;if(start>=p->frames)start=p->frames-1;if(end>p->frames)end=p->frames;if(end<=start)end=start+1;if(p->frames>=4&&end-start<4){if(start+4<=p->frames)end=start+4;else{end=p->frames;start=end-4;}}if(start==p->start&&end==p->end)return;p->start=start;p->end=end;ps_grid(p,p->bars?p->bars:1);}
bool ps_marker(Sample *p,unsigned marker,uint32_t frame){unsigned n=p->bars*4;if(!n||marker>n)return false;uint32_t lo=marker?p->marks[marker-1]+1:p->start;uint32_t hi=marker<n?p->marks[marker+1]-1:p->end;if(lo>hi)return false;if(frame<lo)frame=lo;if(frame>hi)frame=hi;p->marks[marker]=frame;return true;}
bool ps_grid_marker(Sample *p,unsigned marker,uint32_t frame){unsigned n=p->bars*4;if(!n||marker>n||p->end-p->start<n)return false;uint32_t a=p->marks[0],z=p->marks[n],span=z-a;if(marker==0){if(frame<p->start)frame=p->start;if(frame>p->end-n)frame=p->end-n;a=frame;if(span>p->end-a)span=p->end-a;}else{uint64_t raw=frame>a?((uint64_t)(frame-a)*n)/marker:0;span=raw>p->end-a?p->end-a:(uint32_t)raw;if(span<n)span=n;}for(unsigned i=0;i<=n;i++)p->marks[i]=a+(uint32_t)((uint64_t)span*i/n);return true;}
static bool append_owned(Sampler *s,unsigned id,int16_t *pcm,uint32_t n,unsigned rate){if(!pcm||!n||!valid_rate(rate)||n>rate*PS_MAX_SECONDS||s->count==PS_MAX_SAMPLES||s->bytes+n*2u>PS_POOL_BYTES)return false;Sample *p=&s->pool[s->count++];memset(p,0,sizeof *p);p->pcm=pcm;p->id=id;p->rate=rate;p->frames=n;p->end=n;ps_grid(p,1);s->bytes+=n*2u;return true;}
bool ps_add_copy(Sampler *s,unsigned id,const int16_t *pcm,uint32_t n,unsigned rate){if(!n||!valid_rate(rate)||n>rate*PS_MAX_SECONDS||s->count==PS_MAX_SAMPLES||s->bytes+n*2u>PS_POOL_BYTES)return false;int16_t *d=malloc(n*2u);if(!d)return false;memcpy(d,pcm,n*2u);if(!append_owned(s,id,d,n,rate)){free(d);return false;}return true;}
void ps_select(Sampler *s,int i,bool audition){if(i>=0&&(unsigned)i<s->count){s->selected=i;s->preview=audition;s->preview_pos=(uint64_t)s->pool[i].start<<16;s->preview_beat=0;s->last_click_beat=UINT64_MAX;s->click_left=0;}else{s->selected=-1;s->preview=false;}}
bool ps_assign(Sampler *s,unsigned i){if(i>=4||s->selected<0||(unsigned)s->selected>=s->count)return false;s->track[i].sample=s->selected;s->track[i].enabled=true;return true;}
void ps_start(Sampler *s){s->beat=0;s->playing=true;s->preview=false;s->last_click_beat=UINT64_MAX;s->click_left=0;}
static int32_t interpolate(const Sample *p,uint32_t pos,uint32_t end,uint16_t frac){uint32_t next=pos+1<end?pos+1:pos;return p->pcm[pos]+(int32_t)(((int64_t)(p->pcm[next]-p->pcm[pos])*frac)>>16);}
void ps_render(Sampler *s,int16_t *out,size_t n){
    Sample *preview=s->preview&&s->selected>=0&&(unsigned)s->selected<s->count?&s->pool[s->selected]:NULL;
    uint64_t advance=preview?((uint64_t)preview->rate<<16)/s->rate:0;
    for(size_t i=0;i<n;i++){
        int32_t mix=0;unsigned click_beat=0;bool clock_running=false;
        if(s->monitor!=MON_OFF){if(s->mon_count){mix=(int32_t)s->monitor_fifo[s->mon_read]*(int)s->monitor_volume/100;s->mon_read=(s->mon_read+1)%PS_MON_CAP;s->mon_count--;}else s->fifo_missing++;}
        if(preview){
            if(s->preview_mapped&&preview->bars){unsigned bar=s->preview_bar<preview->bars?s->preview_bar:preview->bars-1;unsigned beat=(unsigned)(s->preview_beat>>32);unsigned index=bar*4+beat%4;uint32_t a=preview->marks[index],e=preview->marks[index+1];uint64_t q=(uint64_t)(e-a)*(uint32_t)s->preview_beat;uint32_t pos=a+(uint32_t)(q>>32);mix+=interpolate(preview,pos,e,(uint16_t)(q>>16))*(int)s->preview_volume/100;s->preview_pos=((uint64_t)pos<<16)+(uint16_t)(q>>16);click_beat=beat;clock_running=true;s->preview_beat+=s->beat_step;
            }else{uint64_t start=(uint64_t)preview->start<<16,end=(uint64_t)preview->end<<16,len=end-start;if(s->preview_pos<start||s->preview_pos>=end)s->preview_pos=start;mix+=interpolate(preview,(uint32_t)(s->preview_pos>>16),preview->end,(uint16_t)s->preview_pos)*(int)s->preview_volume/100;s->preview_pos+=advance;if(s->preview_pos>=end)s->preview_pos=start+(s->preview_pos-start)%len;}
        }
        if(s->playing){unsigned beat=(unsigned)(s->beat>>32);uint32_t frac=(uint32_t)s->beat;for(unsigned t=0;t<4;t++){Track *tr=&s->track[t];if(!tr->enabled||tr->sample<0||(unsigned)tr->sample>=s->count)continue;Sample *p=&s->pool[tr->sample];unsigned nb=p->bars*4;if(!nb)continue;unsigned b=beat%nb;uint32_t a=p->marks[b],e=p->marks[b+1];uint64_t q=(uint64_t)(e-a)*frac;uint32_t pos=a+(uint32_t)(q>>32);mix+=interpolate(p,pos,e,(uint16_t)(q>>16))*(int)tr->volume/400;}click_beat=beat;clock_running=true;s->beat+=s->beat_step;}
        if(clock_running&&s->metronome){if(s->last_click_beat!=click_beat){s->last_click_beat=click_beat;s->click_left=s->rate/60;}if(s->click_left){unsigned p=s->rate/(click_beat%4==0?1760:880);mix+=((s->click_left%p)<p/2?2000:-2000);s->click_left--;}}
        int16_t v=sat(mix*(int)s->master_volume/100);out[2*i]=out[2*i+1]=v;
    }
}
/* WAVs intentionally restricted to our own canonical little-endian PCM16 mono header. */
static void put16(uint8_t *p,unsigned x){p[0]=(uint8_t)x;p[1]=(uint8_t)(x>>8);}
static void put32(uint8_t *p,uint32_t x){put16(p,x);put16(p+2,x>>16);}
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static bool path_for(char *p,size_t n,const char *folder,unsigned id,const char *ext){int r=snprintf(p,n,"%s/TAKE%04u.%s",folder,id,ext);return r>0&&(size_t)r<n;}
static bool exists(const char *p){struct stat st;return stat(p,&st)==0;}
static bool write_wav(const char *p,const int16_t *pcm,uint32_t n,unsigned rate){uint8_t h[44]={0};memcpy(h,"RIFF",4);put32(h+4,36+n*2);memcpy(h+8,"WAVEfmt ",8);put32(h+16,16);put16(h+20,1);put16(h+22,1);put32(h+24,rate);put32(h+28,rate*2);put16(h+32,2);put16(h+34,16);memcpy(h+36,"data",4);put32(h+40,n*2);FILE *f=fopen(p,"wb");if(!f)return false;bool ok=fwrite(h,1,44,f)==44&&fwrite(pcm,2,n,f)==n;return fclose(f)==0&&ok;}
bool ps_save_take(Sampler *s,const char *folder){if(!s->pending||!s->take||!s->take_len||s->count==PS_MAX_SAMPLES)return false;char p[256],tmp[256];unsigned id;for(id=1;id<=9999;id++){if(!path_for(p,sizeof p,folder,id,"wav")||!path_for(tmp,sizeof tmp,folder,id,"tmp"))return false;if(!exists(p)&&!exists(tmp))break;}if(id>9999)return false;int16_t *take=malloc(s->take_len*2u);if(!take)return false;memcpy(take,s->take,s->take_len*2u);if(!write_wav(tmp,take,s->take_len,s->take_rate)||rename(tmp,p)!=0){free(take);return false;}if(!append_owned(s,id,take,s->take_len,s->take_rate)){free(take);return false;}free(s->take);s->take=NULL;s->take_len=s->take_cap=0;s->pending=false;ps_select(s,(int)s->count-1,false);return true;}
bool ps_save_map(const Sample *p,const char *folder){if(!p->bars)return false;char file[256],tmp[256],bak[256];if(!path_for(file,sizeof file,folder,p->id,"map")||!path_for(tmp,sizeof tmp,folder,p->id,"mnew")||!path_for(bak,sizeof bak,folder,p->id,"mbak"))return false;FILE *f=fopen(tmp,"wb");if(!f)return false;bool ok=fprintf(f,"PSMAP1 %u %u %u %u\n",(unsigned)p->frames,(unsigned)p->start,(unsigned)p->end,p->bars)>0;for(unsigned i=0;i<=p->bars*4&&ok;i++)ok=fprintf(f,"%u\n",(unsigned)p->marks[i])>0;ok=fclose(f)==0&&ok;if(!ok)return false;bool old=exists(file);if(old){if(exists(bak)&&remove(bak)!=0)return false;if(rename(file,bak)!=0)return false;}if(rename(tmp,file)!=0){if(old)rename(bak,file);return false;}return true;}
static void read_map(Sample *p,const char *folder){char path[256];if(!path_for(path,sizeof path,folder,p->id,"map"))return;FILE *f=fopen(path,"rb");if(!f&&path_for(path,sizeof path,folder,p->id,"mbak"))f=fopen(path,"rb");if(!f)return;unsigned frames,a,b,bars;uint32_t m[PS_MAX_BEATS+1];bool ok=fscanf(f,"PSMAP1 %u %u %u %u",&frames,&a,&b,&bars)==4&&frames==p->frames&&a<b&&b<=frames&&bars<=PS_MAX_BEATS/4&&bars>0;for(unsigned i=0;ok&&i<=bars*4;i++){unsigned v=0;ok=fscanf(f,"%u",&v)==1&&v>=a&&v<=b&&(!i||v>m[i-1]);m[i]=v;}fclose(f);if(ok){p->start=a;p->end=b;p->bars=bars;memcpy(p->marks,m,(bars*4+1)*sizeof *m);}}
static bool read_wav(Sampler *s,const char *folder,unsigned id){char path[256];if(!path_for(path,sizeof path,folder,id,"wav"))return false;FILE *f=fopen(path,"rb");if(!f)return false;uint8_t h[44];bool ok=fread(h,1,44,f)==44;unsigned rate=0,n=0;if(ok){rate=get32(h+24);n=get32(h+40)/2;ok=!memcmp(h,"RIFF",4)&&!memcmp(h+8,"WAVEfmt ",8)&&get32(h+16)==16&&h[20]==1&&!h[21]&&h[22]==1&&!h[23]&&h[34]==16&&!h[35]&&!memcmp(h+36,"data",4)&&!(get32(h+40)&1)&&valid_rate(rate)&&n&&n<=rate*PS_MAX_SECONDS&&s->bytes+n*2u<=PS_POOL_BYTES&&s->count<PS_MAX_SAMPLES;}
    int16_t *d=ok?malloc(n*2u):NULL;if(d)ok=fread(d,2,n,f)==n;else ok=false;fclose(f);if(ok&&append_owned(s,id,d,n,rate)){read_map(&s->pool[s->count-1],folder);return true;}free(d);return false;}
static int cmp_id(const void *a,const void *b){const unsigned x=*(const unsigned*)a,y=*(const unsigned*)b;return x>y?1:x<y?-1:0;}
bool ps_load_pool(Sampler *s,const char *folder){if(s->count||s->recording||s->pending)return false;DIR *dir=opendir(folder);if(!dir)return false;unsigned ids[PS_MAX_SAMPLES],n=0;struct dirent *e;while((e=readdir(dir))){unsigned id;char tail;if(strlen(e->d_name)==12&&sscanf(e->d_name,"TAKE%4u.wav%c",&id,&tail)==1&&id&&id<=9999&&!strcmp(e->d_name+8,".wav")){if(n<PS_MAX_SAMPLES)ids[n++]=id;else{unsigned max=0;for(unsigned i=1;i<n;i++)if(ids[i]>ids[max])max=i;if(id<ids[max])ids[max]=id;}}}closedir(dir);qsort(ids,n,sizeof *ids,cmp_id);bool ok=true;for(unsigned i=0;i<n;i++)if(!read_wav(s,folder,ids[i]))ok=false;if(s->count)ps_select(s,0,false);return ok;}
