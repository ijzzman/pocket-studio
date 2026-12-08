/* Pocket Studio original palette and raster primitives, adapted for Sampler. */
#include "font.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
static unsigned char ps_top[400*240*3],ps_bottom[320*240*3];
static unsigned char *fb;static int width;
static int cl(int n,int a,int b){return n<a?a:n>b?b:n;}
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
static void rect(int x,int y,int w,int h,unsigned c){int l=cl(x,0,width),r=cl(x+w,0,width),t=cl(y,0,240),b=cl(y+h,0,240);for(int xx=l;xx<r;xx++){unsigned char*p=fb+(xx*240+240-b)*3;for(int yy=b;yy>t;yy--){*p++=c;*p++=c>>8;*p++=c>>16;}}}
static void outline(int x,int y,int w,int h,unsigned c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static inline void pixel(int x,int y,unsigned c){if((unsigned)x>=(unsigned)width||(unsigned)y>=240u)return;unsigned char*p=fb+(x*240+239-y)*3;*p++=c;*p++=c>>8;*p=c>>16;}
static unsigned contrast(unsigned c){unsigned lum=54*((c>>16)&255)+183*((c>>8)&255)+19*(c&255);return lum>136*256?0x000000u:0xffffffu;}
static void textsize(int x,int y,const char*s,unsigned c,int scale){for(;*s;s++,x+=6*scale){unsigned ch=(unsigned char)*s;const unsigned char *bits=ch>=1&&ch<=4?symbols[ch-1]:glyph[(ch>=32&&ch<=126?ch:'?')-32];for(int r=0;r<7;r++)for(int k=0;k<5;k++)if(bits[r]&(16>>k)){if(scale==1)pixel(x+k,y+r,c);else rect(x+2*k,y+2*r,2,2,c);}}}
static void text(int x,int y,const char*s,unsigned c){textsize(x,y,s,c,1);}
static void bevel(int x,int y,int w,int h,bool on){if(theme_id!=3)return;unsigned a=on?0x404040u:0xffffffu,b=on?0xffffffu:0x404040u;rect(x,y,w,1,a);rect(x,y+1,1,h-2,a);rect(x,y+h-1,w,1,b);rect(x+w-1,y+1,1,h-2,b);}
static void button_size(int x,int y,int w,int h,const char*s,bool on,unsigned color,int scale){unsigned face=on?color:OFF;rect(x,y,w,h,face);bevel(x,y,w,h,on);char label[32];int count=(w-2+scale)/(6*scale);if(count<1)count=1;if(count>31)count=31;snprintf(label,sizeof label,"%.*s",count,s);int z=((int)strlen(label)*6-1)*scale;unsigned ink=contrast(face);textsize(x+(w-z)/2,y+(h-7*scale)/2,label,ink,scale);if(on&&theme_id==2)outline(x,y,w,h,0x000000u);}
static void button(int x,int y,int w,int h,const char*s,bool on,unsigned color){button_size(x,y,w,h,s,on,color,1);}
