// [AI-assisted: Claude Code] Sound effects. There are no audio files: every
// effect is built in memory from a few notes (sine / square / noise), so the
// game has no asset license questions and the web build needs no extra files.
// Checked: compiles with no warnings; all 5 effects load into the real audio
// device of this computer (see audio.c for the waveform checks).
#ifndef AUDIO_H
#define AUDIO_H

#include "raylib.h"
#include "music.h"

typedef enum {
    SOUND_EAT,        // normal food
    SOUND_BOOSTER,    // booster food
    SOUND_CRASH,      // hit a wall, an obstacle or itself
    SOUND_WIN,        // reached the winning score
    SOUND_CLICK,      // menu button / skin change
    SOUND_COUNT       // not a real sound: the number of effects
} SoundId;

#define MUSIC_VOLUME 0.45f   // how loud the music is next to the sound effects

// All loaded sounds, the music stream, and two switches. `ready` is 0 if no
// audio device could be opened (the game then simply stays silent).
typedef struct {
    Sound sounds[SOUND_COUNT];
    int ready;
    int muted;
    AudioStream music;         // the background music is streamed, not loaded
    MusicState musicState;     // where the song is
    int musicReady;            // 1 if the stream could be created
} GameAudio;

Wave MakeEffectWave(SoundId id);
void InitGameAudio(GameAudio *audio);
void CloseGameAudio(GameAudio *audio);
void PlayEffect(const GameAudio *audio, SoundId id);
void ToggleMute(GameAudio *audio);
void UpdateMusic(GameAudio *audio, float tempo);

#endif
