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
/* 0=SEQ,1=XOX,2=TIM,3=CFG,4=KEYS,5=ROLL. Same musical data in both grids. */
static const int tool_x[9]={4,38,68,98,134,168,202,240,278};
static const int tool_w[9]={32,28,28,34,32,32,36,36,36};
static const int nav_page[6]={0,1,5,4,2,3};
static const char*nav_label[6]={"SEQ","XOX","ROLL","KEYS","TIM","CFG"};
static int view_count(const PSUI*u){return u->page==5?(int)u->zoom*16:16;}
static int view_start(const PSUI*u){int count=view_count(u);return u->bar*16/count*count;}
static int step_x(int j,int n){return 28+j*288/n;}
static int step_at(const PSUI*u,int x){int n=view_count(u),j=0;while(j<n-1&&x>=step_x(j+1,n))j++;return view_start(u)+j;}
static int pitch_at(const PSUI*u,int y){int r=0;while(r<11&&y>=note_row_y(r+1))r++;return u->base+11-r;}
static void cursor(PSUI*u,int st,int p){u->bar=st/16;u->step=st%16;u->pitch=p;}
static void clear_sel(PSUI*u){memset(u->selected,0,sizeof u->selected);}
static bool is_sel(const PSUI*u,PSNote n){return (u->selected[n.pitch][n.step/8]&(1u<<(n.step%8)))!=0;}
static void select_note(PSUI*u,PSNote n){u->selected[n.pitch][n.step/8]|=(uint8_t)(1u<<(n.step%8));}
static int selection_count(const PSUI*u,const PSTrack*t){int count=0;for(unsigned i=0;i<t->count;i++)count+=is_sel(u,t->notes[i]);return count;}
static int note_at(const PSTrack*t,int st,int p){for(int i=(int)t->count-1;i>=0;i--){PSNote n=t->notes[i];if(n.pitch==p&&n.step<=st&&n.step+n.len>st)return i;}return -1;}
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
void ui_init(PSUI*u){memset(u,0,sizeof(*u));u->part=2;u->base=48;u->pitch=48;u->buffer_mode=1;u->fps_mode=1;u->queue_min=3;u->theme=1;u->scale=2;u->octave=3;u->zoom=4;u->last_paste=-1;u->random_seed=0x2d0b7631u;for(int i=0;i<8;i++){ps_random_defaults(&u->random[i]);u->random_lock[i]=1;}}
void ui_part(PSUI*u,int i){u->part=cl(i,0,7);u->overlay=0;u->dragging=false;clear_sel(u);if(!u->part&&(u->page==4||u->page==5))u->page=0;}
static void draw_top(PSUI*u,PSStudio*s,bool audio,bool newer){fb=ps_top;width=400;rect(0,0,400,240,BG);char b[80];if(theme_id==3)rect(4,4,392,15,MINT);unsigned title=theme_id==3?0xffffffu:MINT_INK;text(10,8,"POCKET STUDIO / RAND TEST 06",title);text(278,8,audio?"NDSP READY":"NO DSP AUDIO",theme_id==3?title:audio?MINT_INK:RED_INK);if(theme_id==4)rect(7,24,52,19,0x462222u);snprintf(b,sizeof(b),"%d",s->p.bpm);textsize(10,26,b,theme_id==4?0xff7966u:TEXT,2);text(61,32,"BPM",MUTED);snprintf(b,sizeof(b),"%02d %s",u->part+1,ps_names[u->part]);text(118,29,b,TEXT);text(327,29,s->playing?"PLAY":"STOP",MINT_INK);rect(98+u->bar*72,47,72,3,GOLD);/* Build step occupancy once per track instead of scanning notes for every cell. */
 bool onset[8][64]={{false}};uint16_t drums[64]={0};for(int i=0;i<8;i++){const PSTrack*p=&s->p.track[i];for(int n=0;n<p->count;n++){PSNote v=p->notes[n];if(v.step>=64)continue;onset[i][v.step]=true;if(i==0)for(int lane=0;lane<11;lane++)if(v.pitch==ps_drum_pitch[lane]){drums[v.step]|=(uint16_t)(1u<<lane);break;}}}for(int j=0;j<64;j++)if(s->p.track[0].steps[j].accent)drums[j]|=1u<<11;
 int rows=u->part==0?12:8,rh=u->part==0?12:18;for(int i=0;i<rows;i++){int t=u->part==0?0:i;PSTrack*p=&s->p.track[t];int y=54+i*rh;rect(7,y,87,rh-2,(u->part==0?i==u->lane:i==u->part)?SELECTED:PANEL);text(10,y+(rh-7)/2,u->part==0?ps_drum_names[i]:ps_names[i],(u->part==0?i==11:i==u->part)?GOLD_INK:TEXT);for(int j=0;j<64;j++){bool on=u->part==0?(drums[j]&(1u<<i))!=0:onset[i][j];int x=98+j*9/2,ww=(j+1)*9/2-j*9/2-1;rect(x,y,ww,rh-2,j>=p->last?(on?INACTIVE:IDLE):(on?(u->part==0&&i==11?GOLD:colors[t]):j%4==0?ALT:GRID));}if(u->part==0||i==u->part)outline(97,y-1,p->last*9/2+1,rh,MINT);int h=ps_head(s,t);if(h>=0)rect(98+h*9/2+1,y,1,rh-2,HEAD);}
 for(int j=1;j<4;j++)rect(97+j*72,51,1,148,MUTED);
 PSTrack*p=&s->p.track[u->part];int head=ps_head(s,u->part);if(head<0)snprintf(b,sizeof(b),"LOOP 1-%d / IDLE / EDIT BAR %d",p->last,u->bar+1);else snprintf(b,sizeof(b),"LOOP 1-%d / STEP %d / EDIT BAR %d",p->last,head+1,u->bar+1);text(10,209,b,MUTED);text(10,224,newer?"NEW 3DS":"ORIGINAL 3DS",MUTED);text(180,224,theme_names[theme_id],MUTED);if(s->live[u->part].amount){snprintf(b,sizeof b,"LIVE RND %u%%",s->live[u->part].amount);text(300,224,b,MINT_INK);}}
