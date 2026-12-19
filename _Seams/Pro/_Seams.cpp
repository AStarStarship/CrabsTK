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
#define _CrabsTKFormsCore			37
#define _CrabsTKFormsRelease			38
#define _CrabsTKIMULCore			39
#define _CrabsTKIMULRelease			40
#define _CrabsTKIPCCore			41
#define _CrabsTKIPCRing			42
#define _CrabsTKIPCLegacyRed			43
#define _CrabsTKIPCTwoProc			44
#define _CrabsTKIPCRelease			45
#define _CrabsTKMathCore			46
#define _CrabsTKMathCudaBlas			47
#define _CrabsTKMathRelease			48
#define _CrabsTKPlotCore			49
#define _CrabsTKPlotPlot			50
#define _CrabsTKPlotRelease			51
#define _CrabsTKProCore			52
#define _CrabsTKProRelease			53
#define _CrabsTKTouchCore			54
#define _CrabsTKTouchRelease			55
#define _CrabsTKWebCore			56
#define _CrabsTKWebRelease			57
#define _CrabsTKWhoCore			58
#define _CrabsTKWhoRelease			59
#define _CrabsTKOpenAiCore			60
#define _CrabsTKOpenAiRelease			61
#define _SeamN _CrabsTKProRelease

#include <_Config.h>
#include <ASCIICrabs/_Config.h>
#ifdef _Seam
#undef _Seam
#endif
#define _Seam _SeamN
#include <ASCIICrabs/_Debug.h>
#include <ASCIICrabs/Math.hxx>
#include <ASCIICrabs/_Package.hxx>
#include <ASCIICrabs/Test.hpp>
#include "../../Pro/Global.h"
using namespace ::CTK;
using namespace ::CTK::Pro;

#include "_Seams.hxx"

ISC main(ISC arg_count, CHA** args) {
  const CHA* argss = ArgsToString(arg_count, args);
  return SeamResult(CTKProTest::Main(argss));
}
