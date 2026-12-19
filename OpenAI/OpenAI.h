// Copyright AStarship <https://astarship.net>.
// OpenAI-compatible chat client — CrabsTK module.
//
// A minimal OpenAI /v1/chat/completions client in the CrabsTK style:
// POSIX sockets only (no C++ standard library), caller-owned fixed
// buffers, CamelCase types, CTK::OpenAI namespace.
//
// Purpose: let any AStarship C++ (iGeek and tools) use the local
// language-model fleet — point the client at the switchyard
// (192.168.50.225:4000; lanes and models per ~/.hermes/profiles.yaml,
// default Qwen4-35B_A3B) or at the astar-arc bridge
// (192.168.50.200:5001, model SpikeLive), which serves the trained
// checkpoint as it lands, same protocol.

#pragma once
#ifndef CRABS_OPENAI_H
#define CRABS_OPENAI_H

#include "../_Config.h"

namespace CTK {
namespace OpenAI {

// Token usage reported by the server, when present.
struct TOpenAiUsage {
  ISC prompt_tokens;
  ISC completion_tokens;
};

// One completed chat turn.
struct TOpenAiChat {
  CHA content[16384];
  ISC content_len;
  CHA finish_reason[32];
  ISC finish_reason_len;
  TOpenAiUsage usage;
  ISC status;  //< HTTP status; negative = transport error (-1 connect,
               //< -2 send, -3 receive timeout, -4 malformed response).
};

// The client. One socket per connection; Ask() opens, asks, closes.
struct TOpenAiClient {
  CHA host[128];
  ISC host_len;
  ISC port;
  CHA api_key[256];
  ISC api_key_len;
  CHA model[128];
  ISC model_len;
  ISC timeout_s;
  ISC max_tokens;
};

// Configure the client. Host must be a dotted-quad IPv4 address (the
// hosts we talk to sit on fixed LAN addresses; no DNS by design).
void Setup(TOpenAiClient* client, const CHA* host, ISC port,
           const CHA* api_key, const CHA* model);

// Ask the model one user message. Returns the HTTP status (or the
// negative transport codes above); fills `chat` on success.
ISC Ask(TOpenAiClient* client, const CHA* prompt, TOpenAiChat* chat);

}  // namespace OpenAI
}  // namespace CTK

#endif  //< CRABS_OPENAI_H
