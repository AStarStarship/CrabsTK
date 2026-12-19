// Copyright AStarship <https://astarship.net>.
#if _Seam >= _CrabsTKExoCore
#include "../../Exo/Canvas.h"
#include "../../Exo/Exo.h"
#include "../../Exo/FontStash.h"
#include "../../Exo/IDraw.h"
#include "../../Exo/IMGui.h"
#include "../../Exo/Image.h"
#include "../../Exo/RectPack.h"
#include "../../Exo/RenderTarget.h"
#include "../../Exo/TrueType.h"
#include "../../Exo/VG.h"
#include "../../Exo/Window.h"
#include "../../Exo/nanovg_gl.h"
#include "01.Core.hxx"
#include "02.Release.hxx"
namespace CTKExoTest {
using namespace ::_;
using namespace ::CTK::Exo;

inline const CHR* Main(const CHR* args) {
#if _Seam == _CrabsTKExoRelease
  return Release(args);
#else
  return TTestTree<Core>(args);
#endif
}

}  //< namespace CTKExoTest
#endif
