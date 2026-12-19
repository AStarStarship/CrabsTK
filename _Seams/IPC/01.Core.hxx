// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKIPCRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
namespace CTKIPCTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::IPC;

/* The real core assertions live in 02.Ring.hxx (PipeHeader size and alignment).
   The wrapper that used to sit here called _::IpcTests::Core, a namespace that
   exists nowhere in the tree, and it also collided with the real Core at link
   time. Deleting it loses nothing: 02 is the Core test. */

}  //< namespace CTKIPCTest
