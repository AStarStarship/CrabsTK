// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKOpenAiRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
/* Setup is declared in OpenAI.h and defined (inline) in OpenAI.hxx; the
   single-TU seam links no module .cpp, so pull the body in here. Ask() does
   socket I/O and is deliberately not exercised. */
#include "../../OpenAI/OpenAI.hxx"
using namespace ::_;
using namespace ::CTK::OpenAI;
namespace CTKOpenAITest {
inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKOpenAiCore
  _ATestBegin;
  (void)args;

  // Setup copies host/key/model into the caller-owned struct (truncating at
  // the field caps) and pins the transport defaults.
  {
    TOpenAiClient c;
    Setup(&c, "192.168.50.225", 4000, "secret-key", "my-model");
    _DCheck(c.port == 4000, "openai: port copied");
    _DCheck(c.host_len == 14 && c.host[0] == '1' && c.host[13] == '5',
            "openai: host copied with length");
    _DCheck(c.api_key_len == 10 && c.api_key[0] == 's' && c.api_key[9] == 'y',
            "openai: api key copied with length");
    _DCheck(c.model_len == 8 && c.model[0] == 'm' && c.model[7] == 'l',
            "openai: model copied with length");
    _DCheck(c.timeout_s == 120, "openai: default timeout 120s");
    _DCheck(c.max_tokens == 256, "openai: default max_tokens 256");
    _DCheck(c.host[c.host_len] == 0 && c.model[c.model_len] == 0,
            "openai: strings null-terminated");
  }

  // A null API key leaves the key empty rather than copying garbage.
  {
    TOpenAiClient c;
    Setup(&c, "h", 1, _NilP, "m");
    _DCheck(c.api_key_len == 0 && c.api_key[0] == 0, "openai: null key is empty");
  }
#endif
  return _NilP;
}
}  //< namespace CTKOpenAITest
