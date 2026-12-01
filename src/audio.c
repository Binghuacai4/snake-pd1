// [AI-assisted: Claude Code] Build the sound effects from notes and play them.
// Checked: measured on the generated samples: lengths are 0.13 / 0.35 / 0.47 /
// 0.90 / 0.03 s, the loudest sample is 23 to 38 % of full scale (no clipping),
// every effect starts and ends near silence (no pop), building the sounds does
// not change the rand() sequence, and the same effect is identical every time.
// Muting, closing twice and playing before init do not crash. What the effects
// SOUND like is judged by ear in the running game.
#include <math.h>
#include <stdlib.h>
#include "audio.h"

#define SAMPLE_RATE   22050
#define MAX_NOTES     8
#define TWO_PI        6.2831853f
#define NOTE_VOLUME   0.4f      // 1.0 would be the loudest possible sample

typedef enum {
    SHAPE_SINE,
    SHAPE_SQUARE,
    SHAPE_NOISE
} NoteShape;

// One note: the pitch glides from startFreq to endFreq over `seconds`.
typedef struct {
    float startFreq;
    float endFreq;
    float seconds;
    NoteShape shape;
} Note;

// Fill `notes` with the notes of one effect and return how many there are.
// This is where you change how an effect sounds.
static int BuildNotes(SoundId id, Note *notes)
{
    int count = 0;

    switch (id) {
    case SOUND_EAT:        // short rising "blip"
        notes[count++] = (Note){ 600.0f, 900.0f, 0.06f, SHAPE_SQUARE };
        notes[count++] = (Note){ 900.0f, 1200.0f, 0.07f, SHAPE_SQUARE };
        break;
    case SOUND_BOOSTER:    // quick rising arpeggio
        notes[count++] = (Note){ 523.0f, 523.0f, 0.07f, SHAPE_SINE };
        notes[count++] = (Note){ 659.0f, 659.0f, 0.07f, SHAPE_SINE };
        notes[count++] = (Note){ 784.0f, 784.0f, 0.07f, SHAPE_SINE };
        notes[count++] = (Note){ 1046.0f, 1046.0f, 0.14f, SHAPE_SINE };
        break;
    case SOUND_CRASH:      // noise burst, then a falling buzz
        notes[count++] = (Note){ 0.0f, 0.0f, 0.12f, SHAPE_NOISE };
        notes[count++] = (Note){ 220.0f, 50.0f, 0.35f, SHAPE_SQUARE };
        break;
    case SOUND_WIN:        // little fanfare
        notes[count++] = (Note){ 523.0f, 523.0f, 0.10f, SHAPE_SQUARE };
        notes[count++] = (Note){ 659.0f, 659.0f, 0.10f, SHAPE_SQUARE };
        notes[count++] = (Note){ 784.0f, 784.0f, 0.10f, SHAPE_SQUARE };
        notes[count++] = (Note){ 1046.0f, 1046.0f, 0.22f, SHAPE_SQUARE };
        notes[count++] = (Note){ 784.0f, 784.0f, 0.08f, SHAPE_SQUARE };
        notes[count++] = (Note){ 1046.0f, 1046.0f, 0.30f, SHAPE_SQUARE };
        break;
    case SOUND_CLICK:      // tiny tick
    default:
        notes[count++] = (Note){ 800.0f, 700.0f, 0.03f, SHAPE_SINE };
        break;
    }
    return count;
}

// Turn the notes of one effect into raw 16-bit mono samples. The caller owns
// wave.data (it was malloc'd) and must free() it. Every note fades in over a
// few samples and fades out to silence, so there are no clicks between notes.
// It uses its own tiny random generator for noise, so it does not disturb the
// rand() sequence the game uses for food and obstacles.
Wave MakeEffectWave(SoundId id)
{
    Note notes[MAX_NOTES];
    int noteCount = BuildNotes(id, notes);

    int totalFrames = 0;
    for (int i = 0; i < noteCount; i++) {
        totalFrames += (int)(notes[i].seconds * SAMPLE_RATE);
    }

    Wave wave = { 0 };
    short *samples = malloc(totalFrames * sizeof(short));
    if (samples == NULL) {
        return wave;   // frameCount 0 and data NULL: the caller treats it as "no sound"
    }

    unsigned int noiseState = 2463534242u;
    int written = 0;
    for (int n = 0; n < noteCount; n++) {
        int frames = (int)(notes[n].seconds * SAMPLE_RATE);
        int attack = frames / 20;          // fade-in length in samples
        if (attack < 1) {
            attack = 1;
        }
        float phase = 0.0f;

        for (int i = 0; i < frames; i++) {
            float t = (float)i / (float)frames;                       // 0 .. 1 inside the note
            float freq = notes[n].startFreq + (notes[n].endFreq - notes[n].startFreq) * t;
            phase += freq / SAMPLE_RATE;
            phase -= floorf(phase);                                   // keep phase in 0 .. 1

            float value = 0.0f;
            if (notes[n].shape == SHAPE_SINE) {
                value = sinf(TWO_PI * phase);
            } else if (notes[n].shape == SHAPE_SQUARE) {
                value = (phase < 0.5f) ? 0.6f : -0.6f;                // softer than full scale
            } else {
                noiseState ^= noiseState << 13;                       // xorshift32
                noiseState ^= noiseState >> 17;
                noiseState ^= noiseState << 5;
                value = ((float)(noiseState % 2001u) - 1000.0f) / 1000.0f;
            }

            float envelope = 1.0f - t;                                // linear fade-out
            if (i < attack) {
                envelope *= (float)i / (float)attack;                 // fade-in
            }
            samples[written] = (short)(value * envelope * NOTE_VOLUME * 32767.0f);
            written++;
        }
    }

    wave.frameCount = (unsigned int)totalFrames;
    wave.sampleRate = SAMPLE_RATE;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;
    return wave;
}

