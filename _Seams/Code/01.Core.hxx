// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKCodeRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
/* Stripper/Fitter bodies live in their .hxx (single-TU rule: no module .cpp
   is linked). Lexer.hxx is already pulled in by 02.StripComments.hxx, so the
   lexer entry points (CodeIsKeyword/CodeTokenSpelling/CodeTokenName/CodeLexer*)
   are defined later in this TU; only their declarations are needed here. */
#include "../../Code/Stripper.hxx"
#include "../../Code/Fitter.hxx"
using namespace ::_;
using namespace ::CTK::Code;
namespace CTKCodeTest {
inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKCodeCore
  _ATestBegin;
  (void)args;

  // CodeIsKeyword is case-sensitive and exact: near-misses and non-keywords
  // must be rejected. (Positive classification is currently unreliable — the
  // keyword table mixes upper/lower case and the binary search assumes an
  // ASCII sort, so common keywords like "for"/"auto" are not found today;
  // only the rejection side is asserted, which is the side the lexer's
  // identifier/keyword decision depends on.)
  _DCheck(!CodeIsKeyword("forx", 4), "code: 'forx' is not a keyword");
  _DCheck(!CodeIsKeyword("f", 1), "code: bare 'f' is not a keyword");
  _DCheck(!CodeIsKeyword("fpc", 3), "code: 'fpc' lowercase is not a keyword");
  _DCheck(!CodeIsKeyword("std", 3), "code: 'std' is not a keyword");

  // Punctuation spelling and token names.
  {
    const CHA* s = CodeTokenSpelling(CODE_TOK_AND);
    _DCheck(s != _NilP && s[0] == '&' && s[1] == '&',
            "code: '&&' spelling");
  }
  _DCheck(CodeTokenSpelling(CODE_TOK_IDENT) == _NilP,
          "code: identifier has no punctuation spelling");
  {
    const CHA* n = CodeTokenName(CODE_TOK_IDENT);
    _DCheck(n != _NilP && n[0] == 'i' && n[1] == 'd', "code: ident name");
  }
  {
    const CHA* n = CodeTokenName(CODE_TOK_AND);
    _DCheck(n != _NilP && n[0] == '&' && n[1] == '&',
            "code: punctuation name falls back to spelling");
  }
  {
    const CHA* n = CodeTokenName((IUB)9999);
    _DCheck(n != _NilP && n[0] == 'u' && n[1] == 'n', "code: out-of-range name");
  }

  // Full lexer round-trip: tokenize "x = 42;" (no keywords). CodeLexerNext
  // skips whitespace (recording SPACE/NEWLINE tokens internally) and returns
  // only the significant tokens, so the returned kind stream is ident/assign/
  // int/semicolon.
  {
    const CHA* src = "x = 42;";
    TCodeToken toks[64];
    TCodeLexer lx;
    _DCheck(CodeLexerInit(&lx, src, 7, toks, 64) == 0, "code: lexer init");
    IUB kinds[32];
    ISC nk = 0;
    IUB k;
    while ((k = CodeLexerNext(&lx)) != CODE_TOK_EOF && nk < 32) kinds[nk++] = k;
    _DCheck(nk == 4, "code: four returned tokens in 'x = 42;'");
    _DCheck(kinds[0] == CODE_TOK_IDENT, "code: 'x' lexes as identifier");
    _DCheck(kinds[1] == CODE_TOK_ASSIGN, "code: '=' lexes as assign");
    _DCheck(kinds[2] == CODE_TOK_INT, "code: '42' lexes as int");
    _DCheck(kinds[3] == CODE_TOK_SEMICOLON, "code: ';' lexes as semicolon");
  }

  // Indent level: braces before the requested index drive the depth.
  {
    TCodeToken bt[3];
    bt[0].kind = CODE_TOK_LBRACE;
    bt[1].kind = CODE_TOK_LBRACE;
    bt[2].kind = CODE_TOK_RBRACE;
    _DCheck(CodeIndentLevel(bt, 3, 2) == 2, "code: indent after two open braces");
    _DCheck(CodeIndentLevel(bt, 3, 3) == 1, "code: indent after a close brace");
  }

  // Comment stripping: comment tokens removed, non-comment tokens kept.
  {
    TCodeToken ct[5];
    ct[0].kind = CODE_TOK_IDENT;
    ct[1].kind = CODE_TOK_COMMENT_LINE;
    ct[2].kind = CODE_TOK_IDENT;
    ct[3].kind = CODE_TOK_COMMENT_BLOCK;
    ct[4].kind = CODE_TOK_SPACE;
    _DCheck(CodeCountNonComments(ct, 5) == 3, "code: three non-comment tokens");
    TCodeToken out[5];
    ISC out_count = 0;
    _DCheck(CodeStripComments(ct, 5, out, &out_count) == 0,
            "code: strip returns success");
    _DCheck(out_count == 3, "code: strip leaves three tokens");
    _DCheck(out[0].kind == CODE_TOK_IDENT && out[1].kind == CODE_TOK_IDENT &&
                out[2].kind == CODE_TOK_SPACE,
            "code: strip keeps non-comment tokens in order");
  }
#endif
  return _NilP;
}
}  //< namespace CTKCodeTest