static void draw_controls(PSUI*u,PSStudio*s){char b[30];
 const char*items[]={s->playing?"\002":"\001","\003","\004","CLR","R1","R2","CP","PS","..."};
 for(int j=0;j<9;j++){bool on=j==0||(j==1&&u->hist_pos)||(j==2&&u->hist_pos<u->hist_count)||(j==4&&u->overlay==3)||(j==7&&u->clip_kind)||(j==8&&u->overlay==2);button_size(tool_x[j],4,tool_w[j],20,items[j],on,MINT,j<3?2:1);}
 for(int i=0;i<8;i++)button(4+i*39,PART_Y,37,PART_H,shortnames[i],i==u->part,colors[i]);
 for(int j=0;j<6;j++)button(4+52*j,218,50,20,nav_label[j],u->page==nav_page[j],MINT);
 if(u->page==4)return;
 if(u->page==3){
 for(int j=0;j<5;j++)button(4+j*63,50,60,21,(const char*[]){"LITE","DARK","MINIMAL","V-WIN","V-909"}[j],u->theme==(unsigned)j,MINT);
 text(5,83,"RATE",MUTED);text(5,110,"BUF",MUTED);text(5,137,"FPS",MUTED);
 for(int j=0;j<3;j++){button(78+j*80,76,77,22,(const char*[]){"16 kHz","24 kHz","32 kHz"}[j],s->rate==(unsigned[]){16000,24000,32000}[j],MINT);button(78+j*80,103,77,22,(const char*[]){"16 ms","32 ms","48 ms"}[j],u->buffer_mode==(unsigned)j,MINT);button(78+j*80,130,77,22,(const char*[]){"15","30","60"}[j],u->fps_mode==(unsigned)j,MINT);}
 char d[64];snprintf(d,sizeof(d),"MIX MAX %u ms    DRAW MAX %u ms",u->mix_ms,u->draw_ms);text(5,157,d,TEXT);snprintf(d,sizeof(d),"QUEUE MIN %u/3    EMPTY %u",u->queue_min,u->queue_empty);text(5,170,d,u->queue_empty?RED_INK:MINT_INK);button(5,183,118,22,"RESET STATS",false,MINT);text(133,188,"RATE/BUF STOP PLAY",MUTED);text(133,198,"PCM16",MUTED);return;
 }if(u->page==2){text(4,51,"PART       LAST    DIV     DIR   SW",MINT_INK);for(int i=0;i<8;i++){PSTrack*t=&s->p.track[i];int y=63+i*18;text(5,y+4,ps_names[i],TEXT);snprintf(b,sizeof(b),"%d",t->last);button(68,y,40,16,b,false,MINT);button(111,y,53,16,ps_div_names[t->div],false,MINT);button(167,y,52,16,ps_dir_names[t->direction],false,MINT);snprintf(b,sizeof(b),"%d",t->swing);button(222,y,43,16,b,false,MINT);button(268,y,48,16,t->mute?"MUTED":"ON",!t->mute,MINT);}return;}
 for(int j=0;j<4;j++){snprintf(b,sizeof(b),"%d",j+1);button(4+j*27,CTX_Y,25,CTX_H,b,j==u->bar,GOLD);}PSTrack*t=&s->p.track[u->part];snprintf(b,sizeof(b),"LAST %d",t->last);button(255,CTX_Y,61,CTX_H,b,false,MINT);if(u->page==5){snprintf(b,sizeof b,"%uB",u->zoom);button(114,CTX_Y,28,CTX_H,b,false,MINT);button(144,CTX_Y,36,CTX_H,(const char*[]){"DRAW","SEL","LEN"}[u->tool],u->tool!=0,GOLD);button(182,CTX_Y,34,CTX_H,"O-",false,MINT);button(218,CTX_Y,34,CTX_H,"O+",false,MINT);return;}if(u->part){button(114,CTX_Y,31,CTX_H,"O-",false,MINT);button(148,CTX_Y,31,CTX_H,"O+",false,MINT);snprintf(b,sizeof(b),"%d BPM",s->p.bpm);button(182,CTX_Y,70,CTX_H,b,false,MINT);}else {snprintf(b,sizeof b,"%d BPM",s->p.bpm);button(182,CTX_Y,70,CTX_H,b,false,MINT);}}

