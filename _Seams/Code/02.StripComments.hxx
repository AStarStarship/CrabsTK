// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKCodeStripComments_HXX
#define _CrabsTKCodeStripComments_HXX
#include "../_Config.h"
#include "../../Code/CommentStripper.h"
/* The seam build is one TU per binary and links no module .cpp, so the
   definition has to be in this TU: the .hxx carries the bodies, the .h only
   the declarations. Without this the test compiles and then fails to link
   with "undefined reference to CTK::Code::StripComments". */
#include "../../Code/CommentStripper.hxx"
/* CommentStripper.hxx calls the lexer, whose bodies live in Lexer.hxx. Same
   single-TU rule: no module .cpp is linked, so every body it reaches must be
   included here. */
#include "../../Code/Lexer.hxx"
namespace CTKCodeTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Code;

inline const CHA* StripComments(const CHA* args) {
#if _Seam >= _CrabsTKCodeCommentStripper
  _ATestBegin;

  // Qualified: the test function is also named StripComments, so an
  // unqualified call resolves to itself and fails on arity.
  ::CTK::Code::StripComments("who", "UserList.hpp");

  _DROut("\n\nCompleted successfully.");
#endif
  return 0;
}

}  //< namespace CTKCodeTest
#endif  //< _CrabsTKCodeStripComments_HXX
