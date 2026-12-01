// [AI-assisted: Claude Code] The song and the code that plays it.
// Checked: the loudest sample is 58 % of full scale (the mixer clamps at 70 %), none
// of the 60 quarter-second windows of the loop is quiet, rendering in pieces (4096 x 4,
// or sizes 1, 333, 4096, 7, 3000) gives exactly the same samples as one big render,
// tempo 1.25 reaches step 160 in the time tempo 1.0 reaches step 128, changing the
// tempo mid-song keeps the position, the same start gives the same song, and
// the synth does not change the rand() sequence. How it SOUNDS is judged by ear.
#include <math.h>
#include "music.h"

#define TWO_PI 6.2831853f

// Pitch of a MIDI note number (69 = the A above middle C = 440 Hz).
static float MidiToFreq(int note)
{
    return 440.0f * powf(2.0f, (note - 69) / 12.0f);
}

// What the melody and the bass play at one 16th-note step of the loop.
// The loop is 8 bars over 4 chords (A minor, F, C, G), two bars each.
//   leadNote   MIDI note of the melody, or -1 for a rest
//   leadLength how many steps the melody note rings (2 = eighth notes, 1 = busy 16ths)
//   leadAge    how many steps ago the current melody note started (0 or 1)
//   bassNote   MIDI note of the bass (it changes every 2 steps)
static void GetSteps(int step, int *leadNote, int *leadLength, int *leadAge, int *bassNote)
{
    // Chord roots for the melody (around middle C) and for the bass (two octaves lower).
    const int leadRoot[4] = { 69, 65, 72, 67 };
    const int bassRoot[4] = { 45, 41, 48, 43 };
    // Melody patterns: numbers pick a chord tone (0 root, 1 third, 2 fifth, 3 octave), -1 = rest.
    const int calm[16]   = { 0, -1, 1, -1, 2, -1, 3, -1, 2, -1, 1, -1, 2, -1, 1, -1 };
    const int answer[16] = { 3, -1, 2, -1, 1, -1, 2, -1, 3, -1, -1, -1, 2, -1, 1, -1 };
    const int busy[16]   = { 0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 2, 3, 2, 1 };
    // Bass pattern for one bar: eight notes, root or the octave above it.
    const int bassOctave[8] = { 0, 0, 12, 0, 0, 0, 12, 0 };

    int bar = step / 16;                 // 0 to 7
    int chord = bar / 2;                 // 0 to 3
    int stepInBar = step % 16;

    // Melody: calm in the first half of the loop, busy in the second.
    int third = (chord == 0) ? 3 : 4;    // A minor has a minor third, the others a major third
    const int tones[4] = { 0, third, 7, 12 };
    int index = -1;
    *leadLength = 2;
    *leadAge = 0;
    if (bar >= 4) {
        index = busy[stepInBar];
        *leadLength = 1;
    } else {
        // An eighth note starts on an even step and rings through the odd step after it.
        int start = stepInBar - (stepInBar % 2);
        index = (bar % 2 == 0) ? calm[start] : answer[start];
        *leadAge = stepInBar % 2;
    }
    if (index < 0) {
        *leadNote = -1;
    } else {
        *leadNote = leadRoot[chord] + tones[index];
    }

    *bassNote = bassRoot[chord] + bassOctave[(stepInBar / 2) % 8];
}

// Start the song from the beginning.
void ResetMusic(MusicState *state)
{
    state->stepPosition = 0.0;
    state->leadPhase = 0.0f;
    state->bassPhase = 0.0f;
    state->kickPhase = 0.0f;
    state->noiseState = 2463534242u;
    state->lastNoise = 0.0f;
}

// A random number from -1 to 1 (xorshift32). It has its own state, so it does
// not disturb the rand() sequence the game uses for food and obstacles.
static float NextNoise(MusicState *state)
{
    state->noiseState ^= state->noiseState << 13;
    state->noiseState ^= state->noiseState >> 17;
    state->noiseState ^= state->noiseState << 5;
    return ((float)(state->noiseState % 2001u) - 1000.0f) / 1000.0f;
}

// Make `frames` samples of the song (16-bit, mono) and continue from where the
// last call stopped, so calling it in small pieces gives exactly the same sound
// as one big call. `tempo` is the speed: 1.0 normal, 1.25 a quarter faster.
void RenderMusic(MusicState *state, short *out, int frames, float tempo)
{
    float stepSeconds = 60.0f / (MUSIC_BPM * tempo) / 4.0f;     // length of one 16th note
    double stepAdvance = 1.0 / ((double)stepSeconds * MUSIC_SAMPLE_RATE);

    for (int i = 0; i < frames; i++) {
        int step = (int)state->stepPosition % MUSIC_STEPS;
        float within = (float)(state->stepPosition - (double)(long long)state->stepPosition);   // 0 to 1 inside the step

        int leadNote, leadLength, leadAge, bassNote;
        GetSteps(step, &leadNote, &leadLength, &leadAge, &bassNote);

        // Melody: square wave, fast fade-in, linear fade-out over its length.
        float lead = 0.0f;
        if (leadNote >= 0) {
            float age = leadAge + within;                        // in steps
            float envelope = (1.0f - age / leadLength) * fminf(1.0f, age * 40.0f);
            state->leadPhase += MidiToFreq(leadNote) / MUSIC_SAMPLE_RATE;
            state->leadPhase -= floorf(state->leadPhase);
            lead = ((state->leadPhase < 0.5f) ? 1.0f : -1.0f) * envelope;
        }

        // Bass: triangle wave, a note every 2 steps.
        float bassAge = (step % 2) + within;
        float bassEnvelope = (1.0f - 0.7f * bassAge / 2.0f) * fminf(1.0f, bassAge * 30.0f);
        state->bassPhase += MidiToFreq(bassNote) / MUSIC_SAMPLE_RATE;
        state->bassPhase -= floorf(state->bassPhase);
        float bass = (4.0f * fabsf(state->bassPhase - 0.5f) - 1.0f) * bassEnvelope;

        // Drums. Kick on beats 1 and 3: a sine whose pitch falls quickly.
        float kickTime = ((step % 8) + within) * stepSeconds;
        float kickFreq = 45.0f + 120.0f * expf(-kickTime * 35.0f);
        state->kickPhase += kickFreq / MUSIC_SAMPLE_RATE;
        state->kickPhase -= floorf(state->kickPhase);
        float kick = sinf(TWO_PI * state->kickPhase) * expf(-kickTime * 14.0f);

        // Snare on beats 2 and 4: a short burst of noise.
        float noise = NextNoise(state);
        float snare = 0.0f;
        if (step % 8 >= 4) {
            float snareTime = ((step % 8) - 4 + within) * stepSeconds;
            snare = noise * expf(-snareTime * 16.0f);
        }

        // Hi-hat on every second step: very short, with the low part of the noise removed.
        float hatTime = ((step % 2) + within) * stepSeconds;
        float hat = (noise - state->lastNoise) * 0.5f * expf(-hatTime * 70.0f);
        state->lastNoise = noise;

        float mix = lead * 0.13f + bass * 0.20f + kick * 0.26f + snare * 0.12f + hat * 0.07f;
        if (mix > 0.7f) {
            mix = 0.7f;
        }
        if (mix < -0.7f) {
            mix = -0.7f;
        }
        out[i] = (short)(mix * 32767.0f);

        state->stepPosition += stepAdvance;
    }
}
