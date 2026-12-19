// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKCodeCore
#include "../../Code/_Package.h"
#include "01.Core.hxx"
#include "02.StripComments.hxx"
#include "03.Release.hxx"
namespace CTKCodeTest {
using namespace ::_;
using namespace ::CTK::Code;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKCodeRelease
  return Release(args);
#else
  return TTestTree<Core, StripComments>(args);
#endif
}

}  //< namespace CTKCodeTest
#endif
