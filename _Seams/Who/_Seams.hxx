// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKWhoCore
#include "../../Who/Global.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKWhoTest {
using namespace ::_;
using namespace ::CTK::Who;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKWhoRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKWhoTest
#endif
