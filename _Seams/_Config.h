// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef CRABSTK_SEAMS_CONFIG
#define CRABSTK_SEAMS_CONFIG
#include <ASCIICrabs/_Config.h>
#undef _Seam
#define _Seam _SeamN

/* Seam test units say `using namespace CTK;` but do not include a module
   header, so the namespace must exist by the time they are compiled.
   Re-export the base namespace here; a module's own test still includes its
   public header for the module types it uses. */
namespace CTK { using namespace ::_; }

#endif  // CRABSTK_SEAMS_CONFIG