// Open the audio device and load every effect. Call once, after InitWindow.
// If the device cannot be opened, `ready` stays 0 and PlayEffect does nothing.
void InitGameAudio(GameAudio *audio)
{
    audio->ready = 0;
    audio->muted = 0;
    audio->musicReady = 0;

    InitAudioDevice();
    if (IsAudioDeviceReady() == 0) {
        return;
    }
    SetMasterVolume(0.7f);

    for (int i = 0; i < SOUND_COUNT; i++) {
        Wave wave = MakeEffectWave((SoundId)i);
        audio->sounds[i] = LoadSoundFromWave(wave);   // raylib copies the samples
        free(wave.data);                              // so our buffer can go
    }
    audio->ready = 1;

    // Music: a stream that we refill from the synth (see UpdateMusic). It starts
    // silent; the first UpdateMusic call puts the first piece of the song in.
    SetAudioStreamBufferSizeDefault(MUSIC_BUFFER_FRAMES);
    audio->music = LoadAudioStream(MUSIC_SAMPLE_RATE, 16, 1);
    if (IsAudioStreamValid(audio->music) == 1) {
        ResetMusic(&audio->musicState);
        SetAudioStreamVolume(audio->music, MUSIC_VOLUME);
        PlayAudioStream(audio->music);
        audio->musicReady = 1;
    }
}

// Free every sound, the music stream, and close the device (only if
// InitGameAudio opened it).
void CloseGameAudio(GameAudio *audio)
{
    if (audio->ready == 0) {
        return;
    }
    if (audio->musicReady == 1) {
        StopAudioStream(audio->music);
        UnloadAudioStream(audio->music);
        audio->musicReady = 0;
    }
    for (int i = 0; i < SOUND_COUNT; i++) {
        UnloadSound(audio->sounds[i]);
    }
    CloseAudioDevice();
    audio->ready = 0;
}

// [AI-assisted: Claude Code] Keep the music going. Call once per frame. When the
// audio stream has used up one of its buffers, make the next piece of the song
// and hand it over; that happens a few times a second, never twice in a frame.
// `tempo` is the song speed (1.0 normal). Muting just sets the volume to 0, so
// the song keeps its place and carries on from there when sound comes back.
// Checked: with a real audio device the song advanced about 17 steps in 1.6 s of
// streaming; muting, un-muting, closing twice and calling it before init do not
// crash. In real Chrome the music level was 0.036, exactly 0 after pressing M, and
// 0.040 after pressing M again.
void UpdateMusic(GameAudio *audio, float tempo)
{
    if (audio->ready == 0 || audio->musicReady == 0) {
        return;
    }

    if (audio->muted == 1) {
        SetAudioStreamVolume(audio->music, 0.0f);
    } else {
        SetAudioStreamVolume(audio->music, MUSIC_VOLUME);
    }

    if (IsAudioStreamProcessed(audio->music) == 1) {
        short buffer[MUSIC_BUFFER_FRAMES];
        RenderMusic(&audio->musicState, buffer, MUSIC_BUFFER_FRAMES, tempo);
        UpdateAudioStream(audio->music, buffer, MUSIC_BUFFER_FRAMES);
    }
}

// Play one effect, unless there is no audio device or the player muted it.
void PlayEffect(const GameAudio *audio, SoundId id)
{
    if (audio->ready == 0 || audio->muted == 1) {
        return;
    }
    PlaySound(audio->sounds[id]);
}

void ToggleMute(GameAudio *audio)
{
    if (audio->muted == 1) {
        audio->muted = 0;
    } else {
        audio->muted = 1;
    }
}
