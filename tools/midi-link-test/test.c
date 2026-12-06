#include "probe.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void le(FILE*f,unsigned v,unsigned n){while(n--){fputc(v&255,f);v>>=8;}}
static void wave(const char*path,const int16_t*a,size_t n,unsigned rate){
    FILE*f=fopen(path,"wb");assert(f);
    fwrite("RIFF",1,4,f);le(f,36+2*n,4);fwrite("WAVEfmt ",1,8,f);
    le(f,16,4);le(f,1,2);le(f,1,2);le(f,rate,4);le(f,2*rate,4);
    le(f,2,2);le(f,16,2);fwrite("data",1,4,f);le(f,2*n,4);
    for(size_t i=0;i<n;i++)le(f,(uint16_t)a[i],2);
    assert(!ferror(f));fclose(f);
}
int main(int argc,char**argv){
    const unsigned rates[]={32000,32728,47605},hz[]={1000,4000,8000,11000,14000,18000,20000};
    for(unsigned r=0;r<3;r++){
        unsigned fs=rates[r];size_t n=probe_frames(fs);
        int16_t *a=malloc(n*sizeof(*a)),*b=malloc(n*sizeof(*b));assert(a&&b);
        assert(!probe_fill(a,n-1,fs));assert(!probe_fill(a,n,0));
        assert(probe_fill(a,n,fs)&&probe_fill(b,n,fs));assert(!memcmp(a,b,n*sizeof(*a)));
        for(size_t i=0;i<n;i++){assert(a[i]>=-PROBE_PEAK&&a[i]<=PROBE_PEAK);if(i<fs||i>=10*fs)assert(a[i]==0);}
        for(unsigned k=0;k<7;k++){
            size_t start=(k+1)*fs+fs/5,end=start+fs/2;unsigned crossings=0;
            int sign=0;for(size_t i=start;i<end;i++){int s=(a[i]>0)-(a[i]<0);if(s){if(sign&&s!=sign)crossings++;sign=s;}}
            if(hz[k]*2>=fs)assert(crossings==0);
            else{assert(crossings+4>=hz[k]&&crossings<=hz[k]+4);}
        }
        for(unsigned k=8;k<=9;k++){unsigned active=0;for(size_t i=k*fs;i<(k+1)*fs;i++)active+=a[i]!=0;assert(active>fs/3);}
        if(argc>1){char path[512];snprintf(path,sizeof path,"%s/probe-%u.wav",argv[1],fs);wave(path,a,n,fs);}
        printf("PASS %u Hz: 12 s, bounded, deterministic, tones and FSK\n",fs);free(a);free(b);
    }
}
