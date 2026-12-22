/* MYSTIC INLAY -- adaptive audio mixer (C99). Four synchronised stems per cue, a tape that can drag, and a sampled SFX bank. */
#ifndef MIXER_H
#define MIXER_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Mixer Mixer;
Mixer *mx_open(int rate);
void mx_close(Mixer *m);
void mx_render(Mixer *m, float *stereo, int frames);                 /* called from the audio thread, under lock */
/* start a cue: 4 ogg stems held in memory (mixer takes no ownership), crossfading from the old one */
int  mx_cue(Mixer *m, const unsigned char *const data[4], const int len[4], float bpm, float fade_s);
void mx_levels(Mixer *m, const float lv[4]);                          /* target stem gains */
void mx_tape(Mixer *m, float rate, float wow, float lowpass01);       /* rate 1 = true; lowpass01 1 = open */
void mx_master(Mixer *m, float music, float sfx);
double mx_beat(Mixer *m);                                             /* musical position of the current cue in beats */
int  mx_sfx_load(Mixer *m, int id, const unsigned char *data, int len);
void mx_sfx(Mixer *m, int id, float gain, float pan, float semitones, float send);
/* one speaking voice, streamed from an ogg the caller keeps alive; the music makes room for it. Returns its length in seconds. */
float mx_say(Mixer *m, const unsigned char *data, int len, float gain, float send);
void mx_hush(Mixer *m);                                               /* lets the voice die away */
int  mx_speaking(Mixer *m);
float mx_peak(Mixer *m);
#ifdef __cplusplus
}
#endif
#endif