static const char*scale_names[]={"CHROM","MAJOR","MINOR","DORIAN","MIXO"};
static const char*chord_names[]={"NOTE","OCT","TRIAD","7TH","SUS4"};
static const int scales[5][12]={{0,1,2,3,4,5,6,7,8,9,10,11},{0,2,4,5,7,9,11},{0,2,3,5,7,8,10},{0,2,3,5,7,9,10},{0,2,4,5,7,9,10}};
static int key_pitch(const PSUI*u,int degree){int n=u->scale?7:12;return (int)(12*(u->octave+1)+u->root)+scales[u->scale][degree%n]+12*(degree/n);}
static int key_notes(const PSUI*u,int degree,int *p){p[0]=key_pitch(u,degree);if(u->chord==0)return 1;if(u->chord==1){p[1]=p[0]+12;return 2;}if(u->chord==4){p[1]=p[0]+5;p[2]=p[0]+7;return 3;}p[1]=u->scale?key_pitch(u,degree+2):p[0]+4;p[2]=u->scale?key_pitch(u,degree+4):p[0]+7;if(u->chord==3){p[3]=u->scale?key_pitch(u,degree+6):p[0]+10;return 4;}return 3;}
static void draw_keys(PSUI*u,PSStudio*s){char b[20];PSTrack*t=&s->p.track[u->part];int st=u->bar*16+u->step;snprintf(b,sizeof b,"R %s",ns[u->root]);button(4,50,42,22,b,false,MINT);snprintf(b,sizeof b,"OCT %u",u->octave);button(48,50,41,22,b,false,MINT);button(91,50,68,22,scale_names[u->scale],false,MINT);button(161,50,60,22,chord_names[u->chord],u->chord!=0,GOLD);button(223,50,23,22,"<",false,MINT);snprintf(b,sizeof b,"S%02d",st+1);button(248,50,40,22,b,true,MINT);button(290,50,26,22,">",false,MINT);
 for(int i=0;i<12;i++){int p=key_pitch(u,i),x=4+(i%6)*52,y=78+(i/6)*68;note_name(b,sizeof b,p);unsigned face=(p%12==(int)u->root)?GOLD:colors[u->part];button_size(x,y,50,64,b,true,face,2);if(ps_find(t,st,p)>=0){outline(x+2,y+2,46,60,contrast(face));rect(x+4,y+4,4,4,contrast(face));}}
}

/* R1 opens this panel on melodic parts. A locked ROLL selection protects
   entire onset steps, including shared accent/slide/velocity metadata. */
