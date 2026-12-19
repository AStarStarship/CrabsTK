// Copyright AStarship <https://astarship.net>.
// OpenAI module configuration — canonical types from the CrabsTK/ASCIICrabs
// config chain (same pattern as IPC/_Config.h).

#pragma once
#ifndef CRABSTK_OPENAI_CONFIG_H
#define CRABSTK_OPENAI_CONFIG_H

#include "../_Config.h"

// Compile-time type-identity against the canonical ASCIICrabs configuration.
#include <type_traits>
static_assert(std::is_same<CHA, CHR>::value,
              "OpenAI CHA must be the canonical ASCIICrabs CHR");
static_assert(std::is_same<ISC, ISC>::value,
              "OpenAI ISC must be the canonical 32-bit signed index");
static_assert(std::is_same<BOL, BOL>::value,
              "OpenAI BOL must be the canonical BOL");

#endif  //< CRABSTK_OPENAI_CONFIG_H
