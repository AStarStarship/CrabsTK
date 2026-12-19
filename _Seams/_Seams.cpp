// Copyright AStarship <https://astarship.net>.
#include "pch.h"
#define _CrabsCore			1
#define _CrabsIToS			2
#define _CrabsFToS			3
#define _CrabsUniprinter			4
#define _CrabsClock			5
#define _CrabsArray			6
#define _CrabsStack			7
#define _CrabsString			8
#define _CrabsRegEx			9
#define _CrabsLoom			10
#define _CrabsList			11
#define _CrabsBook			12
#define _CrabsMap			13
#define _CrabsTable			14
#define _CrabsDictionary			15
#define _CrabsOp			16
#define _CrabsRoom			17
#define _CrabsMathCore			18
#define _CrabsRandom			19
#define _CrabsFile			20
#define _CrabsPromise			21
#define _CrabsScript			22
#define _CrabsPassword			23
#define _CrabsRelease			24
#define _CrabsTKAudioCore			25
#define _CrabsTKAudioRelease			26
#define _CrabsTKCodeCore			27
#define _CrabsTKCodeStripComments			28
#define _CrabsTKCodeRelease			29
#define _CrabsTKDataCore			30
#define _CrabsTKDataRecord			31
#define _CrabsTKDataDataset			32
#define _CrabsTKDataAsciiPlot			33
#define _CrabsTKDataRelease			34
#define _CrabsTKEnvCore			35
#define _CrabsTKEnvRelease			36
#define _CrabsTKExoCore			37
#define _CrabsTKExoRelease			38
#define _CrabsTKFormsCore			39
#define _CrabsTKFormsRelease			40
#define _CrabsTKIMULCore			41
#define _CrabsTKIMULRelease			42
#define _CrabsTKIPCCore			43
#define _CrabsTKIPCRing			44
#define _CrabsTKIPCLegacyRed			45
#define _CrabsTKIPCTwoProc			46
#define _CrabsTKIPCRelease			47
#define _CrabsTKJSXCore			48
#define _CrabsTKJSXRelease			49
#define _CrabsTKMathCore			50
#define _CrabsTKMathCudaBlas			51
#define _CrabsTKMathRelease			52
#define _CrabsTKPlotCore			53
#define _CrabsTKPlotPlot			54
#define _CrabsTKPlotRelease			55
#define _CrabsTKProCore			56
#define _CrabsTKProRelease			57
#define _CrabsTKTouchCore			58
#define _CrabsTKTouchRelease			59
#define _CrabsTKWebCore			60
#define _CrabsTKWebRelease			61
#define _CrabsTKWhoCore			62
#define _CrabsTKWhoRelease			63
#define _CrabsTKOpenAiCore			64
#define _CrabsTKOpenAiRelease			65
#define _CrabsTKRelease			66
#define _SeamN _CrabsTKRelease

#include <_Config.h>
#include <ASCIICrabs/_Config.h>
#ifdef _Seam
#undef _Seam
#endif
#define _Seam _SeamN
#include <ASCIICrabs/_Debug.h>
#include <ASCIICrabs/ROut.h>
#include <ASCIICrabs/AType.hpp>
#include <ASCIICrabs/Math.hxx>
#include <ASCIICrabs/_Package.hxx>
#include <ASCIICrabs/Test.hpp>
#include "Audio/_Seams.hxx"
#include "Code/_Seams.hxx"
#include "Data/_Seams.hxx"
#include "Env/_Seams.hxx"
#include "Forms/_Seams.hxx"
#include "IMUL/_Seams.hxx"
#include "IPC/_Seams.hxx"
#include "JSX/_Seams.hxx"
#include "Math/_Seams.hxx"
#include "Plot/_Seams.hxx"
#include "Touch/_Seams.hxx"
#include "Web/_Seams.hxx"
#include "Who/_Seams.hxx"
#include "OpenAI/_Seams.hxx"
#include "Release.hxx"

using namespace CTK;

ISC main(ISC arg_count, CHA** args) {
  const CHA* argss = ArgsToString(arg_count, args);
  #if _Seam == _SeamN
  return SeamResult(CTKTest::Release(argss));
  #else
  return SeamResult(TTestTree<CTKAudioTest::Main,
    CTKCodeTest::Main,
    CTKDataTest::Main,
    CTKEnvTest::Main,
    CTKFormsTest::Main,
    CTKIMULTest::Main,
    CTKIPCTest::Main,
    CTKJSXTest::Main,
    CTKMathTest::Main,
    CTKPlotTest::Main,
    CTKTouchTest::Main,
    CTKWebTest::Main,
    CTKWhoTest::Main,
    CTKOpenAITest::Main
  >(argss));
  #endif
}
