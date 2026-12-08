/*
 * Modified source for this distribution of bzip2 1.0.8.
 * See THIRD-PARTY-NOTICES.txt and AI-GENERATED-NOTICE.txt.
 * All applicable upstream license conditions remain in effect.
 */

/*--

This file is a part of libsais, a library for linear time suffix array,
longest common prefix array and burrows wheeler transform construction.

   Copyright (c) 2021-2024 Ilya Grebnov <ilya.grebnov@gmail.com>
   Modifications Copyright (C) 2024-2025, Advanced Micro Devices. All rights reserved.

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.

Please see the file LICENSE for full copyright information.
In this distribution, the applicable libsais license is also
provided in LIBSAIS-LICENSE.txt and LICENSES/Apache-2.0.txt.

--*/

/* Adapted from AOCL 6.0.0 for standalone bzip2. Only circular BWT is exposed internally. */
#ifndef BZ_LIBSAIS_H
#define BZ_LIBSAIS_H
#include <stdint.h>
#include "bzlib.h"
#define BUCKETS_INDEX4(c, s) (((c) << 2) + (s))
#define AOCL_LIBSAIS_MOD_ELEMENTS 2
#define BZ_LIBSAIS_FS 40
#if defined(__GNUC__) || defined(__clang__)
#define BZ_SAIS_HIDDEN __attribute__((visibility("hidden")))
#else
#define BZ_SAIS_HIDDEN
#endif
/* T has two writable prefix bytes. SA has the precomputed LMS list and buckets.
   Returns the zero-rotation rank, or -1 (invalid state), -2 (allocation failure).
   indices!=0 selects sorted rotation indices rather than BWT bytes. */
BZ_SAIS_HIDDEN int32_t bz2_sais_circular(bz_stream *strm, const uint8_t *T,
    int32_t *SA, int32_t n, int32_t indices);
#endif
