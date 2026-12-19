// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKAudioCore
#include "../../Audio/SoundWave.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKAudioTest {
using namespace ::_;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKAudioRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKAudioTest
#endif
