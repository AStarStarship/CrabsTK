// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKWhoCore_HXX
#define _CrabsTKWhoCore_HXX

#include "../_Config.h"
#if _Seam != _CrabsTKWhoRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
using namespace ::_;
namespace CTKWhoTest {
inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKWhoCore
  _ATestBegin;
  (void)args;
  /* Nothing to assert. The Who seam only pulls in Global.h, which declares an
     empty CTK::Who namespace (its own comment: "the module headers (Acount.hpp
     and its friends) do not compile yet"). No type, function or constant is
     exposed for this seam to test, so this stays a no-op rather than inventing
     a fake check. */
#endif
  return _NilP;
}
}  //< namespace CTKWhoTest
#endif
