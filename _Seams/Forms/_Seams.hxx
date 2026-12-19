// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKFormsCore
#include "../../Forms/TextEdit.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKFormsTest {
using namespace ::_;
using namespace ::CTK::Forms;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKFormsRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKFormsTest
#endif
