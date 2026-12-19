// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKJSXCore
#include "../../JSX/Jsx.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKJSXTest {
using namespace ::_;
using namespace ::CTK::JSX;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKJSXRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKJSXTest
#endif