static uint64_t random_locks(const PSUI*u,const PSTrack*t){
 uint64_t locks=0;if(!u->random_lock[u->part])return 0;
 for(unsigned j=0;j<t->count;j++)if(is_sel(u,t->notes[j]))locks|=(uint64_t)1<<t->notes[j].step;
 return locks;
}
static void draw_random(PSUI*u,PSStudio*s){
 PSRandom*r=&u->random[u->part];PSTrack*t=&s->p.track[u->part];char b[32],nn[12];
 rect(4,47,312,169,POPUP);outline(4,47,312,169,MUTED);
 snprintf(b,sizeof b,"RANDOM / BAR %d",u->bar+1);text(12,54,b,MINT_INK);
 button(251,50,60,17,"CLOSE",false,MINT);
 for(int j=0;j<15;j++){
  bool on=false;switch(j){
  case 0:snprintf(b,sizeof b,"ROOT %s",ns[r->root]);break;
  case 1:snprintf(b,sizeof b,"SCL %s",ps_random_scale_names[r->scale]);break;
  case 2:note_name(nn,sizeof nn,r->base);snprintf(b,sizeof b,"LOW %s",nn);break;
  case 3:snprintf(b,sizeof b,"RANGE %u OCT",r->octaves);break;
  case 4:snprintf(b,sizeof b,"DENS %u%%",r->density);break;
  case 5:snprintf(b,sizeof b,"RHY %s",(const char*[]){"EVEN","BEAT","OFFBEAT"}[r->rhythm]);break;
  case 6:snprintf(b,sizeof b,"VOICE %s",(const char*[]){"MONO","DUO","TRIAD"}[r->voices-1]);break;
  case 7:snprintf(b,sizeof b,"LEN %u-%u",r->len_min,r->len_max);break;
  case 8:snprintf(b,sizeof b,"VEL %u-%u",r->vel_min,r->vel_max);break;
  case 9:snprintf(b,sizeof b,"ACC %u%%",r->accent);break;
  case 10:snprintf(b,sizeof b,"SLD %u%%",r->slide);break;
  case 11:snprintf(b,sizeof b,"JUMP %u%%",r->jump);break;
  case 12:snprintf(b,sizeof b,"MUT %u%%",r->variation);break;
  case 13:{uint64_t m=random_locks(u,t);int n=0;while(m){n+=(int)(m&1u);m>>=1;}on=u->random_lock[u->part]!=0;snprintf(b,sizeof b,on?"LOCK %d STEPS":"LOCK OFF",n);break;}
  default:on=s->live[u->part].amount!=0;if(on)snprintf(b,sizeof b,"LIVE %u%%",s->live[u->part].amount);else snprintf(b,sizeof b,"LIVE OFF");break;
  }
  button(10+(j%3)*101,70+(j/3)*22,97,20,b,on,j==14?MINT:GOLD);
 }
 button(10,183,146,23,"GENERATE",true,MINT);button(161,183,146,23,"MUTATE",true,GOLD);
 const char*status=u->random_result<0?"NO CHANGE / CHECK LOOP OR LOCKS":u->random_result==1?"GENERATED / UNDO AVAILABLE":u->random_result==2?"MUTATED / UNDO AVAILABLE":"LIVE VARIES PITCH / VELOCITY";
 text(11,208,status,MUTED);
}
static void draw_bottom(PSUI*u,PSStudio*s){fb=ps_bottom;width=320;rect(0,0,320,240,BG);draw_controls(u,s);char b[24];PSTrack*t=&s->p.track[u->part];int q=u->bar*16,selected=q+u->step;unsigned col=colors[u->part];if(u->overlay==3){draw_random(u,s);return;}if(u->page==4){draw_keys(u,s);goto popup;}if(u->page==2||u->page==3)goto popup;
 int count=view_count(u),start=view_start(u);
 for(int j=0;j<count;j++){if(count>16&&j%4)continue;int x=step_x(j,count),w=step_x(j+(count>16?4:1),count)-x;snprintf(b,sizeof b,"%d",j%16+1);text(x+(w-((int)strlen(b)*6-1))/2,(u->part?STEP_Y:DRUM_STEP_Y)+2,b,start+j==selected?GOLD_INK:MUTED);}
 if(u->part==0||u->page==1){if(u->part==0){for(int i=0;i<12;i++)button(4+i*26,DRUM_Y,24,DRUM_H,ps_drum_names[i],i==u->lane,i==11?GOLD:col);}else{for(int j=0;j<16;j++){bool on=false;for(int n=0;n<t->count;n++)if(t->notes[n].step==q+j)on=true;rect(28+j*18,XOX_Y,16,XOX_H,on?col:OFF);if(j==u->step)outline(28+j*18,XOX_Y,16,XOX_H,GOLD);}}text(4,109,u->part==0?"TRG":"SEL",MUTED);text(4,128,"ACC",GOLD_INK);if(u->part)text(4,148,"SLD",MUTED);text(4,168,"VEL",MUTED);
 for(int j=0;j<16;j++){int k=q+j,x=28+j*18;PSStep a=t->steps[k];bool on=u->part==0?hit(t,k,ps_drum_pitch[u->lane]):j==u->step;rect(x,105,16,18,on?col:OFF);rect(x,125,16,18,a.accent?GOLD:OFF);if(u->part)rect(x,145,16,18,a.slide?SLIDE:OFF);rect(x,165,16,21,OFF);rect(x,186-a.vel*20/120,16,a.vel*20/120,k>=t->last?INACTIVE:col);if(k>=t->last)outline(x,105,16,81,MUTED);if(ps_head(s,u->part)==k)outline(x,105,16,81,TEXT);}
 if(u->part){for(int i=0;i<12;i++){int p=u->base+i;bool on=ps_find(t,selected,p)>=0;int x=4+i*26;char lab[12];note_name(lab,sizeof lab,p);button(x,190,24,22,lab,on,col);}}
 }else{
 /* Draw background cells and then note spans, O(12*64 + note count).
    A full-length note is visually continuous across its steps. */
 for(int r=0;r<12;r++){int p=u->base+11-r,y=note_row_y(r),h=note_row_y(r+1)-y-1;label(4,y+(h-7)/2,p);
 for(int j=0;j<count;j++){int k=start+j,x=step_x(j,count),w=step_x(j+1,count)-x;unsigned c=j/4%2?ALT:GRID;rect(x,y,w-1,h,k>=t->last?PANEL:c);}}
 for(unsigned n=0;n<t->count;n++){PSNote v=t->notes[n];int row=u->base+11-v.pitch;if(row<0||row>=12)continue;int a=cl(v.step-start,0,count),z=cl(v.step+v.len-start,0,count);if(a>=z)continue;
 int y=note_row_y(row),h=note_row_y(row+1)-y-1,x=step_x(a,count),w=step_x(z,count)-x-1;unsigned c=is_sel(u,v)?GOLD:col;
 int live=cl(t->last-start,a,z);if(live>a)rect(x,y,step_x(live,count)-x-1,h,c);if(z>live)rect(step_x(live,count),y,step_x(z,count)-step_x(live,count)-1,h,INACTIVE);
 if(v.step==start+a&&t->steps[v.step].accent)rect(x,y,cl(w,1,3),2,GOLD);
 if(v.step==start+a&&t->steps[v.step].slide)rect(x,y+h-2,cl(w,1,4),2,SLIDE);
 if(v.step+v.len==start+z&&w>=5)rect(x+w-2,y+1,1,h-2,contrast(c));
 if(is_sel(u,v))outline(x,y,w,h,contrast(c));
 }
 if(selected>=start&&selected<start+count&&u->pitch>=u->base&&u->pitch<u->base+12){int r=u->base+11-u->pitch,j=selected-start,y=note_row_y(r);outline(step_x(j,count),y,step_x(j+1,count)-step_x(j,count)-1,note_row_y(r+1)-y-1,GOLD);}
 int head=ps_head(s,u->part);if(head>=start&&head<start+count)rect(step_x(head-start,count),GRID_Y,1,GRID_H,HEAD);
 if(u->dragging){int x=cl(u->x0,28,315),y=cl(u->y0,GRID_Y,GRID_Y+GRID_H-1),xx=cl(u->x1,28,315),yy=cl(u->y1,GRID_Y,GRID_Y+GRID_H-1);if(u->tool==1&&u->page==5){int l=x<xx?x:xx,r=x>xx?x:xx,t=y<yy?y:yy,b=y>yy?y:yy;outline(l,t,r-l+1,b-t+1,GOLD_INK);}else{rect(xx-1,yy-3,3,7,HEAD);rect(xx-3,yy-1,7,3,HEAD);}}
   int n=ps_find(t,selected,u->pitch);int sc=selection_count(u,t);if(sc)snprintf(b,sizeof b,"%d SEL",sc);else snprintf(b,sizeof b,"LEN %d",n<0?1:t->notes[n].len);button(4,MOD_Y,62,MOD_H,b,false,MINT);snprintf(b,sizeof(b),"VEL %d",t->steps[selected].vel);button(69,MOD_Y,78,MOD_H,b,false,MINT);button(150,MOD_Y,76,MOD_H,"ACC",t->steps[selected].accent,GOLD);button(229,MOD_Y,87,MOD_H,"SLD",t->steps[selected].slide,SLIDE);}
 popup: if(u->overlay==2){rect(4,47,312,169,POPUP);outline(4,47,312,169,MUTED);text(12,54,"EDIT TOOLS",MINT_INK);button(251,50,60,17,"CLOSE",false,MINT);int sc=selection_count(u,t);if(sc)snprintf(b,sizeof b,"%d SELECTED",sc);else snprintf(b,sizeof b,"BAR %d%s",u->bar+1,u->part?"":" / LANE");text(12,70,b,MUTED);const char*cmd[]={"CHECK","DEMO","DUP NEXT","REPEAT PS","SHIFT <","SHIFT >","TRANS -","TRANS +"};for(int i=0;i<8;i++)button(10+(i%2)*151,83+(i/2)*31,147,27,cmd[i],false,MINT);return;}if(u->overlay==1){rect(4,50,312,164,POPUP);outline(4,50,312,164,MUTED);snprintf(b,sizeof(b),"%s / LAST",ps_names[u->part]);text(12,58,b,MINT_INK);button(251,54,60,18,"CLOSE",false,MINT);button(10,78,42,26,"-",false,MINT);snprintf(b,sizeof(b),"%d / 64 STEPS",t->last);button(56,78,208,26,b,true,MINT);button(268,78,42,26,"+",false,MINT);int vals[]={5,7,8,12,16,32,48,64};for(int i=0;i<8;i++){snprintf(b,sizeof(b),"%d",vals[i]);button(10+i%4*76,110+i/4*24,72,21,b,t->last==vals[i],MINT);}text(12,169,"NOTES OUTSIDE LOOP RETAINED",MUTED);button(200,190,110,19,"DONE",true,MINT);}}
