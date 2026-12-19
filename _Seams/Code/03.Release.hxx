// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
namespace CTKCodeTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Code;

inline const CHA* Release(const CHA* args) {
#if _Seam == _CrabsTKCodeRelease

#endif
  return TTestTree<Core, StripComments>(args);
}

}  //< namespace CTKCodeTest
