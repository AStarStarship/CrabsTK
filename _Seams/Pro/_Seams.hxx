// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKProRelease
#include "../../Pro/Global.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKProTest {
using namespace ::_;
using namespace ::CTK::Pro;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKProRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKProTest
#endif