void ui_draw(PSUI*u,PSStudio*s,bool audio_ok,bool is_new){theme_id=u->theme<5?u->theme:1;pal=&themes[theme_id];draw_top(u,s,audio_ok,is_new);draw_bottom(u,s);}
static void undo_save(PSUI*u,PSStudio*s){
 if(u->hist_pos==8){u->hist_start=(u->hist_start+1)%8;u->hist_pos--;}
 u->history[(u->hist_start+u->hist_pos)%8]=s->p;u->hist_pos++;u->hist_count=u->hist_pos;
}
static void history_step(PSUI*u,PSStudio*s,bool redo){
 if(redo?u->hist_pos>=u->hist_count:u->hist_pos==0)return;
 unsigned i=(u->hist_start+(redo?u->hist_pos:u->hist_pos-1))%8;
 swap_tmp=s->p;s->p=u->history[i];u->history[i]=swap_tmp;
 if(redo)u->hist_pos++;else u->hist_pos--;
 for(int t=0;t<8;t++)if(memcmp(&swap_tmp.track[t],&s->p.track[t],sizeof(PSTrack)))ps_reset_part(s,t);
 clear_sel(u);
}
static bool in_scope(PSUI*u,PSNote n,bool selected){return selected?is_sel(u,n):n.step>=u->bar*16&&n.step<u->bar*16+16;}
/* clip_kind: 1=melodic notes/step data, 2=drum hit lane, 3=global accent.
   Copy does not modify the project. Bar paste merges melodic events and replaces
   only the chosen drum lane (or AC lane). Selection is anchored at first onset. */
