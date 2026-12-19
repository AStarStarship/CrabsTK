// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKPlotCore
#include "../../Plot/_Package.h"
#include "01.Core.hxx"
#include "02.Plot.hxx"
#include "03.Release.hxx"
namespace CTKPlotTest {
using namespace ::_;
using namespace ::CTK::Plot;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKPlotRelease
  return Release(args);
#else
  return TTestTree<Core, Plot>(args);
#endif
}

}  //< namespace CTKPlotTest
#endif
