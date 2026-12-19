// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKDataRelease_HXX
#define _CrabsTKDataRelease_HXX

#include "../_Config.h"
namespace CTKDataTest {

inline const CHA* Release(const CHA* args) {
#if _Seam == _CrabsTKDataRelease
  // The release seam is the final sown test pass: it runs the complete
  // tree of every lower seam's checks in one pass.
  return TTestTree<Core>(args);
#endif
  return TTestTree<Core, Record, Dataset, AsciiPlot>(args);
}

}  //< namespace CTKDataTest
#endif  //< _CrabsTKDataRelease_HXX
