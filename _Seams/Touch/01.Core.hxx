// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKTouchRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
namespace CTKTouchTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Touch;
inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKTouchCore
  _ATestBegin;
  (void)args;
  /* Nothing to assert. The Touch seam only pulls in Event.h, whose Event
     class is abstract (Trigger() is pure virtual) and whose constructor,
     destructor and GetTimestamp() are declared but defined nowhere in the
     tree (verified: the only hit for GetTimestamp/Event:: is the declaration
     in Event.h). No Event can be constructed and no method can be called, and
     the concrete Touch components (Button/Control/Widget/... in *.hpp) are
     outside this seam's include set. A real check would need a definition
     that does not exist, so this seam is a no-op by necessity rather than
     inventing a fake assertion. */
#endif
  return _NilP;
}
}  //< namespace CTKTouchTest
