// Copyright AStarship <https://astarship.net>.
// OpenAI-compatible chat client — implementation (no standard library).
//
// Transport: a plain TCP connection with a hand-built HTTP/1.1 POST.
// The only external symbols are POSIX sockets and memcpy/memset.

#pragma once
#ifndef CRABS_OPENAI_HXX
#define CRABS_OPENAI_HXX

#include "OpenAI.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

namespace CTK {
namespace OpenAI {

typedef unsigned short TPortWord;
typedef sockaddr* TSockAddrPointer;

namespace {
const ISC kOpenAiMaxRequest = 65536;
const ISC kOpenAiMaxResponse = 131072;
const ISC kOpenAiConnectError = -1;
const ISC kOpenAiSendError = -2;
const ISC kOpenAiReceiveError = -3;
const ISC kOpenAiParseError = -4;
}

inline void Setup(TOpenAiClient* client, const CHA* host, ISC port,
                  const CHA* api_key, const CHA* model) {
  ISC i = 0;
  while (host[i] && i < 127) { client->host[i] = host[i]; i++; }
  client->host[i] = 0;
  client->host_len = i;
  client->port = port;
  i = 0;
  if (api_key) {
    while (api_key[i] && i < 255) { client->api_key[i] = api_key[i]; i++; }
  }
  client->api_key[i] = 0;
  client->api_key_len = i;
  i = 0;
  while (model[i] && i < 127) { client->model[i] = model[i]; i++; }
  client->model[i] = 0;
  client->model_len = i;
  client->timeout_s = 120;
  client->max_tokens = 256;
}

namespace {

// Append one character to a buffer, if it fits. Returns the new length.
ISC EmitChar(CHA* buffer, ISC capacity, ISC length, CHA character) {
  if (length < capacity - 1) buffer[length++] = character;
  return length;
}

// Append a literal string. Returns the new length.
ISC EmitText(CHA* buffer, ISC capacity, ISC length, const CHA* text) {
  ISC i = 0;
  while (text[i] && length < capacity - 1) buffer[length++] = text[i++];
  return length;
}

// Append a decimal integer. Returns the new length.
ISC EmitInteger(CHA* buffer, ISC length, ISC value) {
  CHA digits[16];
  ISC count = 0;
  if (value == 0) digits[count++] = '0';
  while (value > 0) {
    digits[count++] = CHA('0' + (value % 10));
    value /= 10;
  }
  while (count > 0) buffer[length++] = digits[--count];
  return length;
}

// Find `pattern` inside `text[0..length)`. Returns the byte offset or -1.
ISC FindToken(const CHA* text, ISC length, const CHA* pattern) {
  ISC pattern_length = 0;
  while (pattern[pattern_length]) pattern_length++;
  if (pattern_length == 0 || pattern_length > length) return -1;
  for (ISC i = 0; i + pattern_length <= length; i++) {
    ISC k = 0;
    while (k < pattern_length && text[i + k] == pattern[k]) k++;
    if (k == pattern_length) return i;
  }
  return -1;
}

// Find `pattern` inside `text[0..length)` with ASCII case folding —
// HTTP header names are case-insensitive ("content-length:" vs
// "Content-Length:"). JSON keys stay case-sensitive and use FindToken.
ISC FindTokenFoldCase(const CHA* text, ISC length, const CHA* pattern) {
  ISC pattern_length = 0;
  while (pattern[pattern_length]) pattern_length++;
  if (pattern_length == 0 || pattern_length > length) return -1;
  for (ISC i = 0; i + pattern_length <= length; i++) {
    ISC k = 0;
    while (k < pattern_length) {
      CHA a = text[i + k];
      CHA b = pattern[k];
      if (a >= 'A' && a <= 'Z') a = CHA(a + 32);
      if (b >= 'A' && b <= 'Z') b = CHA(b + 32);
      if (a != b) break;
      k++;
    }
    if (k == pattern_length) return i;
  }
  return -1;
}

// Find the LAST occurrence of `pattern` (used for JSON fields that
// repeat — reasoning_content precedes content in vLLM replies, usage
// follows choices, so the last match is the one we want).
ISC FindLastToken(const CHA* text, ISC length, const CHA* pattern) {
  ISC pattern_length = 0;
  while (pattern[pattern_length]) pattern_length++;
  if (pattern_length == 0 || pattern_length > length) return -1;
  for (ISC i = length - pattern_length; i >= 0; i--) {
    ISC k = 0;
    while (k < pattern_length && text[i + k] == pattern[k]) k++;
    if (k == pattern_length) return i;
  }
  return -1;
}

// Copy a JSON-escaped string at `offset` (which points at the opening
// quote) into `out`, unescaping as we go. Handles \" \\ \/ \b \f \n \r
// \t and \uXXXX (hex digits are consumed; the glyph is emitted as '?').
// Returns the output length.
ISC ParseQuotedString(const CHA* body, ISC length, ISC offset,
                      CHA* out, ISC out_capacity) {
  ISC out_length = 0;
  ISC i = offset;
  if (i >= length || body[i] != '"') return 0;
  i++;  //< consume the opening quote.
  while (i < length && out_length < out_capacity - 1) {
    CHA c = body[i];
    if (c == '"') break;  //< closing quote.
    if (c == '\\' && i + 1 < length) {
      CHA e = body[i + 1];
      switch (e) {
        case '"': out[out_length++] = '"'; i += 2; continue;
        case '\\': out[out_length++] = '\\'; i += 2; continue;
        case '/': out[out_length++] = '/'; i += 2; continue;
        case 'b': out[out_length++] = '\b'; i += 2; continue;
        case 'f': out[out_length++] = '\f'; i += 2; continue;
        case 'n': out[out_length++] = '\n'; i += 2; continue;
        case 'r': out[out_length++] = '\r'; i += 2; continue;
        case 't': out[out_length++] = '\t'; i += 2; continue;
        case 'u': {
          // Consume up to four hex digits, then emit a placeholder.
          out[out_length++] = '?';
          i += 2;
          ISC digits = 0;
          while (i < length && digits < 4) {
            CHA h = body[i];
            BOL hex = (h >= '0' && h <= '9') || (h >= 'a' && h <= 'f') ||
                      (h >= 'A' && h <= 'F');
            if (!hex) break;
            i++;
            digits++;
          }
          continue;
        }
        default: out[out_length++] = e; i += 2; continue;
      }
    }
    out[out_length++] = c;
    i++;
  }
  out[out_length] = 0;
  return out_length;
}

// Parse a decimal integer at `offset`. Returns the value.
ISC ParseInteger(const CHA* body, ISC length, ISC offset) {
  ISC value = 0;
  ISC i = offset;
  while (i < length && body[i] >= '0' && body[i] <= '9') {
    value = value * 10 + (body[i] - '0');
    i++;
  }
  return value;
}

// Send the whole buffer (partial sends handled). Returns 0 or -1.
ISC SendAll(ISC socket, const CHA* buffer, ISC length) {
  ISC sent = 0;
  while (sent < length) {
    ISC n = send(socket, buffer + sent, length - sent, MSG_NOSIGNAL);
    if (n < 0) {
      if (errno == EINTR) continue;
      return -1;
    }
    if (n == 0) return -1;
    sent += n;
  }
  return 0;
}

// Fill `chat` from a successful OpenAI chat.completion JSON body.
void ParseChatBody(const CHA* body, ISC length, TOpenAiChat* chat) {
  const CHA content_key[] = "\"content\":\"";
  ISC content_offset = FindLastToken(body, length, content_key);
  if (content_offset >= 0) {
    chat->content_len = ParseQuotedString(
        body, length, content_offset + 10, chat->content, 16384);
  } else {
    chat->content_len = 0;
    chat->content[0] = 0;
  }
  const CHA finish_key[] = "\"finish_reason\":\"";
  ISC finish_offset = FindLastToken(body, length, finish_key);
  chat->finish_reason_len = 0;
  if (finish_offset >= 0) {
    chat->finish_reason_len = ParseQuotedString(
        body, length, finish_offset + 16, chat->finish_reason, 32);
  } else {
    chat->finish_reason[0] = 0;
  }
  chat->usage.prompt_tokens = 0;
  chat->usage.completion_tokens = 0;
  const CHA prompt_key[] = "\"prompt_tokens\":";
  const CHA completion_key[] = "\"completion_tokens\":";
  ISC prompt_offset = FindLastToken(body, length, prompt_key);
  ISC completion_offset = FindLastToken(body, length, completion_key);
  if (prompt_offset >= 0)
    chat->usage.prompt_tokens =
        ParseInteger(body, length, prompt_offset + 16);
  if (completion_offset >= 0)
    chat->usage.completion_tokens =
        ParseInteger(body, length, completion_offset + 20);
}

}  // namespace

inline ISC Ask(TOpenAiClient* client, const CHA* prompt, TOpenAiChat* chat) {
  // ---- build the request -----------------------------------------------
  static CHA request[kOpenAiMaxRequest];
  static CHA escaped[32768];
  ISC request_length = 0;
  ISC escaped_length = 0;
  // JSON-escape the prompt.
  ISC p = 0;
  while (prompt[p] && escaped_length < 32767) {
    CHA c = prompt[p];
    switch (c) {
      case '"': escaped_length = EmitText(escaped, 32768, escaped_length, "\\\""); break;
      case '\\': escaped_length = EmitText(escaped, 32768, escaped_length, "\\\\"); break;
      case '\n': escaped_length = EmitText(escaped, 32768, escaped_length, "\\n"); break;
      case '\r': escaped_length = EmitText(escaped, 32768, escaped_length, "\\r"); break;
      case '\t': escaped_length = EmitText(escaped, 32768, escaped_length, "\\t"); break;
      default:
        if (c < 32) {
          escaped_length = EmitText(escaped, 32768, escaped_length, "\\u00");
          CHA hex[] = "0123456789abcdef";
          escaped_length = EmitChar(escaped, 32768, escaped_length, hex[(c >> 4) & 15]);
          escaped_length = EmitChar(escaped, 32768, escaped_length, hex[c & 15]);
        } else {
          escaped_length = EmitChar(escaped, 32768, escaped_length, c);
        }
        break;
    }
    p++;
  }
  escaped[escaped_length] = 0;
  // Headers.
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            "POST /v1/chat/completions HTTP/1.1\r\n");
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            "Host: ");
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            client->host);
  request_length = EmitChar(request, kOpenAiMaxRequest, request_length, ':');
  request_length = EmitInteger(request, request_length, client->port);
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            "\r\nContent-Type: application/json\r\n");
  if (client->api_key_len > 0) {
    request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                              "Authorization: Bearer ");
    request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                              client->api_key);
    request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                              "\r\n");
  }
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            "Connection: close\r\n");
  // Body: {"model":...,"messages":[{"role":"user","content":"..."}],
  //        "max_tokens":N,"temperature":0.7,"stream":false}
  CHA body[49152];
  ISC body_length = 0;
  body_length = EmitText(body, 49152, body_length,
                         "{\"model\":\"");
  body_length = EmitText(body, 49152, body_length, client->model);
  body_length = EmitText(body, 49152, body_length,
                         "\",\"messages\":[{\"role\":\"user\",\"content\":\"");
  body_length = EmitText(body, 49152, body_length, escaped);
  body_length = EmitText(body, 49152, body_length,
                         "\"}],\"max_tokens\":");
  body_length = EmitInteger(body, body_length, client->max_tokens);
  body_length = EmitText(body, 49152, body_length,
                         ",\"temperature\":0.7,\"stream\":false}");
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            "Content-Length: ");
  request_length = EmitInteger(request, request_length, body_length);
  request_length = EmitText(request, kOpenAiMaxRequest, request_length,
                            "\r\n\r\n");
  for (ISC i = 0; i < body_length; i++)
    request_length = EmitChar(request, kOpenAiMaxRequest, request_length,
                              body[i]);

  // ---- connect ----------------------------------------------------------
  ISC socket_handle = socket(AF_INET, SOCK_STREAM, 0);
  if (socket_handle < 0) return kOpenAiConnectError;
  struct timeval deadline;
  deadline.tv_sec = client->timeout_s;
  deadline.tv_usec = 0;
  setsockopt(socket_handle, SOL_SOCKET, SO_SNDTIMEO, &deadline,
             sizeof(deadline));
  setsockopt(socket_handle, SOL_SOCKET, SO_RCVTIMEO, &deadline,
             sizeof(deadline));
  sockaddr_in address;
  memset(&address, 0, sizeof(address));
  address.sin_family = AF_INET;
  address.sin_port = htons(TPortWord(client->port));
  address.sin_addr.s_addr = inet_addr(client->host);
  if (connect(socket_handle, TSockAddrPointer(&address), sizeof(address)) < 0) {
    close(socket_handle);
    return kOpenAiConnectError;
  }

  // ---- send --------------------------------------------------------------
  if (SendAll(socket_handle, request, request_length) != 0) {
    close(socket_handle);
    return kOpenAiSendError;
  }

  // ---- receive -----------------------------------------------------------
  static CHA response[kOpenAiMaxResponse];
  ISC response_length = 0;
  ISC header_end = -1;
  // Read until we see the end of the header block.
  for (;;) {
    ISC n = recv(socket_handle, response + response_length,
                 kOpenAiMaxResponse - 1 - response_length, 0);
    if (n <= 0) {
      if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
      if (n < 0 && errno == EINTR) continue;
      break;  //< EOF or error.
    }
    response_length += n;
    response[response_length] = 0;
    ISC terminator = FindToken(response, response_length, "\r\n\r\n");
    if (terminator >= 0) {
      header_end = terminator + 4;
      break;
    }
    if (response_length >= kOpenAiMaxResponse - 1) break;
  }
  if (header_end < 0) {
    close(socket_handle);
    return kOpenAiReceiveError;
  }
  // Parse the status line.
  ISC status = 0;
  if (response_length > 12 && response[0] == 'H') {
    // "HTTP/1.1 200 ..." — digits start after the space.
    ISC i = 0;
    while (i < response_length && response[i] != ' ') i++;
    i++;
    while (i < response_length && response[i] >= '0' && response[i] <= '9') {
      status = status * 10 + (response[i] - '0');
      i++;
    }
  }
  // Parse Content-Length (header names are case-insensitive).
  ISC content_length = -1;
  const CHA length_key[] = "Content-Length:";
  ISC key_offset = FindTokenFoldCase(response, header_end, length_key);
  // Detect chunked transfer encoding.
  const CHA chunked_key[] = "Transfer-Encoding:";
  ISC chunked_offset = FindTokenFoldCase(response, header_end, chunked_key);
  BOL chunked = false;
  if (chunked_offset >= 0) {
    ISC c = chunked_offset + 18;
    while (c < header_end && response[c] == ' ') c++;
    chunked = FindTokenFoldCase(response + c, header_end - c, "chunked") == 0;
  }
  if (key_offset >= 0) {
    ISC i = key_offset + 15;
    if (i < header_end && response[i] == ' ') i++;
    content_length = ParseInteger(response, header_end, i);
  }
  // Read the body: exact count if Content-Length was given, otherwise
  // until the server closes the connection.
  ISC body_start = response_length;  //< bytes already past the headers.
  ISC body_needed = content_length;
  if (body_needed >= 0) {
    ISC already = response_length - header_end;
    if (already < 0) already = 0;
    while (already < body_needed &&
           response_length < kOpenAiMaxResponse - 1) {
      ISC n = recv(socket_handle, response + response_length,
                   kOpenAiMaxResponse - 1 - response_length, 0);
      if (n <= 0) {
        if (n < 0 && errno == EINTR) continue;
        break;
      }
      response_length += n;
      already += n;
    }
  } else {
    while (response_length < kOpenAiMaxResponse - 1) {
      ISC n = recv(socket_handle, response + response_length,
                   kOpenAiMaxResponse - 1 - response_length, 0);
      if (n <= 0) {
        if (n < 0 && errno == EINTR) continue;
        break;
      }
      response_length += n;
    }
  }
  close(socket_handle);
  response[response_length] = 0;
  (void)body_start;
  ISC body_offset = header_end;
  ISC body_size = response_length - header_end;
  if (body_size < 0) body_size = 0;
  // De-chunk a chunked body in place: each chunk is "<hexsize>\r\n
  // <data>\r\n", terminated by a zero-size chunk. The de-chunked body
  // overwrites the wire bytes (it is always shorter).
  if (chunked && body_size > 0) {
    ISC read_cursor = 0;
    ISC write_cursor = 0;
    for (;;) {
      ISC line_end = -1;
      for (ISC c = read_cursor; c + 1 < body_size; c++) {
        if (response[body_offset + c] == '\r' &&
            response[body_offset + c + 1] == '\n') {
          line_end = c;
          break;
        }
      }
      if (line_end < 0) break;
      ISC chunk_size = 0;
      ISC d = read_cursor;
      while (d < line_end) {
        CHA h = response[body_offset + d];
        ISC digit = 0;
        if (h >= '0' && h <= '9') digit = h - '0';
        else if (h >= 'a' && h <= 'f') digit = h - 'a' + 10;
        else if (h >= 'A' && h <= 'F') digit = h - 'A' + 10;
        else break;
        chunk_size = chunk_size * 16 + digit;
        d++;
      }
      if (chunk_size == 0) break;  //< terminal chunk.
      ISC data_start = line_end + 2;
      for (ISC c = 0; c < chunk_size && data_start + c < body_size; c++)
        response[body_offset + write_cursor++] =
            response[body_offset + data_start + c];
      read_cursor = data_start + chunk_size + 2;  //< skip the trailing CRLF.
    }
    body_size = write_cursor;
  }

  chat->status = status;
  chat->usage.prompt_tokens = 0;
  chat->usage.completion_tokens = 0;
  chat->finish_reason_len = 0;
  chat->finish_reason[0] = 0;
  if (status == 200) {
    if (body_size <= 0) return kOpenAiParseError;
    ParseChatBody(response + body_offset, body_size, chat);
    return status;
  }
  // Error response: hand the body text to the caller.
  chat->content_len = 0;
  ISC i = 0;
  while (i < body_size && chat->content_len < 16383)
    chat->content[chat->content_len++] = response[body_offset + i++];
  chat->content[chat->content_len] = 0;
  return status;
}

}  // namespace OpenAI
}  // namespace CTK

#endif  //< CRABS_OPENAI_HXX
