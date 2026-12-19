// Copyright AStarship <https://astarship.net>.
// Minimal debug hooks (same guard pattern as IPC/_Debug.h).

#ifndef _OPENAI_DEBUG_H
#define _OPENAI_DEBUG_H

#ifndef D_COUT
#ifdef _DEBUG
#define D_COUT(x) printf x
#else
#define D_COUT(x)
#endif
#endif

#endif  //< _OPENAI_DEBUG_H