static void copy_scope(PSUI*u,PSStudio*s){
 PSTrack*t=&s->p.track[u->part];PSTrack*c=&u->clipboard;memset(c,0,sizeof *c);int a=u->bar*16,z=a+16;bool selected=u->part&&selection_count(u,t)>0;
 if(selected){a=64;z=0;for(unsigned i=0;i<t->count;i++)if(is_sel(u,t->notes[i])){PSNote n=t->notes[i];if(n.step<a)a=n.step;if(n.step+n.len>z)z=n.step+n.len;}}
 u->clip_span=z-a;u->clip_kind=u->part?1:u->lane==11?3:2;u->last_paste=-1;
 for(int i=a;i<z;i++)c->steps[i-a]=t->steps[i];
 for(unsigned i=0;i<t->count;i++){PSNote n=t->notes[i];if(in_scope(u,n,selected)&&(u->part||n.pitch==ps_drum_pitch[u->lane])){n.step-=a;c->notes[c->count++]=n;}}
}
static void paste_scope(PSUI*u,PSStudio*s,int at){
 if(!u->clip_kind||at<0||at>=64)return;
 unsigned kind=u->part?1:u->lane==11?3:2;if(kind!=u->clip_kind)return;
 PSTrack*t=&s->p.track[u->part],*c=&u->clipboard;int z=cl(at+(int)u->clip_span,at,64);
 undo_save(u,s);clear_sel(u);
 if(kind==2)ps_clear(t,at,z,ps_drum_pitch[u->lane]);
 for(int j=at;j<z;j++){if(kind==1)t->steps[j]=c->steps[j-at];else if(kind==3)t->steps[j].accent=c->steps[j-at].accent;}
 if(kind!=3)for(unsigned j=0;j<c->count;j++){PSNote n=c->notes[j];int st=at+n.step,p=kind==1?n.pitch:ps_drum_pitch[u->lane];if(st>=64)continue;int existing=ps_find(t,st,p);
 if(existing>=0){t->notes[existing].len=cl(n.len,1,64-st);}else ps_add(t,st,p,n.len);}
 u->last_paste=at;
}
static void clear_scope(PSUI*u,PSStudio*s){
 PSTrack*t=&s->p.track[u->part];bool sel=u->part&&selection_count(u,t)>0;int q=u->bar*16;
 undo_save(u,s);
 if(!u->part&&u->lane==11){for(int i=q;i<q+16;i++)t->steps[i].accent=0;}
 else if(sel){for(unsigned n=0;n<t->count;){if(is_sel(u,t->notes[n]))t->notes[n]=t->notes[--t->count];else n++;}}
 else ps_clear(t,q,q+16,u->part?-1:ps_drum_pitch[u->lane]);
 clear_sel(u);
}
static void transform_scope(PSUI*u,PSStudio*s,int shift,int pitch){
 PSTrack*t=&s->p.track[u->part];bool sel=u->part&&selection_count(u,t)>0;int q=u->bar*16;
 if(!u->part&&pitch)return;
 if(!u->part&&u->lane==11){undo_save(u,s);uint8_t old[16];for(int j=0;j<16;j++)old[j]=t->steps[q+j].accent;for(int j=0;j<16;j++)t->steps[q+(j+shift+16)%16].accent=old[j];return;}
 /* Validate bounds and duplicates before committing the transform. */
 static PSTrack tmp;tmp=*t;
 for(unsigned i=0;i<t->count;i++){PSNote n=t->notes[i];if(!in_scope(u,n,sel)||(!u->part&&n.pitch!=ps_drum_pitch[u->lane]))continue;
 int st=shift?(sel?cl((int)n.step+shift,0,63):q+((int)n.step-q+shift+16)%16):n.step;
 int p=(int)n.pitch+pitch;if(p<0||p>127)return;
 tmp.notes[i]=(PSNote){st,p,cl(n.len,1,64-st)};}
 uint8_t occupied[128][8]={{0}};for(unsigned i=0;i<tmp.count;i++){PSNote n=tmp.notes[i];uint8_t mask=(uint8_t)(1u<<(n.step%8));if(occupied[n.pitch][n.step/8]&mask)return;occupied[n.pitch][n.step/8]|=mask;}
 undo_save(u,s);*t=tmp;clear_sel(u);
}
static void setlast(PSUI*u,PSStudio*s,int n){undo_save(u,s);s->p.track[u->part].last=cl(n,1,64);ps_reset_part(s,u->part);}
static void vel(PSStep*a){a->vel=a->vel==20?60:a->vel==60?100:a->vel==100?120:20;}
static unsigned ui_rng=0x9de56u;static unsigned rnd(void){ui_rng^=ui_rng<<13;ui_rng^=ui_rng>>17;ui_rng^=ui_rng<<5;return ui_rng;}
static unsigned cycle25(unsigned n){return n>=100?0:n+25;}
static void sync_random(PSUI*u,PSStudio*s){
 int i=u->part;PSLiveRandom*l=&s->live[i];
 l->settings=u->random[i];l->locks=random_locks(u,&s->p.track[i]);l->amount=u->live_amount[i];
 l->seed=0x4a771d29u+(uint32_t)i*0x12345u;
}
static void random_tap(PSUI*u,PSStudio*s,int x,int y){
 int i=u->part;PSRandom*r=&u->random[i];PSTrack*t=&s->p.track[i];
 if(inside(x,y,251,50,60,17)){u->overlay=0;return;}
 if(y>=70&&y<180&&x>=10&&x<311){
  int row=(y-70)/22,col=(x-10)/101;
  if(row>=5||col>=3||(y-70)%22>=20||(x-10)%101>=97)return;
  switch(row*3+col){
  case 0:r->root=(r->root+1)%12;break;
  case 1:r->scale=(r->scale+1)%7;break;
  case 2:r->base=r->base>=108?24:r->base+12;break;
  case 3:r->octaves=r->octaves>=3?1:r->octaves+1;break;
  case 4:r->density=r->density>=100?0:r->density+25;break;
  case 5:r->rhythm=(r->rhythm+1)%3;break;
  case 6:r->voices=r->voices>=3?1:r->voices+1;break;
  case 7:
   if(r->len_min==2){r->len_min=1;r->len_max=8;}
   else if(r->len_max==1)r->len_max=2;
   else if(r->len_max==2)r->len_max=4;
   else if(r->len_max==4)r->len_min=2;
   else r->len_max=1;
   break;
  case 8:
   if(r->vel_min==60&&r->vel_max==120){r->vel_min=20;}
   else if(r->vel_min==20){r->vel_min=100;r->vel_max=100;}
   else if(r->vel_min==100){r->vel_min=60;r->vel_max=100;}
   else r->vel_max=120;
   break;
  case 9:r->accent=cycle25(r->accent);break;
  case 10:r->slide=cycle25(r->slide);break;
  case 11:r->jump=cycle25(r->jump);break;
  case 12:r->variation=cycle25(r->variation);break;
  case 13:u->random_lock[i]^=1;break;
  case 14:u->live_amount[i]=cycle25(s->live[i].amount);break;
  }
  u->random_result=0;sync_random(u,s);return;
 }
 bool gen=inside(x,y,10,183,146,23),mut=inside(x,y,161,183,146,23);
 if(gen||mut){
  static PSTrack candidate;candidate=*t;
  u->random_seed+=0x9e3779b9u;
  if(ps_random_apply(&candidate,r,u->bar*16,u->bar*16+16,random_locks(u,t),mut,u->random_seed)){
   undo_save(u,s);*t=candidate;u->random_result=gen?1:2;
   /* Keep clocks and current voices running. New onsets use edited data. */
  }else u->random_result=-1;
 }
}
void ui_tap(PSUI*u,PSStudio*s,int x,int y){PSTrack*t=&s->p.track[u->part];int q=u->bar*16,k=q+u->step;
 if(y>=4&&y<24){int cmd=-1;for(int j=0;j<9;j++)if(inside(x,y,tool_x[j],4,tool_w[j],20))cmd=j;
 if(cmd==0){if(s->playing)ps_stop(s);else ps_start(s);}
 else if(cmd==1)history_step(u,s,false);else if(cmd==2)history_step(u,s,true);
 else if(cmd==3)clear_scope(u,s);
 else if(cmd==4&&u->part){u->overlay=u->overlay==3?0:3;u->random_result=0;u->live_amount[u->part]=s->live[u->part].amount;}
 else if(cmd==4||cmd==5){undo_save(u,s);clear_sel(u);if(cmd==4){if(!u->part&&u->lane==11){for(int i=q;i<q+16;i++)t->steps[i].accent=rnd()%4==0;}else{int pitch=u->part?u->base:ps_drum_pitch[u->lane];ps_clear(t,q,q+16,u->part?-1:pitch);for(int i=q;i<q+16;i++)if(rnd()%4==0)ps_add(t,i,u->part?pitch+(int)(rnd()%12):pitch,1);}}else for(int i=q;i<q+16;i++)t->steps[i].vel=(uint8_t[]){20,60,100,120}[rnd()%4];}
 else if(cmd==6)copy_scope(u,s);else if(cmd==7)paste_scope(u,s,q);else if(cmd==8)u->overlay=u->overlay==2?0:2;
 return;}
 if(y>=PART_Y&&y<PART_Y+PART_H){if(x>=4&&x<316&&(x-4)%39<37)ui_part(u,(x-4)/39);return;}
 if(y>=218&&y<238){for(int j=0;j<6;j++)if(inside(x,y,4+52*j,218,50,20)){u->page=nav_page[j];if(!u->part&&(u->page==4||u->page==5))ui_part(u,1);u->overlay=0;u->dragging=false;clear_sel(u);break;}return;}
 if(u->overlay==3){random_tap(u,s,x,y);return;}
 if(u->overlay==2){if(inside(x,y,251,50,60,17)){u->overlay=0;return;}
 for(int j=0;j<8;j++)if(inside(x,y,10+(j%2)*151,83+(j/2)*31,147,27)){
 u->overlay=0;
 if(j==0){undo_save(u,s);ps_soundcheck(s);ui_part(u,1);u->page=0;u->bar=u->step=0;u->base=u->pitch=48;}
 else if(j==1){undo_save(u,s);ps_demo(s);clear_sel(u);}
 else if(j==2){if(u->bar<3){copy_scope(u,s);paste_scope(u,s,q+16);u->bar++;}}
 else if(j==3){if(u->last_paste>=0){int at=u->last_paste+(int)u->clip_span;if(at<64){paste_scope(u,s,at);u->bar=at/16;u->step=at%16;}}}
 else if(j==4||j==5)transform_scope(u,s,j==4?-1:1,0);else transform_scope(u,s,0,j==6?-1:1);
 return;}return;}
 if(u->overlay==1){if((y<73&&x>249)||(y>=190&&x>=200)){u->overlay=0;return;}if(y>=78&&y<104){if(x<53)setlast(u,s,t->last-1);else if(x>=268)setlast(u,s,t->last+1);}else if(y>=110&&y<155){int j=(x-10)/76+((y-110)/24)*4;int vals[]={5,7,8,12,16,32,48,64};if(x>=10&&j>=0&&j<8)setlast(u,s,vals[j]);}return;}
 if(u->page==3){if(y>=50&&y<71&&x>=4&&x<317){u->theme=(unsigned)cl((x-4)/63,0,4);return;}if(x>=78&&x<315){unsigned j=(unsigned)(x-78)/80;if(j<3){if(y>=76&&y<98){ps_set_rate(s,(unsigned[]){16000,24000,32000}[j]);}else if(y>=103&&y<125&&u->buffer_mode!=j){ps_stop(s);u->buffer_mode=j;}else if(y>=130&&y<152)u->fps_mode=j;}}if(x<124&&y>=183&&y<205)u->reset_stats=true;return;}
 if(u->page==4){if(y>=50&&y<72){if(x<47)u->root=(u->root+1)%12;else if(x<90)u->octave=u->octave>=6?1:u->octave+1;else if(x<160)u->scale=(u->scale+1)%5;else if(x<222)u->chord=(u->chord+1)%5;else if(x<247||x>=290){int st=cl(k+(x<247?-1:1),0,63);u->bar=st/16;u->step=st%16;}return;}if(x>=4&&x<316&&y>=78&&y<210){int c=(x-4)/52,r=(y-78)/68;if(c<6&&r<2&&(x-4)%52<50&&(y-78)%68<64){int pitches[4],n=key_notes(u,r*6+c,pitches);bool all=true;for(int a=0;a<n;a++)if(ps_find(t,k,pitches[a])<0)all=false;undo_save(u,s);for(int a=0;a<n;a++){if(all)ps_clear(t,k,k+1,pitches[a]);else ps_add(t,k,pitches[a],1);}u->pitch=pitches[0];}return;}return;}
 if(u->page==2){if(y>=63&&y<207){int i=(y-63)/18;PSTrack*a=&s->p.track[i];if(x<68){ui_part(u,i);return;}if(x<110){ui_part(u,i);u->overlay=1;return;}undo_save(u,s);if(x<166)a->div=(a->div+1)%6;else if(x<221)a->direction=(a->direction+1)%4;else if(x<267)a->swing=a->swing>=70?50:a->swing+5;else a->mute=!a->mute;ps_reset_part(s,i);}return;}
 if(y>=CTX_Y&&y<CTX_Y+CTX_H){if(x>=4&&x<112&&(x-4)%27<25){u->bar=cl((x-4)/27,0,3);clear_sel(u);}else if(x>=255&&x<316)u->overlay=1;else if(u->page==5){if(x>=114&&x<142)u->zoom=u->zoom==4?1:u->zoom*2;else if(x>=144&&x<180)u->tool=(u->tool+1)%3;else if((x>=182&&x<216)||(x>=218&&x<252)){u->base=cl(u->base+(x<218?-12:12),0,108);u->pitch=u->base;}clear_sel(u);}else if(u->part&&((x>=114&&x<145)||(x>=148&&x<179))){u->base=cl(u->base+(x<148?-12:12),0,108);u->pitch=u->base;}else if(x>=182&&x<252){undo_save(u,s);s->p.bpm=s->p.bpm>=160?80:s->p.bpm+5;}return;}
 int sy=u->part?STEP_Y:DRUM_STEP_Y;
 if(y>=sy&&y<sy+STEP_H){if(x>=28&&x<316)cursor(u,step_at(u,x),u->pitch);return;}
 if(!u->part||u->page==1){if(!u->part&&y>=DRUM_Y&&y<DRUM_Y+DRUM_H){if(x>=4&&x<316&&(x-4)%26<24)u->lane=cl((x-4)/26,0,11);return;}if(u->part&&y>=XOX_Y&&y<XOX_Y+XOX_H){if(x>=28&&x<316)u->step=cl((x-28)/18,0,15);return;}if(y>=105&&y<186&&x>=28){u->step=cl((x-28)/18,0,15);k=q+u->step;undo_save(u,s);if(y<123&&!u->part){if(u->lane==11)t->steps[k].accent^=1;else ps_toggle(t,k,ps_drum_pitch[u->lane]);}else if(y>=125&&y<143)t->steps[k].accent^=1;else if(y>=145&&y<163&&u->part)t->steps[k].slide^=1;else if(y>=165){int v=cl((185-y)/5,0,3);t->steps[k].vel=(uint8_t[]){20,60,100,120}[v];}return;}if(u->part&&y>=190&&y<213){int p=u->base+cl((x-4)/26,0,11);undo_save(u,s);ps_toggle(t,k,p);u->pitch=p;}return;}
 if(y>=GRID_Y&&y<GRID_Y+GRID_H&&x>=28&&x<316){ui_touch_begin(u,s,x,y);ui_touch_end(u,s,x,y);return;}if(y>=MOD_Y&&y<MOD_Y+MOD_H){if(inside(x,y,4,MOD_Y,62,MOD_H)){undo_save(u,s);int n=ps_find(t,k,u->pitch);if(n>=0)t->notes[n].len=t->notes[n].len>=8?1:cl(t->notes[n].len+1,1,64-k);}else if(inside(x,y,69,MOD_Y,78,MOD_H)){undo_save(u,s);vel(&t->steps[k]);}else if(inside(x,y,150,MOD_Y,76,MOD_H)){undo_save(u,s);t->steps[k].accent^=1;}else if(inside(x,y,229,MOD_Y,87,MOD_H)){undo_save(u,s);t->steps[k].slide^=1;}}}

