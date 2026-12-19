// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKIMULCore_HXX
#define _CrabsTKIMULCore_HXX
#include "../_Config.h"
#if _Seam != _CrabsTKIMULRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
/* ImulCompile/ImulParseWorkspace are declared in Parser.h and defined (inline)
   in Parser.hxx; the single-TU seam links no module .cpp, so pull the bodies
   in here. */
#include "../../IMUL/Parser.hxx"
namespace CTKIMULTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::IMUL;
inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKIMULCore
  _ATestBegin;
  (void)args;

  // The compiler accepts exactly one input today: "world ^ Hello\n" (14 bytes)
  // and projects the display "Hello world" (right operand, space, left). This
  // is a deliberate phase-1 stub; the assertions pin its committed behavior.

  {
    const CHA source[] = "world ^ Hello\n";  //< 14 bytes incl. '\n'
    TImulEvent events[8];
    TImulCorrection corrections[8];
    CHA display[64];
    TImulStorage storage = {};
    storage.events = events;
    storage.event_capacity = 8;
    storage.corrections = corrections;
    storage.correction_capacity = 8;
    storage.display_text = display;
    storage.display_capacity = 64;
    TImulResult result = {};
    ISC rc = ImulCompile(source, 14, _NilP, _NilP, &storage, &result);
    _DCheck(rc == 0, "imul: canonical input compiles");
    _DCheck(result.status == 0, "imul: result status valid");
    _DCheck(result.event_count == 1, "imul: one event emitted");
    _DCheck(result.correction_count == 1, "imul: one correction emitted");

    const TImulEvent& e = events[0];
    _DCheck(e.kind == IMUL_EVENT_NOTE, "imul: event is a note");
    _DCheck(e.span.line == 1 && e.span.column == 1, "imul: span at 1:1");
    _DCheck(e.has_display == 1 && e.display_len == 11, "imul: display len 11");
    _DCheck(e.display_text[0] == 'H' && e.display_text[5] == ' ' &&
                e.display_text[6] == 'w' && e.display_text[10] == 'd',
            "imul: display is 'Hello world'");

    const TImulCorrection& c = corrections[0];
    _DCheck(c.has_left == 1 && c.left_len == 5, "imul: correction left len");
    _DCheck(c.has_right == 1 && c.right_len == 5, "imul: correction right len");
    _DCheck(c.left[0] == 'w' && c.right[0] == 'H', "imul: correction operands");
  }

  // A source of the wrong length is rejected as an invalid document.
  {
    const CHA source[] = "hello";
    TImulEvent events[8];
    TImulCorrection corrections[8];
    CHA display[64];
    TImulStorage storage = {};
    storage.events = events;
    storage.event_capacity = 8;
    storage.corrections = corrections;
    storage.correction_capacity = 8;
    storage.display_text = display;
    storage.display_capacity = 64;
    TImulResult result = {};
    _DCheck(ImulCompile(source, 5, _NilP, _NilP, &storage, &result) == 1,
            "imul: wrong-length source is invalid");
  }

  // A null storage pointer is a limit/encoding failure.
  {
    const CHA source[] = "world ^ Hello\n";
    TImulResult result = {};
    _DCheck(ImulCompile(source, 14, _NilP, _NilP, _NilP, &result) == 2,
            "imul: null storage is a limit failure");
  }

  // Workspace parsing accepts a (phase-1) empty manifest.
  {
    TImulWorkspace ws = {};
    TImulLimits limits = {};
    TImulStorage storage = {};
    TImulResult result = {};
    _DCheck(ImulParseWorkspace(&ws, &limits, &storage, &result) == 0,
            "imul: empty workspace parses");
  }
#endif
  return _NilP;
}

}  //< namespace CTKIMULTest
#endif  //< _CrabsTKIMULCore_HXX
