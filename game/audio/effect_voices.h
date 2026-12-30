// effect_voices.h — more sound effects at once than the console's eight voices (16 to 23) allow (Crash 2 and 3). With
// all of them busy Snd_AllocVoice plays the new sound over the quietest of the least important or, half of the time or
// when all are more important, not at all. Here the new sound always gets a voice, and the sound that was in it plays
// on to its end beside the console's voices (psx::audio::spu::keepPlaying). A looping sound keeps its voice, as its
// object steers and stops it.
#pragma once

#include <cstdint>

class Core;

namespace crash {

struct EffectVoiceFacts {
  std::uint32_t allocVoice; // Snd_AllocVoice(): a voice for a new sound, or -1
  std::uint32_t closeLevel; // Nsf_CloseLevel, after which the level's samples may be written over
  std::uint32_t records;    // g_SndVoices, one of 0x50 bytes for each of the 24 voices
  std::uint32_t firstVoice; // the word with the first voice the effects have
};

class EffectVoices {
public:
  static void registerOverrides(Core &core, const EffectVoiceFacts &facts);

private:
  static void allocVoice(Core *core);
  static void closeLevel(Core *core);
};

} // namespace crash
