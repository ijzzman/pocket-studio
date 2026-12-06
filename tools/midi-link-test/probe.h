#ifndef PS_MIDI_LINK_PROBE_H
#define PS_MIDI_LINK_PROBE_H
#include <stddef.h>
#include <stdint.h>
#define PROBE_SECONDS 12u
#define PROBE_MAX_RATE 47605u
#define PROBE_PEAK 4096
/* Mono, left-channel test signal. These are diagnostic tones and FSK,
   NOT USAMO-compatible or MIDI electrical signals. */
size_t probe_frames(unsigned rate);
int probe_fill(int16_t *dst,size_t capacity,unsigned rate);
#endif
