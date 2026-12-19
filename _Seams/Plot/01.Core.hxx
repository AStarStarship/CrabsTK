// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKPlotCorePresent
#define _CrabsTKPlotCorePresent

#include "../_Config.h"
#if _Seam != _CrabsTKPlotRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
using namespace ::_;
namespace CTKPlotTest {
  
inline ISC Report(const CHA* error) {
  const CHA* text =
      error ? error : "PASS: Plot figure/axis/2D+3D/quiver/image-draw seams";
  IUC length = 0;
  while (text[length]) ++length;
  if (write(error ? 2 : 1, text, length) != ISW(length) ||
      write(error ? 2 : 1, "\n", 1) != 1)
    return 2;
  return error ? 1 : 0;
}

/* Core lives at the end of 02.Plot.hxx: it can only call P01..P10 once their
   definitions are visible, and 01 is included before 02. The delegation that
   used to sit here named _::PlotTests, a namespace that exists nowhere -- the
   real functions are CTKPlotTest::P01..P10 in 02.Plot.hxx. */

}  //< namespace CTKPlotTest
#endif
