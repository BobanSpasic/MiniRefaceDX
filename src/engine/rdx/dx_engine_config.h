// SPDX-License-Identifier: GPL-3.0-or-later
// MiniRefaceDX portable engine build defaults. The MiniDexed/Circle build may
// override these values with compiler definitions after checking timing.

#pragma once

#ifndef SAMPLE_RATE
#define SAMPLE_RATE 44100
#endif

#ifndef DMA_BUFFER_LEN
#define DMA_BUFFER_LEN 64
#endif

#ifndef MAX_VOICES
#define MAX_VOICES 8
#endif

#ifndef MAX_VOICES_PER_NOTE
#define MAX_VOICES_PER_NOTE 2
#endif

#ifndef TIMING_CORRECTION
#define TIMING_CORRECTION 1.0f
#endif
