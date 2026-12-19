// Copyright AStarship <https://astarship.net>.
// OpenAiChat — command-line demo for the CrabsTK OpenAI client.
//
// Usage: OpenAiChat "prompt" [model] [host:port]
// Defaults: model Nemotron3.5-Lightning, switchyard 192.168.50.225:4000.
// The API key comes from the OPENAI_API_KEY environment variable.
//
// Build (from CrabsTK/):
//   g++ -std=c++2b -O2 -I. -I../ASCIICrabs/_Seams -I../ASCIICrabs
//       -I.. OpenAI/OpenAiChat.cpp -o OpenAiChat

#include "OpenAI/OpenAI.hxx"

#include <stdlib.h>
#include <stdio.h>

using namespace CTK;
using namespace CTK::OpenAI;

int main(int argc, char** argv) {
  const CHA* prompt = (argc > 1) ? argv[1] : "Say hello in one line.";
  const CHA* model = (argc > 2) ? argv[2] : "Nemotron3.5-Lightning";
  CHA host[128];
  ISC port = 4000;
  // Parse host:port.
  const CHA* host_port = (argc > 3) ? argv[3] : "192.168.50.225:4000";
  ISC i = 0;
  while (host_port[i] && host_port[i] != ':' && i < 127) {
    host[i] = host_port[i];
    i++;
  }
  host[i] = 0;
  if (host_port[i] == ':') {
    port = 0;
    i++;
    while (host_port[i] >= '0' && host_port[i] <= '9')
      port = port * 10 + (host_port[i++] - '0');
  }
  const CHA* api_key = getenv("OPENAI_API_KEY");
  if (!api_key) {
    printf("OpenAiChat: set OPENAI_API_KEY before running.\n");
    return 1;
  }

  TOpenAiClient client;
  Setup(&client, host, port, api_key, model);
  client.max_tokens = 2048;

  printf("asking %s:%d model=%s ...\n", host, port, model);
  TOpenAiChat chat;
  ISC status = Ask(&client, prompt, &chat);
  printf("status=%d finish=%.*s prompt_tokens=%d completion_tokens=%d\n",
         status, (int)chat.finish_reason_len, chat.finish_reason,
         (int)chat.usage.prompt_tokens, (int)chat.usage.completion_tokens);
  printf("---- reply ----\n%.*s\n---- end ------\n",
         (int)chat.content_len, chat.content);
  return (status == 200) ? 0 : 1;
}
