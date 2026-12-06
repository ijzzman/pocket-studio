#include "probe.h"
#include <math.h>
#include <string.h>
static const unsigned tones[]={1000,4000,8000,11000,14000,18000,20000};
static uint32_t advance(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
static uint32_t phase_step(unsigned hz,unsigned rate){return (uint32_t)(((uint64_t)hz<<32)/rate);}
size_t probe_frames(unsigned rate){
    return (rate==32000||rate==32728||rate==47605)?(size_t)rate*PROBE_SECONDS:0;
}
int probe_fill(int16_t *dst,size_t capacity,unsigned rate){
    size_t frames=probe_frames(rate);
    if(!dst||!frames||capacity<frames)return 0;
    int16_t table[1024];
    for(unsigned i=0;i<1024;i++)table[i]=(int16_t)lround(PROBE_PEAK*sin(6.283185307179586*i/1024.0));
    memset(dst,0,frames*sizeof(*dst));
    unsigned guard=rate/10,fade=rate/200;
    uint32_t low=phase_step(4000,rate),high=phase_step(8000,rate);
    for(unsigned slot=1;slot<=9;slot++){
        unsigned hz=slot<=7?tones[slot-1]:4000;
        if(hz*2>=rate)continue;
        unsigned baud=slot==8?1000:slot==9?4000:0;
        uint32_t phase=0,clock=0,rng=0x6d2b79f5u;
        uint32_t inc=baud?(rng&1?high:low):phase_step(hz,rate);
        for(unsigned j=guard;j<rate-guard;j++){
            unsigned gain=fade,edge=j-guard,end=rate-guard-1-j;
            if(edge<gain)gain=edge;
            if(end<gain)gain=end;
            dst[(size_t)slot*rate+j]=(int16_t)((int)table[phase>>22]*(int)gain/(int)fade);
            phase+=inc;
            if(baud){clock+=baud;if(clock>=rate){clock-=rate;rng=advance(rng);inc=rng&1?high:low;}}
        }
    }
    return 1;
}
