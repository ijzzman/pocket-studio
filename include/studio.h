#ifndef STUDIO_H
#define STUDIO_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#define PS_TRACKS 8
#define PS_STEPS 64
#define PS_MAX_NOTES 768
#define PS_VOICES 40
#define PS_RATE 32000
#define PS_RELEASE 320
#define PS_DRUMS 12
typedef struct { uint8_t step,pitch,len; } PSNote;
typedef struct { uint8_t vel,accent,slide; } PSStep;
typedef struct { PSNote notes[PS_MAX_NOTES]; PSStep steps[PS_STEPS]; uint16_t count; uint8_t last,div,swing,direction,mute; } PSTrack;
typedef struct { PSTrack track[PS_TRACKS]; uint16_t bpm; } PSProject;
typedef struct { int8_t head,last_voice; uint8_t running; uint32_t ordinal,wait; } PSClock;
typedef struct { uint8_t active,track,pitch,drum; uint32_t phase,inc,target; int32_t remain,glide_delta; uint16_t glide,age; int32_t gain; } PSVoice;
/* Session randomiser settings are deliberately outside the stored note project. */
typedef struct {
 uint8_t root,scale,base,octaves,density,rhythm,voices,len_min,len_max,vel_min,vel_max,accent,slide,jump,variation;
} PSRandom;
typedef struct { PSRandom settings; uint64_t locks; uint32_t seed; uint8_t amount; } PSLiveRandom;
typedef struct { int delta,velocity; } PSLiveChange;
typedef struct { PSProject p; PSLiveRandom live[PS_TRACKS]; PSClock clock[PS_TRACKS]; PSVoice voice[PS_VOICES]; uint32_t inc[128],noise,rate; int16_t wave[256]; bool playing; } PSStudio;
extern const char *const ps_names[PS_TRACKS];
extern const char *const ps_drum_names[PS_DRUMS];
extern const int ps_drum_pitch[PS_DRUMS];
extern const char *const ps_div_names[6];
extern const char *const ps_dir_names[4];
extern const char *const ps_random_scale_names[7];
void ps_random_defaults(PSRandom *r);
bool ps_random_in_scale(int pitch,unsigned root,unsigned scale);
/* Generate replaces unlocked onsets in [first,end), clamped to LAST.
   Mutate preserves onset/voice count. Capacity failure is atomic. */
bool ps_random_apply(PSTrack *t,const PSRandom *r,int first,int end,uint64_t locks,bool mutate,uint32_t seed);
/* Pure, rate-independent per-onset transform; never changes stored notes. */
PSLiveChange ps_random_live(const PSLiveRandom *r,int track,int step,uint32_t ordinal,int lo,int hi,int count,int velocity);
void ps_init(PSStudio *s);
void ps_set_rate(PSStudio *s,unsigned rate);
void ps_demo(PSStudio *s);
void ps_soundcheck(PSStudio *s);
void ps_start(PSStudio *s);
void ps_stop(PSStudio *s);
void ps_reset_part(PSStudio *s,int t);
bool ps_add(PSTrack *t,int step,int pitch,int len);
int ps_find(const PSTrack *t,int step,int pitch);
bool ps_toggle(PSTrack *t,int step,int pitch);
void ps_clear(PSTrack *t,int start,int end,int pitch);
bool ps_has_events(const PSTrack *t);
unsigned ps_step_samples(const PSStudio *s,int track,unsigned ordinal);
int ps_head(const PSStudio *s,int track);
void ps_render(PSStudio *s,int16_t *out,size_t frames);
#endif
