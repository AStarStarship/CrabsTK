// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKMathRelease_HXX
#define _CrabsTKMathRelease_HXX
#include "../_Config.h"
namespace CTKMathTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Math;

inline const CHR* Release(const CHR* args) {
#if _Seam == _CrabsTKMathRelease
#endif
  return TTestTree<Core, CudaBlas>(args);
}

}  //< namespace CTKMathTest
#endif  //< _CrabsTKMathRelease_HXX
