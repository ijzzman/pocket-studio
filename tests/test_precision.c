/* Portable regression for pitch, exact crop and non-destructive live edit. */
#include "sampler.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
static Sampler s,t;
static int16_t input[PS_MAX_RATE*2],out[PS_MAX_RATE*4];
static void reset(unsigned rate){ps_dispose(&s);ps_init(&s,rate);s.master_volume=s.preview_volume=100;}
static void cleanup(const char *folder){DIR *d=opendir(folder);assert(d);struct dirent *e;while((e=readdir(d))){if(e->d_name[0]=='.')continue;char path[512];assert(snprintf(path,sizeof path,"%s/%s",folder,e->d_name)<(int)sizeof path);assert(!unlink(path));}closedir(d);assert(!rmdir(folder));}
static void assert_edit(const SampleEdit *e,const SampleEdit *f){assert(e->gain==f->gain&&e->fade_in==f->fade_in&&e->fade_out==f->fade_out&&e->seam==f->seam&&e->curve==f->curve&&e->reverse==f->reverse);}
static void test_pitch(void){
    const unsigned rates[]={10910,16360,32730};const int pitch[]={-48,-36,-24,-12,0,12,24};
    for(unsigned r=0;r<3;r++){
        unsigned rate=rates[r],n=2*rate;reset(rate);for(unsigned i=0;i<n;i++)input[i]=(int16_t)((int)(i%97)*90-4000);assert(ps_add_copy(&s,1,input,n,rate));ps_select(&s,0,false);assert(ps_assign(&s,0));s.track[0].volume=100;
        for(unsigned j=0;j<7;j++)for(unsigned mode=0;mode<MODE_COUNT;mode++){
            s.track[0].mode=mode;s.track[0].pitch=pitch[j];ps_start(&s);unsigned frames=1001;ps_render(&s,out,frames);uint32_t h=s.track[0].head;assert(h<n);
            if(mode==MODE_TAPE||mode==MODE_FREE){unsigned expected=pitch[j]<0?1000u>>(-pitch[j]/12):1000u<<(pitch[j]/12);assert(h+2>=expected&&h<=expected+2);}
            uint64_t beat=s.beat;ps_render(&s,out,500);assert(s.beat>beat&&s.track[0].head<n);
        }
        s.track[0].mode=MODE_TAPE;s.track[0].pitch=-24;ps_start(&s);ps_render(&s,out,1000);uint32_t prior=s.track[0].head;s.track[0].pitch=-48;ps_smooth_track(&s,0);ps_render(&s,out,1600);assert(s.track[0].head>prior+98&&s.track[0].head<prior+103);
        s.track[0].pitch=0;ps_render(&s,out,1);assert(s.track[0].head+2>=2600&&s.track[0].head<=2602);
    }puts("PASS -48..+24 ST in four modes and three rates; TAPE rate movement, phase continuity and zero-offset clock lock");
}
static void test_edit(void){
    reset(16360);unsigned n=1636;for(unsigned i=0;i<n;i++)input[i]=(int16_t)(1000+i);assert(ps_add_copy(&s,1,input,n,s.rate));Sample *p=&s.pool[0];ps_select(&s,0,true);ps_render(&s,out,3);assert(out[0]==1000&&out[4]==1002);
    p->edit.reverse=true;ps_smooth_sample(&s,0);int16_t last=out[4];ps_render(&s,out,1);assert(out[0]==last);ps_render(&s,out,100);assert(out[198]>2000);
    ps_select(&s,0,true);ps_render(&s,out,3);assert(out[0]==input[n-1]&&out[4]==input[n-3]);
    p->edit.reverse=false;p->edit.fade_in=p->edit.fade_out=10;for(unsigned c=0;c<PS_CURVES;c++){p->edit.curve=c;ps_select(&s,0,true);ps_render(&s,out,n);assert(out[0]==0&&out[2*(n-1)]==0&&out[2*(n/2)]==input[n/2]);assert(ps_fade_weight(0,c)==0&&ps_fade_weight(65536,c)==65536);}
    p->edit.fade_in=p->edit.fade_out=0;p->edit.seam=12;ps_select(&s,0,true);ps_render(&s,out,n+1);assert(abs(out[2*(n-1)]-out[2*n])<=1&&out[2*(n/2)]==input[n/2]);
    p->edit.seam=0;ps_normalize_live(p,true);assert(p->edit.gain>PS_GAIN_ONE);ps_select(&s,0,true);ps_render(&s,out,n);assert(out[0]>10000&&out[2*(n-1)]>26000);ps_normalize_live(p,false);assert(p->edit.gain==PS_GAIN_ONE);assert(!memcmp(input,p->pcm,n*2));
    p->edit.fade_in=1;p->edit.fade_out=2;p->edit.seam=3;p->edit.curve=2;p->edit.reverse=true;ps_grid(p,2);ps_marker(p,3,p->marks[3]+30);ps_select(&s,0,false);for(unsigned i=0;i<4;i++){assert(ps_assign(&s,i));s.track[i].mode=i;s.track[i].pitch=(int)i*24-48;s.track[i].volume=50;s.track[i].route=i;}
    ps_start(&s);for(unsigned i=0;i<100;i++){ps_render(&s,out,256);for(unsigned j=0;j<4;j++)assert(s.track[j].head<n);if(i==40){p->edit.reverse=false;ps_smooth_sample(&s,0);}if(i==60){p->edit.fade_in=500;p->edit.fade_out=500;p->edit.seam=500;ps_smooth_sample(&s,0);}}
    assert(!memcmp(input,p->pcm,n*2));puts("PASS reverse, live normalize, all fade curves, seam continuity, edit dezipper and four-mode live edit bounds; PCM unchanged");
}
static void test_storage(void){
    reset(16360);char folder[]="/tmp/audio-precision-XXXXXX";assert(mkdtemp(folder));unsigned n=16000;for(unsigned i=0;i<n;i++)input[i]=(int16_t)((i%100)*40-2000);s.wet=false;assert(ps_begin_take(&s));ps_capture(&s,input,n);ps_end_take(&s);assert(ps_save_take(&s,folder));Sample *p=&s.pool[0];ps_grid(p,4);for(unsigned i=0;i<=16;i++)p->marks[i]=1000+800*i;uint32_t marks[17];memcpy(marks,p->marks,sizeof marks);
    assert(ps_trim_preserve(p,500,14500));assert(!memcmp(marks,p->marks,sizeof marks));assert(!ps_trim_preserve(p,1800,14500));assert(p->start==500);p->edit=(SampleEdit){.gain=PS_GAIN_ONE*3,.fade_in=7,.fade_out=13,.seam=3,.curve=2,.reverse=true};SampleEdit expected=p->edit;assert(ps_save_map(p,folder));assert(ps_map_copy_range(&s,folder,1,2));Sample *q=&s.pool[1];assert(q->frames==6400&&q->bars==2&&q->marks[0]==0&&q->marks[8]==6400&&q->marks[1]==800&&q->mapped);assert(!memcmp(q->pcm,p->pcm+marks[4],q->frames*2));assert_edit(&q->edit,&expected);ps_select(&s,0,false);assert(ps_map_copy(&s,folder));q=&s.pool[2];assert(q->frames==12800&&q->marks[16]==12800);assert(!memcmp(p->pcm,input,n*2));assert(!ps_map_copy_range(&s,folder,5,1));
    ps_select(&s,0,false);assert(ps_assign(&s,0));assert(ps_assign(&s,1));s.track[0].pitch=-48;s.track[1].pitch=24;assert(ps_save_session(&s,folder));p->edit=(SampleEdit){.gain=PS_GAIN_ONE};assert(ps_load_session(&s,folder));assert_edit(&p->edit,&expected);assert(s.track[0].pitch==-48&&s.track[1].pitch==24);
    ps_init(&t,s.rate);assert(ps_load_pool(&t,folder));assert(t.count==3&&t.pool[0].frames==n&&t.pool[0].marks[0]==1000&&t.pool[1].frames==6400);assert_edit(&t.pool[0].edit,&expected);assert_edit(&t.pool[1].edit,&expected);assert(ps_load_session(&t,folder));assert(t.track[0].pitch==-48&&t.track[1].pitch==24);ps_dispose(&t);
    char path[512];snprintf(path,sizeof path,"%s/TAKE0001.map",folder);FILE *f=fopen(path,"wb");assert(f);fprintf(f,"PSMAP1 %u 500 14500 4\n",n);for(unsigned i=0;i<=16;i++)fprintf(f,"%u\n",marks[i]);assert(!fclose(f));ps_init(&t,s.rate);assert(ps_load_pool(&t,folder));assert(t.pool[0].edit.gain==PS_GAIN_ONE&&!t.pool[0].edit.reverse&&t.pool[0].mapped&&t.pool[0].marks[4]==marks[4]);ps_dispose(&t);cleanup(folder);puts("PASS exact current/range/all MAP crops, rebase, preserved anchors, map/session persistence and old PSMAP1 compatibility");
}
int main(void){test_pitch();test_edit();test_storage();ps_dispose(&s);puts("PRECISION ENGINE TESTS PASSED (host only)");return 0;}
