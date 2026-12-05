#include "ui.h"
#include "font.h"
#include <stdio.h>
#include <string.h>
unsigned char ps_top[400*240*3],ps_bottom[320*240*3];
static unsigned char *fb;static int width;static PSProject swap_tmp;
typedef struct {unsigned bg,panel,off,text,muted,mint,gold,red,grid,alt,idle,inactive,selected,popup,head,slide;unsigned parts[8],ink[4];} Palette;
static const Palette themes[5]={
{0xf6f7f3u,0xe5eae9u,0xd4dfe2u,0x152831u,0x465a64u,0x008564u,0xf3b733u,0xc73947u,0xc7d4d8u,0xb3c5ccu,0xe4e9e8u,0xbcc5c8u,0xc2e5d7u,0xf5f7f5u,0x102a32u,0x2b65b8u,{0xd57c49u,0x008564u,0x8264bcu,0x327bb2u,0xb88426u,0x178c8bu,0xb95f98u,0x637787u},{0x006147u,0x78500au,0xa82232u,0x184c8eu}},
{0x12191fu,0x1f2931u,0x2e3b45u,0xe6edf0u,0xa8bac4u,0xa6e2c5u,0xf0c276u,0xef9194u,0x2a3740u,0x35454eu,0x1b242cu,0x46535au,0x35483eu,0x1a242bu,0xfff0ccu,0xa9cfffu,{0xe8a889u,0xa6e2c5u,0xc6b6e4u,0xa0d4f0u,0xe2c88fu,0x9dd6d0u,0xe3b4d2u,0xb6c0cdu},{0xa6e2c5u,0xf0c276u,0xef9194u,0xa9cfffu}},
{0xffffffu,0xeeeeeeu,0xdededeu,0x111111u,0x505050u,0x141414u,0x777777u,0x000000u,0xe8e8e8u,0xc9c9c9u,0xf4f4f4u,0xa7a7a7u,0xc6c6c6u,0xffffffu,0x737373u,0xb6b6b6u,{0x383838u,0x383838u,0x383838u,0x383838u,0x383838u,0x383838u,0x383838u,0x383838u},{0x111111u,0x303030u,0x000000u,0x303030u}},
{0xc0c0c0u,0xddddddu,0xc0c0c0u,0x000000u,0x3c3c3cu,0x000080u,0xe2ba57u,0xa40000u,0xe5e5e5u,0xc9c9c9u,0xbcbcbcu,0xa0a0a0u,0xa8b8d7u,0xd4d0c8u,0x008080u,0x2766a9u,{0xa35b36u,0x007d7du,0x000080u,0x2d63a0u,0x8c6225u,0x46774fu,0x754884u,0x555e68u},{0x000080u,0x5c4000u,0x800000u,0x193f76u}},
{0xe2ded1u,0xd2cec2u,0xf5efddu,0x292d34u,0x474a50u,0xe48635u,0xf7ca78u,0xb52c25u,0x424650u,0x575b64u,0x343842u,0x8a8b88u,0xc5c6c4u,0xebe6d9u,0xffffffu,0xa9bbc6u,{0xee893du,0xd5d0b9u,0xe9dfc5u,0xf2a45eu,0xc5cbd0u,0xc1b29au,0xe9bd73u,0xa7b3bdu},{0x8a3c08u,0x694411u,0x98221du,0x374e61u}}
};
static const Palette *pal=&themes[1];
static unsigned theme_id=1;
static const char*theme_names[]={"LITE","DARK","MINIMAL","VINTAGEWIN","VINTAGE909"};
#define BG (pal->bg)
#define PANEL (pal->panel)
#define OFF (pal->off)
#define TEXT (pal->text)
#define MUTED (pal->muted)
#define MINT (pal->mint)
#define GOLD (pal->gold)
#define RED (pal->red)
#define GRID (pal->grid)
#define ALT (pal->alt)
#define IDLE (pal->idle)
#define INACTIVE (pal->inactive)
#define SELECTED (pal->selected)
#define POPUP (pal->popup)
#define HEAD (pal->head)
#define SLIDE (pal->slide)
#define colors (pal->parts)
#define MINT_INK (pal->ink[0])
#define GOLD_INK (pal->ink[1])
#define RED_INK (pal->ink[2])
#define SLIDE_INK (pal->ink[3])
static const char*shortnames[]={"DRM","BASS","CHRD","LEAD","PAD","ARP","SMP1","SMP2"};
static int cl(int n,int a,int b){return n<a?a:n>b?b:n;}
/* Half-open pixel bands; drawing and touch dispatch use the same geometry. */
enum {PART_Y=28,PART_H=16,CTX_Y=47,CTX_H=14,STEP_Y=64,STEP_H=11,GRID_Y=76,GRID_H=126,MOD_Y=204,MOD_H=12,DRUM_Y=64,DRUM_H=23,DRUM_STEP_Y=90,XOX_Y=76,XOX_H=27};
static int note_row_y(int r){return GRID_Y+r*GRID_H/12;}
static bool inside(int x,int y,int bx,int by,int w,int h){return x>=bx&&x<bx+w&&y>=by&&y<by+h;}
static void rect(int x,int y,int w,int h,unsigned c){int l=cl(x,0,width),r=cl(x+w,0,width),t=cl(y,0,240),b=cl(y+h,0,240);for(int xx=l;xx<r;xx++){unsigned char*p=fb+(xx*240+240-b)*3;for(int yy=b;yy>t;yy--){*p++=c;*p++=c>>8;*p++=c>>16;}}}
static void outline(int x,int y,int w,int h,unsigned c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static inline void pixel(int x,int y,unsigned c){if((unsigned)x>=(unsigned)width||(unsigned)y>=240u)return;unsigned char*p=fb+(x*240+239-y)*3;*p++=c;*p++=c>>8;*p=c>>16;}
static unsigned contrast(unsigned c){unsigned lum=54*((c>>16)&255)+183*((c>>8)&255)+19*(c&255);return lum>136*256?0x000000u:0xffffffu;}
static void textsize(int x,int y,const char*s,unsigned c,int scale){for(;*s;s++,x+=6*scale){unsigned ch=(unsigned char)*s;const unsigned char *bits=ch>=1&&ch<=4?symbols[ch-1]:glyph[(ch>=32&&ch<=126?ch:'?')-32];for(int r=0;r<7;r++)for(int k=0;k<5;k++)if(bits[r]&(16>>k)){if(scale==1)pixel(x+k,y+r,c);else rect(x+2*k,y+2*r,2,2,c);}}}
static void text(int x,int y,const char*s,unsigned c){textsize(x,y,s,c,1);}
static void bevel(int x,int y,int w,int h,bool on){if(theme_id!=3)return;unsigned a=on?0x404040u:0xffffffu,b=on?0xffffffu:0x404040u;rect(x,y,w,1,a);rect(x,y+1,1,h-2,a);rect(x,y+h-1,w,1,b);rect(x+w-1,y+1,1,h-2,b);}
static void button_size(int x,int y,int w,int h,const char*s,bool on,unsigned color,int scale){unsigned face=on?color:OFF;rect(x,y,w,h,face);bevel(x,y,w,h,on);char label[32];int count=(w-2+scale)/(6*scale);if(count<1)count=1;if(count>31)count=31;snprintf(label,sizeof label,"%.*s",count,s);int z=((int)strlen(label)*6-1)*scale;unsigned ink=contrast(face);textsize(x+(w-z)/2,y+(h-7*scale)/2,label,ink,scale);if(on&&theme_id==2)outline(x,y,w,h,0x000000u);}
static void button(int x,int y,int w,int h,const char*s,bool on,unsigned color){button_size(x,y,w,h,s,on,color,1);}
static const char*const ns[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static void note_name(char*b,size_t n,int p){snprintf(b,n,"%s%d",ns[p%12],p/12-1);}
static void label(int x,int y,int p){char b[12];note_name(b,sizeof b,p);text(x,y,b,TEXT);}
static bool hit(PSTrack*t,int st,int pitch){return pitch<0?t->steps[st].accent:ps_find(t,st,pitch)>=0;}
void ui_init(PSUI*u){memset(u,0,sizeof(*u));u->part=2;u->base=48;u->pitch=48;u->buffer_mode=1;u->fps_mode=1;u->queue_min=3;u->theme=1;u->scale=2;u->octave=3;}
void ui_part(PSUI*u,int i){u->part=cl(i,0,7);u->overlay=0;if(!u->part&&u->page==4)u->page=0;}
static void draw_top(PSUI*u,PSStudio*s,bool audio,bool newer){fb=ps_top;width=400;rect(0,0,400,240,BG);char b[80];if(theme_id==3)rect(4,4,392,15,MINT);unsigned title=theme_id==3?0xffffffu:MINT_INK;text(10,8,"POCKET STUDIO / UI TEST 04",title);text(278,8,audio?"NDSP READY":"NO DSP AUDIO",theme_id==3?title:audio?MINT_INK:RED_INK);if(theme_id==4)rect(7,24,52,19,0x462222u);snprintf(b,sizeof(b),"%d",s->p.bpm);textsize(10,26,b,theme_id==4?0xff7966u:TEXT,2);text(61,32,"BPM",MUTED);snprintf(b,sizeof(b),"%02d %s",u->part+1,ps_names[u->part]);text(118,29,b,TEXT);text(327,29,s->playing?"PLAY":"STOP",MINT_INK);rect(98+u->bar*72,47,72,3,GOLD);/* Build step occupancy once per track instead of scanning notes for every cell. */
 bool onset[8][64]={{false}};uint16_t drums[64]={0};for(int i=0;i<8;i++){const PSTrack*p=&s->p.track[i];for(int n=0;n<p->count;n++){PSNote v=p->notes[n];if(v.step>=64)continue;onset[i][v.step]=true;if(i==0)for(int lane=0;lane<11;lane++)if(v.pitch==ps_drum_pitch[lane]){drums[v.step]|=(uint16_t)(1u<<lane);break;}}}for(int j=0;j<64;j++)if(s->p.track[0].steps[j].accent)drums[j]|=1u<<11;
 int rows=u->part==0?12:8,rh=u->part==0?12:18;for(int i=0;i<rows;i++){int t=u->part==0?0:i;PSTrack*p=&s->p.track[t];int y=54+i*rh;rect(7,y,87,rh-2,(u->part==0?i==u->lane:i==u->part)?SELECTED:PANEL);text(10,y+(rh-7)/2,u->part==0?ps_drum_names[i]:ps_names[i],(u->part==0?i==11:i==u->part)?GOLD_INK:TEXT);for(int j=0;j<64;j++){bool on=u->part==0?(drums[j]&(1u<<i))!=0:onset[i][j];int x=98+j*9/2,ww=(j+1)*9/2-j*9/2-1;rect(x,y,ww,rh-2,j>=p->last?(on?INACTIVE:IDLE):(on?(u->part==0&&i==11?GOLD:colors[t]):j%4==0?ALT:GRID));}if(u->part==0||i==u->part)outline(97,y-1,p->last*9/2+1,rh,MINT);int h=ps_head(s,t);if(h>=0)rect(98+h*9/2+1,y,1,rh-2,HEAD);}
 for(int j=1;j<4;j++)rect(97+j*72,51,1,148,MUTED);
 PSTrack*p=&s->p.track[u->part];int head=ps_head(s,u->part);if(head<0)snprintf(b,sizeof(b),"LOOP 1-%d / IDLE / EDIT BAR %d",p->last,u->bar+1);else snprintf(b,sizeof(b),"LOOP 1-%d / STEP %d / EDIT BAR %d",p->last,head+1,u->bar+1);text(10,209,b,MUTED);text(10,224,newer?"NEW 3DS":"ORIGINAL 3DS",MUTED);text(180,224,theme_names[theme_id],MUTED);}
static void draw_controls(PSUI*u,PSStudio*s){char b[30];button_size(4,4,43,20,s->playing?"\002":"\001",true,MINT,2);button(50,4,43,20,"CHECK",false,MINT);button(96,4,39,20,"DEMO",false,MINT);button_size(138,4,41,20,"\003",false,MINT,2);button(182,4,43,20,"CLR",false,MINT);button(228,4,42,20,"R1",false,MINT);button(273,4,43,20,"R2",false,MINT);for(int i=0;i<8;i++)button(4+i*39,PART_Y,37,PART_H,shortnames[i],i==u->part,colors[i]);button(4,218,60,20,"SEQ",u->page==0,MINT);button(67,218,60,20,"XOX",u->page==1,MINT);button(130,218,60,20,"KEYS",u->page==4,MINT);button(193,218,60,20,"TIM",u->page==2,MINT);button(256,218,60,20,"CFG",u->page==3,MINT);if(u->page==4)return;if(u->page==3){
 for(int j=0;j<5;j++)button(4+j*63,50,60,21,(const char*[]){"LITE","DARK","MINIMAL","V-WIN","V-909"}[j],u->theme==(unsigned)j,MINT);
 text(5,83,"RATE",MUTED);text(5,110,"BUF",MUTED);text(5,137,"FPS",MUTED);
 for(int j=0;j<3;j++){button(78+j*80,76,77,22,(const char*[]){"16 kHz","24 kHz","32 kHz"}[j],s->rate==(unsigned[]){16000,24000,32000}[j],MINT);button(78+j*80,103,77,22,(const char*[]){"16 ms","32 ms","48 ms"}[j],u->buffer_mode==(unsigned)j,MINT);button(78+j*80,130,77,22,(const char*[]){"15","30","60"}[j],u->fps_mode==(unsigned)j,MINT);}
 char d[64];snprintf(d,sizeof(d),"MIX MAX %u ms    DRAW MAX %u ms",u->mix_ms,u->draw_ms);text(5,157,d,TEXT);snprintf(d,sizeof(d),"QUEUE MIN %u/3    EMPTY %u",u->queue_min,u->queue_empty);text(5,170,d,u->queue_empty?RED_INK:MINT_INK);button(5,183,118,22,"RESET STATS",false,MINT);text(133,188,"RATE/BUF STOP PLAY",MUTED);text(133,198,"PCM16",MUTED);return;
 }if(u->page==2){text(4,51,"PART       LAST    DIV     DIR   SW",MINT_INK);for(int i=0;i<8;i++){PSTrack*t=&s->p.track[i];int y=63+i*18;text(5,y+4,ps_names[i],TEXT);snprintf(b,sizeof(b),"%d",t->last);button(68,y,40,16,b,false,MINT);button(111,y,53,16,ps_div_names[t->div],false,MINT);button(167,y,52,16,ps_dir_names[t->direction],false,MINT);snprintf(b,sizeof(b),"%d",t->swing);button(222,y,43,16,b,false,MINT);button(268,y,48,16,t->mute?"MUTED":"ON",!t->mute,MINT);}return;}
 for(int j=0;j<4;j++){snprintf(b,sizeof(b),"%d",j+1);button(4+j*27,CTX_Y,25,CTX_H,b,j==u->bar,GOLD);}PSTrack*t=&s->p.track[u->part];snprintf(b,sizeof(b),"LAST %d",t->last);button(255,CTX_Y,61,CTX_H,b,false,MINT);if(u->part){button(114,CTX_Y,31,CTX_H,"O-",false,MINT);button(148,CTX_Y,31,CTX_H,"O+",false,MINT);snprintf(b,sizeof(b),"%d BPM",s->p.bpm);button(182,CTX_Y,70,CTX_H,b,false,MINT);}else {snprintf(b,sizeof b,"%d BPM",s->p.bpm);button(182,CTX_Y,70,CTX_H,b,false,MINT);}}

static const char*scale_names[]={"CHROM","MAJOR","MINOR","DORIAN","MIXO"};
static const char*chord_names[]={"NOTE","OCT","TRIAD","7TH","SUS4"};
static const int scales[5][12]={{0,1,2,3,4,5,6,7,8,9,10,11},{0,2,4,5,7,9,11},{0,2,3,5,7,8,10},{0,2,3,5,7,9,10},{0,2,4,5,7,9,10}};
static int key_pitch(const PSUI*u,int degree){int n=u->scale?7:12;return (int)(12*(u->octave+1)+u->root)+scales[u->scale][degree%n]+12*(degree/n);}
static int key_notes(const PSUI*u,int degree,int *p){p[0]=key_pitch(u,degree);if(u->chord==0)return 1;if(u->chord==1){p[1]=p[0]+12;return 2;}if(u->chord==4){p[1]=p[0]+5;p[2]=p[0]+7;return 3;}p[1]=u->scale?key_pitch(u,degree+2):p[0]+4;p[2]=u->scale?key_pitch(u,degree+4):p[0]+7;if(u->chord==3){p[3]=u->scale?key_pitch(u,degree+6):p[0]+10;return 4;}return 3;}
static void draw_keys(PSUI*u,PSStudio*s){char b[20];PSTrack*t=&s->p.track[u->part];int st=u->bar*16+u->step;snprintf(b,sizeof b,"R %s",ns[u->root]);button(4,50,42,22,b,false,MINT);snprintf(b,sizeof b,"OCT %u",u->octave);button(48,50,41,22,b,false,MINT);button(91,50,68,22,scale_names[u->scale],false,MINT);button(161,50,60,22,chord_names[u->chord],u->chord!=0,GOLD);button(223,50,23,22,"<",false,MINT);snprintf(b,sizeof b,"S%02d",st+1);button(248,50,40,22,b,true,MINT);button(290,50,26,22,">",false,MINT);
 for(int i=0;i<12;i++){int p=key_pitch(u,i),x=4+(i%6)*52,y=78+(i/6)*68;note_name(b,sizeof b,p);unsigned face=(p%12==(int)u->root)?GOLD:colors[u->part];button_size(x,y,50,64,b,true,face,2);if(ps_find(t,st,p)>=0){outline(x+2,y+2,46,60,contrast(face));rect(x+4,y+4,4,4,contrast(face));}}
}

static void draw_bottom(PSUI*u,PSStudio*s){fb=ps_bottom;width=320;rect(0,0,320,240,BG);draw_controls(u,s);char b[24];PSTrack*t=&s->p.track[u->part];int q=u->bar*16,selected=q+u->step;unsigned col=colors[u->part];if(u->page==4){draw_keys(u,s);return;}if(u->page>=2)goto popup;
 for(int j=0;j<16;j++){int x=28+j*18;snprintf(b,sizeof(b),"%d",j+1);text(x+(18-(int)strlen(b)*6)/2,(u->part?STEP_Y:DRUM_STEP_Y)+2,b,j==u->step?GOLD_INK:MUTED);}
 if(u->part==0||u->page==1){if(u->part==0){for(int i=0;i<12;i++)button(4+i*26,DRUM_Y,24,DRUM_H,ps_drum_names[i],i==u->lane,i==11?GOLD:col);}else{for(int j=0;j<16;j++){bool on=false;for(int n=0;n<t->count;n++)if(t->notes[n].step==q+j)on=true;rect(28+j*18,XOX_Y,16,XOX_H,on?col:OFF);if(j==u->step)outline(28+j*18,XOX_Y,16,XOX_H,GOLD);}}text(4,109,u->part==0?"TRG":"SEL",MUTED);text(4,128,"ACC",GOLD_INK);if(u->part)text(4,148,"SLD",MUTED);text(4,168,"VEL",MUTED);
 for(int j=0;j<16;j++){int k=q+j,x=28+j*18;PSStep a=t->steps[k];bool on=u->part==0?hit(t,k,ps_drum_pitch[u->lane]):j==u->step;rect(x,105,16,18,on?col:OFF);rect(x,125,16,18,a.accent?GOLD:OFF);if(u->part)rect(x,145,16,18,a.slide?SLIDE:OFF);rect(x,165,16,21,OFF);rect(x,186-a.vel*20/120,16,a.vel*20/120,k>=t->last?INACTIVE:col);if(k>=t->last)outline(x,105,16,81,MUTED);if(ps_head(s,u->part)==k)outline(x,105,16,81,TEXT);}
 if(u->part){for(int i=0;i<12;i++){int p=u->base+i;bool on=ps_find(t,selected,p)>=0;int x=4+i*26;char lab[12];note_name(lab,sizeof lab,p);button(x,190,24,22,lab,on,col);}}
 }else{uint8_t visible[12][16]={{0}};for(int n=0;n<t->count;n++){PSNote v=t->notes[n];int row=u->base+11-v.pitch;if(row<0||row>=12)continue;int a=cl(v.step-q,0,16),z=cl(v.step+v.len-q,0,16);for(int j=a;j<z;j++){int k=q+j;visible[row][j]|=1;if(k==v.step&&t->steps[k].accent)visible[row][j]|=2;if(k==v.step&&t->steps[k].slide)visible[row][j]|=4;if(k==v.step+v.len-1)visible[row][j]|=8;}}
 for(int r=0;r<12;r++){int p=u->base+11-r,y=note_row_y(r),h=note_row_y(r+1)-y-1;label(4,y+(h-7)/2,p);for(int j=0;j<16;j++){int k=q+j,x=28+j*18;unsigned c=j/4%2?ALT:GRID;rect(x,y,16,h,k>=t->last?PANEL:c);uint8_t f=visible[r][j];if(f&1){rect(x,y,16,h,k>=t->last?INACTIVE:col);if(f&2)rect(x,y,3,2,GOLD);if(f&4)rect(x,y+h-2,4,2,SLIDE);if(f&8)rect(x+14,y+1,1,h-2,TEXT);}if(k==selected&&p==u->pitch)outline(x,y,16,h,GOLD);if(ps_head(s,u->part)==k)rect(x,y,1,h,TEXT);}}
  int n=ps_find(t,selected,u->pitch);snprintf(b,sizeof(b),"LEN %d",n<0?1:t->notes[n].len);button(4,MOD_Y,62,MOD_H,b,false,MINT);snprintf(b,sizeof(b),"VEL %d",t->steps[selected].vel);button(69,MOD_Y,78,MOD_H,b,false,MINT);button(150,MOD_Y,76,MOD_H,"ACC",t->steps[selected].accent,GOLD);button(229,MOD_Y,87,MOD_H,"SLD",t->steps[selected].slide,SLIDE);}
 popup: if(u->overlay){rect(4,50,312,164,POPUP);outline(4,50,312,164,MUTED);snprintf(b,sizeof(b),"%s / LAST",ps_names[u->part]);text(12,58,b,MINT_INK);button(251,54,60,18,"CLOSE",false,MINT);button(10,78,42,26,"-",false,MINT);snprintf(b,sizeof(b),"%d / 64 STEPS",t->last);button(56,78,208,26,b,true,MINT);button(268,78,42,26,"+",false,MINT);int vals[]={5,7,8,12,16,32,48,64};for(int i=0;i<8;i++){snprintf(b,sizeof(b),"%d",vals[i]);button(10+i%4*76,110+i/4*24,72,21,b,t->last==vals[i],MINT);}text(12,169,"NOTES OUTSIDE LOOP RETAINED",MUTED);button(200,190,110,19,"DONE",true,MINT);}}
void ui_draw(PSUI*u,PSStudio*s,bool audio_ok,bool is_new){theme_id=u->theme<5?u->theme:1;pal=&themes[theme_id];draw_top(u,s,audio_ok,is_new);draw_bottom(u,s);}
static void undo_save(PSUI*u,PSStudio*s){u->undo=s->p;u->has_undo=true;}
static void setlast(PSUI*u,PSStudio*s,int n){undo_save(u,s);s->p.track[u->part].last=cl(n,1,64);ps_reset_part(s,u->part);}
static void vel(PSStep*a){a->vel=a->vel==20?60:a->vel==60?100:a->vel==100?120:20;}
static unsigned ui_rng=0x9de56u;static unsigned rnd(void){ui_rng^=ui_rng<<13;ui_rng^=ui_rng>>17;ui_rng^=ui_rng<<5;return ui_rng;}
void ui_tap(PSUI*u,PSStudio*s,int x,int y){PSTrack*t=&s->p.track[u->part];int q=u->bar*16,k=q+u->step;
 if(y<25){if(x<48){if(s->playing)ps_stop(s);else ps_start(s);}else if(x<94){undo_save(u,s);ps_soundcheck(s);ui_part(u,1);u->page=0;u->bar=u->step=0;u->base=u->pitch=48;}else if(x<137){undo_save(u,s);ps_demo(s);}else if(x<181&&u->has_undo){swap_tmp=s->p;s->p=u->undo;u->undo=swap_tmp;for(int i=0;i<8;i++)ps_reset_part(s,i);}else if(x>=182&&x<227){undo_save(u,s);if(!u->part&&u->lane==11){for(int i=q;i<q+16;i++)t->steps[i].accent=0;}else ps_clear(t,q,q+16,u->part?-1:ps_drum_pitch[u->lane]);}else if(x>=228){undo_save(u,s);if(x<272){if(!u->part&&u->lane==11){for(int i=q;i<q+16;i++)t->steps[i].accent=rnd()%4==0;}else{int pitch=u->part?u->base:ps_drum_pitch[u->lane];ps_clear(t,q,q+16,u->part?-1:pitch);for(int i=q;i<q+16;i++)if(rnd()%4==0)ps_add(t,i,u->part?pitch+(int)(rnd()%12):pitch,1);}}else{for(int i=q;i<q+16;i++)t->steps[i].vel=(uint8_t[]){20,60,100,120}[rnd()%4];}}return;}
 if(y>=PART_Y&&y<PART_Y+PART_H){if(x>=4&&x<316&&(x-4)%39<37)ui_part(u,(x-4)/39);return;}if(y>=218){u->page=(int[]){0,1,4,2,3}[cl((x-4)/63,0,4)];if(!u->part&&u->page==4)ui_part(u,1);u->overlay=0;return;}
 if(u->overlay){if((y<73&&x>249)||(y>=190&&x>=200)){u->overlay=0;return;}if(y>=78&&y<104){if(x<53)setlast(u,s,t->last-1);else if(x>=268)setlast(u,s,t->last+1);}else if(y>=110&&y<155){int j=(x-10)/76+((y-110)/24)*4;int vals[]={5,7,8,12,16,32,48,64};if(x>=10&&j>=0&&j<8)setlast(u,s,vals[j]);}return;}
 if(u->page==3){if(y>=50&&y<71&&x>=4&&x<317){u->theme=(unsigned)cl((x-4)/63,0,4);return;}if(x>=78&&x<315){unsigned j=(unsigned)(x-78)/80;if(j<3){if(y>=76&&y<98){ps_set_rate(s,(unsigned[]){16000,24000,32000}[j]);}else if(y>=103&&y<125&&u->buffer_mode!=j){ps_stop(s);u->buffer_mode=j;}else if(y>=130&&y<152)u->fps_mode=j;}}if(x<124&&y>=183&&y<205)u->reset_stats=true;return;}
 if(u->page==4){if(y>=50&&y<72){if(x<47)u->root=(u->root+1)%12;else if(x<90)u->octave=u->octave>=6?1:u->octave+1;else if(x<160)u->scale=(u->scale+1)%5;else if(x<222)u->chord=(u->chord+1)%5;else if(x<247||x>=290){int st=cl(k+(x<247?-1:1),0,63);u->bar=st/16;u->step=st%16;}return;}if(x>=4&&x<316&&y>=78&&y<210){int c=(x-4)/52,r=(y-78)/68;if(c<6&&r<2&&(x-4)%52<50&&(y-78)%68<64){int pitches[4],n=key_notes(u,r*6+c,pitches);bool all=true;for(int a=0;a<n;a++)if(ps_find(t,k,pitches[a])<0)all=false;undo_save(u,s);for(int a=0;a<n;a++){if(all)ps_clear(t,k,k+1,pitches[a]);else ps_add(t,k,pitches[a],1);}u->pitch=pitches[0];}return;}return;}
 if(u->page==2){if(y>=63&&y<207){int i=(y-63)/18;PSTrack*a=&s->p.track[i];if(x<68){ui_part(u,i);return;}if(x<110){ui_part(u,i);u->overlay=1;return;}undo_save(u,s);if(x<166)a->div=(a->div+1)%6;else if(x<221)a->direction=(a->direction+1)%4;else if(x<267)a->swing=a->swing>=70?50:a->swing+5;else a->mute=!a->mute;ps_reset_part(s,i);}return;}
 if(y>=CTX_Y&&y<CTX_Y+CTX_H){if(x>=4&&x<112&&(x-4)%27<25){u->bar=cl((x-4)/27,0,3);}else if(x>=255&&x<316)u->overlay=1;else if(u->part&&((x>=114&&x<145)||(x>=148&&x<179))){u->base=cl(u->base+(x<148?-12:12),0,108);u->pitch=u->base;}else if(x>=182&&x<252){undo_save(u,s);s->p.bpm=s->p.bpm>=160?80:s->p.bpm+5;}return;}
 int sy=u->part?STEP_Y:DRUM_STEP_Y;
 if(y>=sy&&y<sy+STEP_H){if(x>=28&&x<316)u->step=cl((x-28)/18,0,15);return;}
 if(!u->part||u->page==1){if(!u->part&&y>=DRUM_Y&&y<DRUM_Y+DRUM_H){if(x>=4&&x<316&&(x-4)%26<24)u->lane=cl((x-4)/26,0,11);return;}if(u->part&&y>=XOX_Y&&y<XOX_Y+XOX_H){if(x>=28&&x<316)u->step=cl((x-28)/18,0,15);return;}if(y>=105&&y<186&&x>=28){u->step=cl((x-28)/18,0,15);k=q+u->step;undo_save(u,s);if(y<123&&!u->part){if(u->lane==11)t->steps[k].accent^=1;else ps_toggle(t,k,ps_drum_pitch[u->lane]);}else if(y>=125&&y<143)t->steps[k].accent^=1;else if(y>=145&&y<163&&u->part)t->steps[k].slide^=1;else if(y>=165){int v=cl((185-y)/5,0,3);t->steps[k].vel=(uint8_t[]){20,60,100,120}[v];}return;}if(u->part&&y>=190&&y<213){int p=u->base+cl((x-4)/26,0,11);undo_save(u,s);ps_toggle(t,k,p);u->pitch=p;}return;}
 if(y>=GRID_Y&&y<GRID_Y+GRID_H&&x>=28&&x<316){int row=0;while(row<11&&y>=note_row_y(row+1))row++;u->step=cl((x-28)/18,0,15);k=q+u->step;u->pitch=u->base+11-row;undo_save(u,s);ps_toggle(t,k,u->pitch);return;}if(y>=MOD_Y&&y<MOD_Y+MOD_H){if(inside(x,y,4,MOD_Y,62,MOD_H)){undo_save(u,s);int n=ps_find(t,k,u->pitch);if(n>=0)t->notes[n].len=t->notes[n].len>=8?1:cl(t->notes[n].len+1,1,64-k);}else if(inside(x,y,69,MOD_Y,78,MOD_H)){undo_save(u,s);vel(&t->steps[k]);}else if(inside(x,y,150,MOD_Y,76,MOD_H)){undo_save(u,s);t->steps[k].accent^=1;}else if(inside(x,y,229,MOD_Y,87,MOD_H)){undo_save(u,s);t->steps[k].slide^=1;}}}
