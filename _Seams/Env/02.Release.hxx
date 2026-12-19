// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKEnvRelease_HXX
#define _CrabsTKEnvRelease_HXX
#include "../_Config.h"
namespace CTKEnvTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Env;

inline const CHA* Release(const CHA* args) {
#if _Seam != _CrabsTKEnvRelease
  // The release seam runs the complete tree of every lower seam.
#include "../_Debug.h"
#else
#include "../_Release.h"
#endif
  return TTestTree<Core>(args);
}

}  //< namespace CTKEnvTest
#endif  //< _CrabsTKEnvRelease_HXX
