// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKOpenAiCore
#include "../../OpenAI/OpenAI.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKOpenAITest {
using namespace ::_;
using namespace ::CTK::OpenAI;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKOpenAiRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKOpenAITest
#endif
