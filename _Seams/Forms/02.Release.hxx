// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKFormsRelease_HXX
#define _CrabsTKFormsRelease_HXX
#include "../_Config.h"
namespace CTKFormsTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Forms;

inline const CHA* Release(const CHA* args) {
#if _Seam != _CrabsTKFormsRelease
  // The release seam runs the complete tree of every lower seam.
#include "../_Debug.h"
#else
#include "../_Release.h"
#endif
  return TTestTree<Core>(args);
}

}  //< namespace CTKFormsTest
#endif  //< _CrabsTKFormsRelease_HXX
