// [AI-assisted: Claude Code] Background music, made while the game runs: a square
// wave melody, a triangle wave bass line and a drum beat, written as note tables
// in music.c. Nothing is stored as an audio file, and the playback speed can be
// changed on the fly (the game speeds the music up during Speed Booster).
// Checked: the loop is exactly 15 seconds (330750 samples) and comes back to its
// start; see music.c for the other measurements.
#ifndef MUSIC_H
#define MUSIC_H

#define MUSIC_SAMPLE_RATE   22050
#define MUSIC_BUFFER_FRAMES 4096     // samples handed to the audio stream at a time
#define MUSIC_STEPS         128      // length of the loop in 16th notes (8 bars)
#define MUSIC_BPM           128.0f   // normal tempo

// Where the song is right now. It is kept inside the game's data (no global
// variables), and the synth reads and updates it.
typedef struct {
    double stepPosition;     // position in 16th notes; grows without end, the loop uses it modulo
    float leadPhase;         // where the melody wave is in its cycle (0 to 1)
    float bassPhase;
    float kickPhase;
    unsigned int noiseState; // for snare and hi-hat
    float lastNoise;         // previous noise sample, for the hi-hat's rough high-pass
} MusicState;

void ResetMusic(MusicState *state);
void RenderMusic(MusicState *state, short *out, int frames, float tempo);

#endif
