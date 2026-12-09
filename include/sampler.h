#ifndef SAMPLER_H
#define SAMPLER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PS_MAX_SAMPLES 16
#define PS_MAX_RATE 32730u
#define PS_MAX_SECONDS 30u
#define PS_MAX_BEATS 64
#define PS_POOL_BYTES (12u*1024u*1024u)
#define PS_MON_CAP 8192u
#define PS_DELAY_CAP (PS_MAX_RATE*6u+2u)
#define PS_RACK_MAX 8
#define PS_Q32 4294967296ULL
#define PS_PITCH_MIN (-48)
#define PS_PITCH_MAX 24
#define PS_GAIN_ONE 65536u
#define PS_GAIN_MAX (256u*PS_GAIN_ONE)
#define PS_FADE_MAX 500u
#define PS_CURVES 3u

typedef enum {FX_DRY,FX_FILTER,FX_DELAY,FX_DRIVE,FX_CRUSH,FX_TREM,FX_REVERB,FX_RING,FX_GATE,FX_REPEAT,FX_REVERSE,FX_FLANGE,FX_RESONATE,FX_FREEZE,FX_COUNT} FxType;
typedef enum {MON_OFF,MON_DRY,MON_WET} Monitor;
typedef struct {uint32_t gain;unsigned fade_in,fade_out,seam,curve;bool reverse;} SampleEdit;
typedef struct {int16_t *pcm;uint32_t frames,rate,start,end;unsigned id,bars;bool mapped;uint32_t marks[PS_MAX_BEATS+1];SampleEdit edit;} Sample;
typedef struct {int32_t low,band;int16_t delay[PS_DELAY_CAP];unsigned write,phase,hold_count,delay_from,delay_to,delay_fade;int16_t held;} FxState;
typedef enum {MODE_TAPE,MODE_FREE,MODE_SLICE,MODE_STRETCH,MODE_COUNT} PlayMode;
typedef struct {int32_t last,from;unsigned left;bool valid;} VoiceRamp;
typedef struct {int sample;unsigned volume;bool enabled;int nudge_ms,pitch;unsigned route,mode,send;uint64_t free_pos,grain[2],tape_phase;unsigned grain_tick;bool grain_ready,tape_ready;uint32_t head;VoiceRamp ramp;} Track;
typedef struct {
    Sample pool[PS_MAX_SAMPLES];unsigned count;size_t bytes;
    int selected;bool preview,preview_mapped;uint64_t preview_pos,preview_beat;unsigned preview_bar;unsigned preview_volume;VoiceRamp preview_ramp;
    Track track[4];bool playing;unsigned bpm,master_volume;uint64_t beat,beat_step;
    unsigned rate,monitor_volume,gain;bool limiter;unsigned limited,raw_clipping,output_limited;int output_peak;Monitor monitor;bool wet,recording,pending;
    int16_t *take;uint32_t take_len,take_cap,take_rate;
    FxType fx[2];FxState state[2],bus_state[2];unsigned param[2][2];bool fx_sync;unsigned preview_route;bool xy,hold;int x,y;unsigned rack;int32_t rack_state[PS_RACK_MAX];
    int16_t monitor_fifo[PS_MON_CAP];unsigned mon_read,mon_count;
    int16_t scope[512];unsigned scope_write;int raw_peak,input_peak,wet_peak;
    unsigned fifo_overflow,fifo_missing,clipping;bool metronome;uint64_t last_click_beat;unsigned click_left;
} Sampler;
extern const char *const ps_fx_names[FX_COUNT];
extern const char *const ps_fx_params[FX_COUNT][2];
extern const char *const ps_modes[MODE_COUNT];
unsigned ps_delay_ms(const Sampler *s,unsigned slot);
const char *ps_division_name(unsigned p);
void ps_stop_preview(Sampler *s);
void ps_init(Sampler *s,unsigned rate);
void ps_dispose(Sampler *s);
bool ps_rate(Sampler *s,unsigned rate);
void ps_tempo(Sampler *s,unsigned bpm);
void ps_clear_monitor(Sampler *s);
void ps_set_monitor(Sampler *s,Monitor mon);
void ps_circle(Sampler *s,int x,int y,bool active);
void ps_set_fx(Sampler *s,unsigned slot,FxType type);
bool ps_begin_take(Sampler *s);
void ps_end_take(Sampler *s);
void ps_capture(Sampler *s,const int16_t *pcm,size_t n);
void ps_render(Sampler *s,int16_t *stereo,size_t n);
bool ps_add_copy(Sampler *s,unsigned id,const int16_t *pcm,uint32_t frames,unsigned rate);
void ps_select(Sampler *s,int i,bool audition);
void ps_trim(Sample *p,uint32_t start,uint32_t end);
void ps_grid(Sample *p,unsigned bars);
bool ps_grid_marker(Sample *p,unsigned marker,uint32_t frame);
bool ps_marker(Sample *p,unsigned marker,uint32_t frame);
bool ps_assign(Sampler *s,unsigned track);
void ps_start(Sampler *s);
bool ps_save_take(Sampler *s,const char *folder);
bool ps_save_map(Sample *p,const char *folder);
bool ps_crop_copy(Sampler *s,const char *folder,bool normalize);
bool ps_map_copy(Sampler *s,const char *folder);
bool ps_map_copy_range(Sampler *s,const char *folder,unsigned first,unsigned count);
void ps_normalize_live(Sample *p,bool enabled);
uint32_t ps_fade_weight(uint32_t q,unsigned curve);
uint32_t ps_envelope(const Sample *p,uint32_t pos,uint32_t lo,uint32_t hi);
uint32_t ps_source_head(const Sample *p,uint32_t pos,uint32_t lo,uint32_t hi);
uint32_t ps_nearest_zero(const Sample *p,uint32_t frame,unsigned radius);
bool ps_trim_preserve(Sample *p,uint32_t start,uint32_t end);
void ps_smooth_sample(Sampler *s,int sample_index);
void ps_smooth_track(Sampler *s,unsigned track);
bool ps_save_session(const Sampler *s,const char *folder);
bool ps_load_session(Sampler *s,const char *folder);
bool ps_load_pool(Sampler *s,const char *folder);
#endif
