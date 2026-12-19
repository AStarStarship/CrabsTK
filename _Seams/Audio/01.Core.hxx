// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKAudioRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
#include "../../Audio/SoundWave.hpp"
#include <stdio.h>
using namespace ::_;
namespace CTKAudioTest {
inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKAudioCore
  _ATestBegin;
  (void)args;

  // SoundWave is the classic 44-byte RIFF/WAVE header: 4+4 (RIFF/size),
  // 4+4+4 (WAVE/fmt/size), 2+2+4+4+2+2 (fmt payload), 4+4 (data/size).
  _DCheck(sizeof(CTK::SoundWave) == 44, "audio: SoundWave is 44 bytes");

  // Round-trip: TSoundStore writes a mono 16-bit WAV with the header it
  // derives from (sample_count, channels, bit_depth, sample_rate); read the
  // file back and verify every derived field.
  {
    const ISB samples[4] = {0, 100, -100, 0};
    const CHA* path = "/tmp/w-illya-audio.wav";
    CTK::TSoundStore<ISB>(path, samples, 4, 1, 16, 44100);

    FILE* f = fopen(path, "rb");
    _DCheck(f != _NilP, "audio: WAV file written");
    if (f) {
      CTK::SoundWave hdr;
      IUC got = (IUC)fread(&hdr, 1, sizeof(hdr), f);
      fclose(f);
      _DCheck(got == sizeof(hdr), "audio: header read back");
      _DCheck(hdr.riff_id[0] == 'R' && hdr.riff_id[1] == 'I' &&
                  hdr.riff_id[2] == 'F' && hdr.riff_id[3] == 'F',
              "audio: RIFF magic");
      _DCheck(hdr.wave_type[0] == 'W' && hdr.wave_type[1] == 'A' &&
                  hdr.wave_type[2] == 'V' && hdr.wave_type[3] == 'E',
              "audio: WAVE type");
      _DCheck(hdr.fmt_id[0] == 'f' && hdr.fmt_id[1] == 'm' &&
                  hdr.fmt_id[2] == 't' && hdr.fmt_id[3] == ' ',
              "audio: fmt chunk id");
      _DCheck(hdr.fmt_size == 16, "audio: fmt chunk size 16");
      _DCheck(hdr.fmt_code == 1, "audio: PCM format code");
      _DCheck(hdr.channels == 1, "audio: mono channel count");
      _DCheck(hdr.sample_rate == 44100, "audio: sample rate 44100");
      _DCheck(hdr.bits == 16, "audio: bit depth 16");
      _DCheck(hdr.align == 2, "audio: block align (16-bit mono)");
      _DCheck(hdr.avg_bs == 88200, "audio: byte rate = rate * align");
      _DCheck(hdr.wave_id[0] == 'd' && hdr.wave_id[1] == 'a' &&
                  hdr.wave_id[2] == 't' && hdr.wave_id[3] == 'a',
              "audio: data chunk id");
      _DCheck(hdr.wave_size == 8, "audio: sample data size 8");
      _DCheck(hdr.ruff_size == 44, "audio: riff size = data + header - 8");
    }
  }
#endif
  return _NilP;
}
}  //< namespace CTKAudioTest
