// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsJSXH
#define _CrabsJSXH
// Declaration index for the JSX engine (CTK::JSX) — the API surface.
//
// Declarations only, no bodies. A struct whose members are merely declared is
// still a struct definition, so this header forward-declares the engine type
// (with its template-parameter defaults) and the self-test entry point; the
// member list and bodies live in Jsx.hxx only. Including this header alongside
// Jsx.hxx therefore does not redefine anything. Every member carries an
// "@def Jsx.hxx:<line>" pointer (in the comment block below) to its definition;
// read that line (and its body) only when you need to know HOW a routine
// works. Agents read this file to learn the surface and reach into Jsx.hxx for
// one routine's implementation on demand, instead of loading the whole
// implementation.
//
// Keep the @def numbers in sync with Jsx.hxx. (To be emitted by the
// Code/Fitter reference walk; hand-maintained until that generator exists.)
#include <_Config.h>
#include <ROut.hxx>
#include <String.hpp>
#include <List.hpp>
#include <Table.hpp>
#include <Dic.hpp>
#include <Loom.hpp>
#include <Book.hpp>
#if _Seam >= _CrabsTKJSXCore
namespace CTK {
namespace JSX {

// JSON-style typed values on the Crabs Stack + the Star reducer that renders
// a JSX element tree. Buffer-agnostic and stdlib-free: the caller supplies RAM.
//   ISZ  byte-offset width   ISY  count/index width   DT  type-code width
//   CHS  key CHR type         CHT  CHR type            HSH hash type
template<typename ISZ = ISC, typename ISY = ISC, typename DT = DTB,
         typename CHS = CHR, typename CHT = CHR, typename HSH = IUC>
struct TJsx;

// API surface (for reference; each entry is defined in Jsx.hxx):
//   using JsxLST  = TList<ISZ, ISY, DT>;                 //< @def Jsx.hxx:54
//   using JsxDic  = TDic<CHS, CHT, ISZ, ISY, DT, HSH>;  //< @def Jsx.hxx:55
//   using JsxTbl  = TTable<CHS, CHT, ISZ, ISY, HSH>;    //< @def Jsx.hxx:56
//   using JsxBook = TBook<CHS, CHT, ISZ, ISY, DT>;      //< @def Jsx.hxx:57
//   JsxLST* stack;  //< Crabs Stack (the Floor).         @def Jsx.hxx:59
//   ISZ bytes;      //< Total stack buffer size in bytes. @def Jsx.hxx:60
//   JsxLST* Init(void* buffer, ISZ total_bytes, ISY total);         @def Jsx.hxx:63
//   ISY Count() const;                                              @def Jsx.hxx:71
//   ISZ AllocOff(ISY idx) const;                                    @def Jsx.hxx:74
//   ISY Push(DT type, IUW value);                                   @def Jsx.hxx:77
//   ISY AddObject(ISZ dic_bytes, ISY dic_total, ISZ size_keys);     @def Jsx.hxx:82
//   ISY AddBook(ISZ bok_bytes, ISY total, ISZ size_keys);           @def Jsx.hxx:92
//   ISY AddTable(ISZ tbl_bytes, ISY total);                         @def Jsx.hxx:102
//   JsxDic*  Object(ISY idx) const;                                 @def Jsx.hxx:112
//   JsxBook* Book(ISY idx) const;                                   @def Jsx.hxx:116
//   JsxTbl*  Table(ISY idx) const;                                  @def Jsx.hxx:120
//   ISY Set(ISY obj_idx, const CHS* key, DT type, IUW value);       @def Jsx.hxx:127
//   ISY Size(ISY obj_idx) const;                                    @def Jsx.hxx:151
//   ISY Find(ISY obj_idx, const CHS* key) const;                    @def Jsx.hxx:157
//   const CHS* KeyAt(ISY obj_idx, ISY pos) const;                   @def Jsx.hxx:165
//   DT TypeAt(ISY obj_idx, ISY pos) const;                          @def Jsx.hxx:173
//   TATypeValue<ISZ, DT> ValueAt(ISY obj_idx, ISY pos) const;       @def Jsx.hxx:181
//   template<typename T> T* ValuePtr(ISY obj_idx, ISY pos) const;   @def Jsx.hxx:190
//   ISY PutString(const CHS* text);                                 @def Jsx.hxx:200
//   const CHS* GetStrPtr(ISY idx) const;                            @def Jsx.hxx:211
//   ISZ GetStrLen(ISY idx) const;                                   @def Jsx.hxx:214
//   const CHS* KeyFmt(const CHS* prefix, ISY i) const;              @def Jsx.hxx:220
//   ISY NodeInt(ISY obj, const CHS* key) const;                     @def Jsx.hxx:236
//   void NodeIntSet(ISY obj, const CHS* key, ISY v);                @def Jsx.hxx:241
//   void SetTag(ISY el, const CHS* tag);                            @def Jsx.hxx:244
//   ISY SetProp(ISY el, const CHS* name, const CHS* value);         @def Jsx.hxx:248
//   ISY SetDynProp(ISY el, const CHS* name, const CHS* var);        @def Jsx.hxx:256
//   ISY AddText(ISY el, const CHS* text);                           @def Jsx.hxx:264
//   ISY SetChild(ISY el, ISY child_idx);                            @def Jsx.hxx:271
//   ISY NewContext(ISY vars);                                       @def Jsx.hxx:279
//   void SetVar(ISY ctx, const CHS* var, const CHS* value);         @def Jsx.hxx:280
//   const CHS* CtxStr(ISY ctx, ISY var_blob, ISZ* out_len) const;   @def Jsx.hxx:284
//   ISZ Render(CHA* out, ISZ cap, ISY ctx, ISY el) const;           @def Jsx.hxx:295
//   static ISZ GetStrLen2(const CHA* s);                            @def Jsx.hxx:349

// Self-test over a caller-provided buffer (stdlib-free). Returns 1 on full
// success; exercises object scalars, Book/Table push, and a rendered element.
inline ISC JsxSelfTest(void* buffer, ISC bytes, ISC dic_bytes = 65536);  //< @def Jsx.hxx:360

}  //< namespace JSX
}  //< namespace CTK
#endif  //< _Seam >= _CrabsTKJSXCore
#endif  //< _CrabsJSXH
