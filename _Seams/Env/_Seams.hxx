// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKEnvCore
#include "../../Env/_Package.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKEnvTest {
using namespace ::_;
using namespace ::CTK::Env;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKEnvRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKEnvTest
#endif