static bool grid_touch(const PSUI*u,int x,int y){return u->part&&(!u->overlay)&&(u->page==0||u->page==5)&&inside(x,y,28,GRID_Y,288,GRID_H);}
void ui_touch_begin(PSUI*u,PSStudio*s,int x,int y){u->dragging=false;if(grid_touch(u,x,y)){u->dragging=true;u->x0=u->x1=x;u->y0=u->y1=y;}else ui_tap(u,s,x,y);}
void ui_touch_move(PSUI*u,int x,int y){if(u->dragging){u->x1=cl(x,28,315);u->y1=cl(y,GRID_Y,GRID_Y+GRID_H-1);}}
void ui_touch_cancel(PSUI*u){u->dragging=false;}
void ui_touch_end(PSUI*u,PSStudio*s,int x,int y){
 if(!u->dragging)return;
 ui_touch_move(u,x,y);u->dragging=false;
 PSTrack*t=&s->p.track[u->part];int a=step_at(u,u->x0),z=step_at(u,u->x1),p=pitch_at(u,u->y0),p2=pitch_at(u,u->y1),mode=u->page==5?(int)u->tool:0;
 bool moved=(a!=z||p!=p2);int n=note_at(t,a,p);
 if(mode==1){clear_sel(u);if(!moved){if(n>=0){select_note(u,t->notes[n]);cursor(u,t->notes[n].step,p);}else cursor(u,a,p);}
 else{int l=a<z?a:z,r=a>z?a:z,lo=p<p2?p:p2,hi=p>p2?p:p2;for(unsigned i=0;i<t->count;i++){PSNote v=t->notes[i];if(v.pitch>=lo&&v.pitch<=hi&&v.step<=r&&v.step+v.len>l)select_note(u,v);}cursor(u,a,p);}return;}
 clear_sel(u);if(mode==2){if(n<0){cursor(u,a,p);return;}PSNote v=t->notes[n];cursor(u,v.step,v.pitch);if(moved){undo_save(u,s);t->notes[n].len=cl(z-v.step+1,1,64-v.step);}return;}
 if(n>=0){PSNote v=t->notes[n];if(!moved){undo_save(u,s);t->notes[n]=t->notes[--t->count];cursor(u,a,p);return;}
 int st=cl((int)v.step+z-a,0,64-v.len),np=cl((int)v.pitch+p2-p,0,127),other=ps_find(t,st,np);if(other>=0&&other!=n){cursor(u,v.step,v.pitch);return;}
 undo_save(u,s);t->notes[n].step=st;t->notes[n].pitch=np;cursor(u,st,np);return;}
 int st=z<a?z:a,len=z<a?a-z+1:z-a+1;if(!moved)len=1;
 if(t->count<PS_MAX_NOTES&&ps_find(t,st,p)<0){undo_save(u,s);ps_add(t,st,p,len);}cursor(u,st,p);
}
