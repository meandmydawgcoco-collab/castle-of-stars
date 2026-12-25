/* renders Mario 64's tunes with its own sound engine: render64 <seq> <seconds> <out.raw> (32 kHz, stereo, 16 bit) */
#include <ultra64.h>
#include <stdio.h>
#include <stdlib.h>
#include "sm64.h"
#include "audio/external.h"
extern void audio_init(void); extern void sound_init(void); extern void create_next_audio_buffer(s16 *samples, u32 num_samples); extern void audio_signal_game_loop_tick(void);
int main(int c, char **v) {
    int seq = strtol(v[1], 0, 16); long n = atoi(v[2]) * 32000L; FILE *f = fopen(v[3], "wb"); s16 b[2 * 544];
    audio_init(); sound_init(); sound_reset(0);
    for (int i = 0; i < 40; i++) { audio_signal_game_loop_tick(); create_next_audio_buffer(b, 544); create_next_audio_buffer(b, 528); }
    play_music(seq == 0x01 || seq >= 0x1B && seq <= 0x1D || seq == 0x15 || seq == 0x12 ? SEQ_PLAYER_ENV : SEQ_PLAYER_LEVEL, SEQUENCE_ARGS(4, seq), 0);
    for (long t = 0; t < n; ) { audio_signal_game_loop_tick(); for (int k = 0; k < 2; k++) { int m = k ? 528 : 544; create_next_audio_buffer(b, m); fwrite(b, 4, m, f); t += m; } }
    fclose(f); return 0;
}
