// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKWebRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
#include <string.h>
using namespace ::_;
using namespace ::CTK::Web;
namespace CTKWebTest {

// A minimal route handler for the round-trip test.
static void HelloHandler(THttpRequest& req, THttpResponse& resp) {
  (void)req;
  resp.SetText("ok");
}

inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKWebCore
  _ATestBegin;
  (void)args;

  // HTTP request parsing: method, target and body are split from the raw
  // request line + blank-line terminator.
  {
    THttpRequest req;
    const CHA raw[] = "GET /index.html HTTP/1.1\r\n\r\nhello";
    _DCheck(req.Parse(raw, (ISC)(sizeof(raw) - 1)) == 0, "web: request parses");
    _DCheck(req.method_len == 3 && req.method[0] == 'G' && req.method[1] == 'E' &&
                req.method[2] == 'T',
            "web: method is GET");
    _DCheck(req.target_len == 11 && req.target[0] == '/' &&
                req.target[10] == 'l',
            "web: target is /index.html");
    _DCheck(req.body_len == 5 && req.body[0] == 'h' && req.body[4] == 'o',
            "web: body is hello");
  }

  // Response serialization: status line, headers, then the body bytes.
  {
    THttpResponse resp;
    resp.SetText("hi");
    CHA out[512];
    ISC n = resp.Serialize(out, 512);
    _DCheck(n > 0, "web: serialize produces bytes");
    _DCheck(memcmp(out, "HTTP/1.1 200 OK\r\n", 16) == 0,
            "web: status line is HTTP/1.1 200 OK");
    _DCheck(out[n - 2] == 'h' && out[n - 1] == 'i',
            "web: body bytes end the response");
  }

  // Route registration and matching.
  {
    WebApp app;
    app.Route("/hello", HelloHandler);
    _DCheck(app.Match("/hello", 6) == HelloHandler, "web: route matches");
    _DCheck(app.Match("/nope", 5) == _NilP, "web: unknown route is nil");
    _DCheck(app.Match("/hell", 5) == _NilP, "web: prefix is not a match");
  }

  // Full request round-trip: parse, match, respond, serialize.
  {
    WebApp app;
    app.Route("/hello", HelloHandler);
    CHA raw[] = "GET /hello HTTP/1.1\r\n\r\n";
    CHA out[16384];
    ISC n = app.Handle(raw, (ISC)(sizeof(raw) - 1), out, 16384);
    _DCheck(n > 0, "web: handle produces a response");
    _DCheck(memcmp(out, "HTTP/1.1 200 OK\r\n", 16) == 0,
            "web: handle responds 200 OK");
  }
#endif
  return _NilP;
}
}  //< namespace CTKWebTest
