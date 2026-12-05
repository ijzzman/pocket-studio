#include "fixture.h"
#include <stdio.h>
#include <assert.h>
static PSStudio s;
static PSUI u;
static void save(const char*path,const unsigned char*src,size_t n){FILE*f=fopen(path,"wb");assert(f);assert(fwrite(src,1,n,f)==n);fclose(f);}
int main(int argc,char **argv){assert(argc==2);for(int t=0;t<5;t++)for(int p=0;p<PREVIEW_CASES;p++){fixture(&s,&u,t,p);char b[512];snprintf(b,sizeof b,"%s/host-%d-%d-top.rgb",argv[1],t,p);save(b,ps_top,sizeof ps_top);snprintf(b,sizeof b,"%s/host-%d-%d-bottom.rgb",argv[1],t,p);save(b,ps_bottom,sizeof ps_bottom);}return 0;}
