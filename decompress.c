
/*-------------------------------------------------------------*/
/*--- Decompression machinery                               ---*/
/*---                                          decompress.c ---*/
/*-------------------------------------------------------------*/

/* ------------------------------------------------------------------
   This file is part of bzip2/libbzip2, a program and library for
   lossless, block-sorting data compression.

   bzip2/libbzip2 version 1.0.8 of 13 July 2019
   Copyright (C) 1996-2019 Julian Seward <jseward@acm.org>
   Modifications Copyright (C) 2023-2026, Advanced Micro Devices. All rights reserved.
   AOCL-derived optimization adapted for standalone bzip2; see AOCL-LICENSE.txt
   and AOCL-NOTICE.txt.

   Please read the WARNING, DISCLAIMER and PATENTS sections in the 
   README file.

   This program is released under the terms of the license contained
   in the file LICENSE.
   ------------------------------------------------------------------ */


#include "bzlib_private.h"
#ifdef BZ_OPT_FAST_HUFFMAN
#include <string.h>
#endif


/*---------------------------------------------------*/
static
void makeMaps_d ( DState* s )
{
   Int32 i;
   s->nInUse = 0;
   for (i = 0; i < 256; i++)
      if (s->inUse[i]) {
         s->seqToUnseq[s->nInUse] = i;
         s->nInUse++;
      }
}


/*---------------------------------------------------*/
#define RETURN(rrr)                               \
   { retVal = rrr; goto save_state_and_return; };

#define GET_BITS(lll,vvv,nnn)                     \
   case lll: s->state = lll;                      \
   while (True) {                                 \
      if (s->bsLive >= nnn) {                     \
         UInt32 v;                                \
         v = (s->bsBuff >>                        \
             (s->bsLive-nnn)) & ((1 << nnn)-1);   \
         s->bsLive -= nnn;                        \
         vvv = v;                                 \
         break;                                   \
      }                                           \
      if (s->strm->avail_in == 0) RETURN(BZ_OK);  \
      s->bsBuff                                   \
         = (s->bsBuff << 8) |                     \
           ((UInt32)                              \
              (*((UChar*)(s->strm->next_in))));   \
      s->bsLive += 8;                             \
      s->strm->next_in++;                         \
      s->strm->avail_in--;                        \
      s->strm->total_in_lo32++;                   \
      if (s->strm->total_in_lo32 == 0)            \
         s->strm->total_in_hi32++;                \
   }

#define GET_UCHAR(lll,uuu)                        \
   GET_BITS(lll,uuu,8)

#define GET_BIT(lll,uuu)                          \
   GET_BITS(lll,uuu,1)

#ifdef BZ_OPT_FAST_HUFFMAN
/* The direct-table idea follows AOCL-Compression 6.0.0,
   Copyright (C) 2023-2026 Advanced Micro Devices. See AOCL-LICENSE.txt
   and AOCL-NOTICE.txt. This standalone implementation retains the
   canonical long-code decoder and resumable bit-reader. */
#define BZ_HUFF_DIRECT_BITS 10
#define BZ_HUFF_SYMBOL_MASK 511U
/* AOCL-inspired second-level lookup, with per-prefix widths and a bounded
   arena instead of unchecked per-block allocations. Codes >17 bits and
   prefixes exceeding the arena budget use the canonical decoder. */
#define BZ_HUFF_FAST_MAX 17
#define BZ_HUFF_SECONDARY_FLAG 0x8000U
#define BZ_HUFF_SECONDARY_OFFSET 0x0fffU
#define BZ_HUFF_SECONDARY_WIDTH(e) (((e) >> 12) & 7U)

static Bool buildHuffDirect(DState *s, Int32 group, Int32 alphaSize)
{
   UInt32 count[21] = {0}, next[21], code = 0;
   UInt32 codes[BZ_MAX_ALPHA_SIZE], used = 0;
   Bool hasSecondary = False;
   Int32 i, len;
   UInt16 *table = s->huffDirect[group];
   UInt16 *secondary = s->huffSecondary[group];
   memset(table, 0, sizeof(s->huffDirect[group]));
   for (i = 0; i < alphaSize; i++) {
      len = s->len[group][i];
      if (len < 1 || len > 20) return False;
      count[len]++;
   }
   for (len = 1; len <= 20; len++) {
      code = (code + count[len - 1]) << 1;
      if (code + count[len] > (1U << len)) return False;
      next[len] = code;
   }
   /* Assign canonical codes and determine each secondary prefix width. */
   for (i = 0; i < alphaSize; i++) {
      UInt32 start, end, width, prefix;
      len = s->len[group][i];
      codes[i] = next[len]++;
      if (len > BZ_HUFF_FAST_MAX) continue;
      if (len > BZ_HUFF_DIRECT_BITS) {
         hasSecondary = True;
         width = (UInt32)(len - BZ_HUFF_DIRECT_BITS);
         prefix = codes[i] >> width;
         if (width > BZ_HUFF_SECONDARY_WIDTH(table[prefix]))
            table[prefix] = (UInt16)(BZ_HUFF_SECONDARY_FLAG | (width << 12));
         continue;
      }
      start = codes[i] << (BZ_HUFF_DIRECT_BITS - len);
      end = start + (1U << (BZ_HUFF_DIRECT_BITS - len));
      while (start < end) table[start++] = (UInt16)((len << 9) | i);
   }
   if (!hasSecondary) return True;
   /* Allocate bounded slices from the preallocated per-stream arena. */
   for (i = 0; i < (1 << BZ_HUFF_DIRECT_BITS); i++) {
      UInt32 width, span;
      if (!(table[i] & BZ_HUFF_SECONDARY_FLAG)) continue;
      width = BZ_HUFF_SECONDARY_WIDTH(table[i]);
      span = 1U << width;
      if (span > BZ_HUFF_SECONDARY_CAPACITY - used) {
         table[i] = 0;
         continue;
      }
      table[i] |= (UInt16)used;
      memset(secondary + used, 0, span * sizeof(*secondary));
      used += span;
   }
   if (used) for (i = 0; i < alphaSize; i++) {
      UInt32 extra, prefix, descriptor, width, start, end;
      len = s->len[group][i];
      if (len <= BZ_HUFF_DIRECT_BITS || len > BZ_HUFF_FAST_MAX) continue;
      extra = (UInt32)(len - BZ_HUFF_DIRECT_BITS);
      prefix = codes[i] >> extra;
      descriptor = table[prefix];
      if (!(descriptor & BZ_HUFF_SECONDARY_FLAG)) continue;
      width = BZ_HUFF_SECONDARY_WIDTH(descriptor);
      start = (descriptor & BZ_HUFF_SECONDARY_OFFSET) +
              ((codes[i] & ((1U << extra) - 1)) << (width - extra));
      end = start + (1U << (width - extra));
      while (start < end) secondary[start++] = (UInt16)((len << 9) | i);
   }
   return True;
}

/* Read a big-endian word without alignment or aliasing assumptions.
   Clang and GCC fold the portable fallback into an efficient load on x86. */
static inline uint64_t loadHuffBE64(const UChar *p)
{
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && \
    (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__) && \
    (defined(__GNUC__) || defined(__clang__))
   uint64_t word;
   memcpy(&word, p, sizeof(word));
   return __builtin_bswap64(word);
#elif defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && \
      (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
   uint64_t word;
   memcpy(&word, p, sizeof(word));
   return word;
#else
   return ((uint64_t)p[0] << 56) | ((uint64_t)p[1] << 48) |
          ((uint64_t)p[2] << 40) | ((uint64_t)p[3] << 32) |
          ((uint64_t)p[4] << 24) | ((uint64_t)p[5] << 16) |
          ((uint64_t)p[6] << 8)  |  (uint64_t)p[7];
#endif
}

/* Refill the 64-bit reservoir in batches. A miss is transactional: do
   not commit newly read bytes, so the canonical coroutine can resume.
   On a hit, keep the read-ahead for subsequent symbols. At a public
   block/stream boundary return any whole unread bytes to the caller. */
static inline Bool tryHuffDirect(DState *s, Int32 group, Int32 *symbol)
{
   bz_stream *strm = s->strm;
   uint64_t bits = s->bsBuff;
   UInt32 entry, len, old, take = 0;
   Int32 live = s->bsLive;
   if (live < BZ_HUFF_FAST_MAX) {
      take = (UInt32)(64 - live) / 8U;
      if (take > strm->avail_in) take = strm->avail_in;
      if (take) {
         const UChar *p = (const UChar *)strm->next_in;
         if (strm->avail_in >= 8U) {
            uint64_t word = loadHuffBE64(p) >> ((8U - take) * 8U);
            /* A shift by 64 is undefined. With take==8, live is zero. */
            bits = take == 8U ? word : (bits << (take * 8U)) | word;
         } else {
            UInt32 i;
            for (i = 0; i < take; i++) bits = (bits << 8) | p[i];
         }
         live += (Int32)(take * 8U);
      }
   }
   if (live < BZ_HUFF_DIRECT_BITS) return False;
   entry = s->huffDirect[group][(bits >> (live - BZ_HUFF_DIRECT_BITS)) &
                                  ((1U << BZ_HUFF_DIRECT_BITS) - 1)];
   if (entry & BZ_HUFF_SECONDARY_FLAG) {
      UInt32 width = BZ_HUFF_SECONDARY_WIDTH(entry);
      Int32 need = BZ_HUFF_DIRECT_BITS + (Int32)width;
      if (live < need) return False;
      entry = s->huffSecondary[group][(entry & BZ_HUFF_SECONDARY_OFFSET) +
                  ((bits >> (live - need)) & ((1U << width) - 1))];
   }
   if (!entry) return False;
   len = entry >> 9;
   s->bsBuff = bits;
   s->bsLive = live - (Int32)len;
   if (take) {
      strm->next_in += take;
      strm->avail_in -= take;
      old = strm->total_in_lo32;
      strm->total_in_lo32 += take;
      if (strm->total_in_lo32 < old) strm->total_in_hi32++;
   }
   *symbol = (Int32)(entry & BZ_HUFF_SYMBOL_MASK);
   return True;
}

/* Only rewind bytes read in this invocation. At a valid block boundary
   all complete unread bytes are from this call: any partial read from
   an earlier call has been consumed by the resumed GET_BITS operation.
   Do NOT rewind on input starvation: the incomplete GET_BITS operation
   needs its saved bits and must allow the caller to supply another buffer. */
static inline void returnUnreadHuffBytes(DState *s, UInt32 entryAvail)
{
   bz_stream *strm = s->strm;
   UInt32 unread = (UInt32)s->bsLive / 8U;
   UInt32 read = entryAvail - strm->avail_in;
   UInt32 old;
   if (unread > read) unread = read;
   if (!unread) return;
   /* Each successful symbol consumes at least one bit, hence live <= 63. */
   s->bsBuff >>= unread * 8U;
   s->bsLive -= (Int32)(unread * 8U);
   strm->next_in -= unread;
   strm->avail_in += unread;
   old = strm->total_in_lo32;
   strm->total_in_lo32 -= unread;
   if (old < unread) strm->total_in_hi32--;
}
#define BZ_HUFF_TRY(lval) if (!tryHuffDirect(s, gSel, &(lval)))
#define BZ_HUFF_INDEX_LIMIT alphaSize
#define BZ_HUFF_VALIDATE(lval) \
   if ((lval) < 0 || (lval) >= alphaSize || s->len[gSel][lval] != zn) \
      RETURN(BZ_DATA_ERROR)
#else
#define BZ_HUFF_TRY(lval)
#define BZ_HUFF_VALIDATE(lval)
#define BZ_HUFF_INDEX_LIMIT BZ_MAX_ALPHA_SIZE
#endif

/*---------------------------------------------------*/
#define GET_MTF_VAL(label1,label2,lval)           \
{                                                 \
   if (groupPos == 0) {                           \
      groupNo++;                                  \
      if (groupNo >= nSelectors)                  \
         RETURN(BZ_DATA_ERROR);                   \
      groupPos = BZ_G_SIZE;                       \
      gSel = s->selector[groupNo];                \
      gMinlen = s->minLens[gSel];                 \
      gLimit = &(s->limit[gSel][0]);              \
      gPerm = &(s->perm[gSel][0]);                \
      gBase = &(s->base[gSel][0]);                \
   }                                              \
   groupPos--;                                    \
   BZ_HUFF_TRY(lval) {                            \
   zn = gMinlen;                                  \
   GET_BITS(label1, zvec, zn);                    \
   while (1) {                                    \
      if (zn > 20 /* the longest code */)         \
         RETURN(BZ_DATA_ERROR);                   \
      if (zvec <= gLimit[zn]) break;              \
      zn++;                                       \
      GET_BIT(label2, zj);                        \
      zvec = (zvec << 1) | zj;                    \
   };                                             \
   if (zvec - gBase[zn] < 0                       \
       || zvec - gBase[zn] >= BZ_HUFF_INDEX_LIMIT)  \
      RETURN(BZ_DATA_ERROR);                      \
   lval = gPerm[zvec - gBase[zn]];                \
   BZ_HUFF_VALIDATE(lval);                        \
   }                                              \
}


#ifdef BZ_OPT_FAST_IBWT
/* Adapted from AOCL's two-step inverse BWT. Keep the original cumulative
   frequencies and build a bounded character lookup once per block. */
static Bool buildFastIBWT(DState *s, Int32 nblock)
{
   bz_stream *strm = s->strm;
   Int32 i, uc;
   UInt32 shift = 0, chunk, lo, hi;
   if (s->ibwtTemp == NULL) {
      s->ibwtTemp = BZALLOC(s->blockSize100k * 100000 * sizeof(UInt32));
      /* The optional workspace must not make a valid stream fail. */
      if (s->ibwtTemp == NULL) return False;
   }
   for (i = 0; i <= 256; i++) s->cftabCopy[i] = s->cftab[i];
   for (i = 0; i < nblock; i++) {
      uc = (UChar)s->tt[i];
      s->ibwtTemp[s->cftabCopy[uc]++] = (UInt32)i << 8;
   }
   for (i = 0; i <= 256; i++) s->cftabCopy[i] = s->cftab[i];
   for (i = 0; i < nblock; i++) {
      uc = (UChar)s->tt[i];
      s->tt[s->cftabCopy[uc]++] |= s->ibwtTemp[i];
   }
   /* Power-of-two chunks avoid a division for every other output byte.
      A mixed chunk uses the full cumulative frequency table instead. */
   while ((((UInt32)nblock + ((1U << shift) - 1U)) >> shift) > 2048U)
      shift++;
   s->ibwtShift = shift;
   chunk = 1U << shift;
   uc = 0;
   for (i = 0; i < 2048; i++) {
      lo = (UInt32)i << shift;
      if (lo >= (UInt32)nblock) {
         s->ibwtChar[i] = 256;
         continue;
      }
      hi = lo + chunk - 1U;
      if (hi >= (UInt32)nblock) hi = (UInt32)nblock - 1U;
      while (lo >= (UInt32)s->cftab[uc + 1]) uc++;
      s->ibwtChar[i] = hi < (UInt32)s->cftab[uc + 1] ? (UInt16)uc : 256;
   }
   return True;
}
#endif


/*---------------------------------------------------*/
Int32 BZ2_decompress ( DState* s )
{
   UChar      uc;
   Int32      retVal;
   Int32      minLen, maxLen;
   bz_stream* strm = s->strm;
#ifdef BZ_OPT_FAST_HUFFMAN
   const UInt32 entryAvail = strm->avail_in;
#endif

   /* stuff that needs to be saved/restored */
   Int32  i;
   Int32  j;
   Int32  t;
   Int32  alphaSize;
   Int32  nGroups;
   Int32  nSelectors;
   Int32  EOB;
   Int32  groupNo;
   Int32  groupPos;
   Int32  nextSym;
   Int32  nblockMAX;
   Int32  nblock;
   Int32  es;
   Int32  N;
   Int32  curr;
   Int32  zt;
   Int32  zn; 
   Int32  zvec;
   Int32  zj;
   Int32  gSel;
   Int32  gMinlen;
   Int32* gLimit;
   Int32* gBase;
   Int32* gPerm;

   if (s->state == BZ_X_MAGIC_1) {
      /*initialise the save area*/
      s->save_i           = 0;
      s->save_j           = 0;
      s->save_t           = 0;
      s->save_alphaSize   = 0;
      s->save_nGroups     = 0;
      s->save_nSelectors  = 0;
      s->save_EOB         = 0;
      s->save_groupNo     = 0;
      s->save_groupPos    = 0;
      s->save_nextSym     = 0;
      s->save_nblockMAX   = 0;
      s->save_nblock      = 0;
      s->save_es          = 0;
      s->save_N           = 0;
      s->save_curr        = 0;
      s->save_zt          = 0;
      s->save_zn          = 0;
      s->save_zvec        = 0;
      s->save_zj          = 0;
      s->save_gSel        = 0;
      s->save_gMinlen     = 0;
      s->save_gLimit      = NULL;
      s->save_gBase       = NULL;
      s->save_gPerm       = NULL;
   }

   /*restore from the save area*/
   i           = s->save_i;
   j           = s->save_j;
   t           = s->save_t;
   alphaSize   = s->save_alphaSize;
   nGroups     = s->save_nGroups;
   nSelectors  = s->save_nSelectors;
   EOB         = s->save_EOB;
   groupNo     = s->save_groupNo;
   groupPos    = s->save_groupPos;
   nextSym     = s->save_nextSym;
   nblockMAX   = s->save_nblockMAX;
   nblock      = s->save_nblock;
   es          = s->save_es;
   N           = s->save_N;
   curr        = s->save_curr;
   zt          = s->save_zt;
   zn          = s->save_zn; 
   zvec        = s->save_zvec;
   zj          = s->save_zj;
   gSel        = s->save_gSel;
   gMinlen     = s->save_gMinlen;
   gLimit      = s->save_gLimit;
   gBase       = s->save_gBase;
   gPerm       = s->save_gPerm;

   retVal = BZ_OK;

   switch (s->state) {

      GET_UCHAR(BZ_X_MAGIC_1, uc);
      if (uc != BZ_HDR_B) RETURN(BZ_DATA_ERROR_MAGIC);

      GET_UCHAR(BZ_X_MAGIC_2, uc);
      if (uc != BZ_HDR_Z) RETURN(BZ_DATA_ERROR_MAGIC);

      GET_UCHAR(BZ_X_MAGIC_3, uc)
      if (uc != BZ_HDR_h) RETURN(BZ_DATA_ERROR_MAGIC);

      GET_BITS(BZ_X_MAGIC_4, s->blockSize100k, 8)
      if (s->blockSize100k < (BZ_HDR_0 + 1) || 
          s->blockSize100k > (BZ_HDR_0 + 9)) RETURN(BZ_DATA_ERROR_MAGIC);
      s->blockSize100k -= BZ_HDR_0;

      if (s->smallDecompress) {
         s->ll16 = BZALLOC( s->blockSize100k * 100000 * sizeof(UInt16) );
         s->ll4  = BZALLOC( 
                      ((1 + s->blockSize100k * 100000) >> 1) * sizeof(UChar) 
                   );
         if (s->ll16 == NULL || s->ll4 == NULL) RETURN(BZ_MEM_ERROR);
      } else {
         s->tt  = BZALLOC( s->blockSize100k * 100000 * sizeof(Int32) );
         if (s->tt == NULL) RETURN(BZ_MEM_ERROR);
      }

      GET_UCHAR(BZ_X_BLKHDR_1, uc);

      if (uc == 0x17) goto endhdr_2;
      if (uc != 0x31) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_BLKHDR_2, uc);
      if (uc != 0x41) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_BLKHDR_3, uc);
      if (uc != 0x59) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_BLKHDR_4, uc);
      if (uc != 0x26) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_BLKHDR_5, uc);
      if (uc != 0x53) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_BLKHDR_6, uc);
      if (uc != 0x59) RETURN(BZ_DATA_ERROR);

      s->currBlockNo++;
      if (s->verbosity >= 2)
         VPrintf1 ( "\n    [%d: huff+mtf ", s->currBlockNo );
 
      s->storedBlockCRC = 0;
      GET_UCHAR(BZ_X_BCRC_1, uc);
      s->storedBlockCRC = (s->storedBlockCRC << 8) | ((UInt32)uc);
      GET_UCHAR(BZ_X_BCRC_2, uc);
      s->storedBlockCRC = (s->storedBlockCRC << 8) | ((UInt32)uc);
      GET_UCHAR(BZ_X_BCRC_3, uc);
      s->storedBlockCRC = (s->storedBlockCRC << 8) | ((UInt32)uc);
      GET_UCHAR(BZ_X_BCRC_4, uc);
      s->storedBlockCRC = (s->storedBlockCRC << 8) | ((UInt32)uc);

      GET_BITS(BZ_X_RANDBIT, s->blockRandomised, 1);

      s->origPtr = 0;
      GET_UCHAR(BZ_X_ORIGPTR_1, uc);
      s->origPtr = (s->origPtr << 8) | ((Int32)uc);
      GET_UCHAR(BZ_X_ORIGPTR_2, uc);
      s->origPtr = (s->origPtr << 8) | ((Int32)uc);
      GET_UCHAR(BZ_X_ORIGPTR_3, uc);
      s->origPtr = (s->origPtr << 8) | ((Int32)uc);

      if (s->origPtr < 0)
         RETURN(BZ_DATA_ERROR);
      if (s->origPtr > 10 + 100000*s->blockSize100k) 
         RETURN(BZ_DATA_ERROR);

      /*--- Receive the mapping table ---*/
      for (i = 0; i < 16; i++) {
         GET_BIT(BZ_X_MAPPING_1, uc);
         if (uc == 1) 
            s->inUse16[i] = True; else 
            s->inUse16[i] = False;
      }

      for (i = 0; i < 256; i++) s->inUse[i] = False;

      for (i = 0; i < 16; i++)
         if (s->inUse16[i])
            for (j = 0; j < 16; j++) {
               GET_BIT(BZ_X_MAPPING_2, uc);
               if (uc == 1) s->inUse[i * 16 + j] = True;
            }
      makeMaps_d ( s );
      if (s->nInUse == 0) RETURN(BZ_DATA_ERROR);
      alphaSize = s->nInUse+2;

      /*--- Now the selectors ---*/
      GET_BITS(BZ_X_SELECTOR_1, nGroups, 3);
      if (nGroups < 2 || nGroups > BZ_N_GROUPS) RETURN(BZ_DATA_ERROR);
      GET_BITS(BZ_X_SELECTOR_2, nSelectors, 15);
      if (nSelectors < 1) RETURN(BZ_DATA_ERROR);
      for (i = 0; i < nSelectors; i++) {
         j = 0;
         while (True) {
            GET_BIT(BZ_X_SELECTOR_3, uc);
            if (uc == 0) break;
            j++;
            if (j >= nGroups) RETURN(BZ_DATA_ERROR);
         }
         /* Having more than BZ_MAX_SELECTORS doesn't make much sense
            since they will never be used, but some implementations might
            "round up" the number of selectors, so just ignore those. */
         if (i < BZ_MAX_SELECTORS)
           s->selectorMtf[i] = j;
      }
      if (nSelectors > BZ_MAX_SELECTORS)
        nSelectors = BZ_MAX_SELECTORS;

      /*--- Undo the MTF values for the selectors. ---*/
      {
         UChar pos[BZ_N_GROUPS], tmp, v;
         for (v = 0; v < nGroups; v++) pos[v] = v;
   
         for (i = 0; i < nSelectors; i++) {
            v = s->selectorMtf[i];
            tmp = pos[v];
            while (v > 0) { pos[v] = pos[v-1]; v--; }
            pos[0] = tmp;
            s->selector[i] = tmp;
         }
      }

      /*--- Now the coding tables ---*/
      for (t = 0; t < nGroups; t++) {
         GET_BITS(BZ_X_CODING_1, curr, 5);
         for (i = 0; i < alphaSize; i++) {
            while (True) {
               if (curr < 1 || curr > 20) RETURN(BZ_DATA_ERROR);
               GET_BIT(BZ_X_CODING_2, uc);
               if (uc == 0) break;
               GET_BIT(BZ_X_CODING_3, uc);
               if (uc == 0) curr++; else curr--;
            }
            s->len[t][i] = curr;
         }
      }

      /*--- Create the Huffman decoding tables ---*/
      for (t = 0; t < nGroups; t++) {
         minLen = 32;
         maxLen = 0;
         for (i = 0; i < alphaSize; i++) {
            if (s->len[t][i] > maxLen) maxLen = s->len[t][i];
            if (s->len[t][i] < minLen) minLen = s->len[t][i];
         }
#ifdef BZ_OPT_FAST_HUFFMAN
         if (!buildHuffDirect(s, t, alphaSize)) RETURN(BZ_DATA_ERROR);
#endif
         BZ2_hbCreateDecodeTables ( 
            &(s->limit[t][0]), 
            &(s->base[t][0]), 
            &(s->perm[t][0]), 
            &(s->len[t][0]),
            minLen, maxLen, alphaSize
         );
         s->minLens[t] = minLen;
      }

      /*--- Now the MTF values ---*/

      EOB      = s->nInUse+1;
      nblockMAX = 100000 * s->blockSize100k;
      groupNo  = -1;
      groupPos = 0;

      for (i = 0; i <= 255; i++) s->unzftab[i] = 0;

      /*-- MTF init --*/
#ifdef BZ_OPT_FAST_HUFFMAN
      /* Store actual byte values, not indices into seqToUnseq. */
      memcpy(s->mtfa, s->seqToUnseq, (size_t)s->nInUse);
#else
      {
         Int32 ii, jj, kk;
         kk = MTFA_SIZE-1;
         for (ii = 256 / MTFL_SIZE - 1; ii >= 0; ii--) {
            for (jj = MTFL_SIZE-1; jj >= 0; jj--) {
               s->mtfa[kk] = (UChar)(ii * MTFL_SIZE + jj);
               kk--;
            }
            s->mtfbase[ii] = kk + 1;
         }
      }
#endif
      /*-- end MTF init --*/

      nblock = 0;
      GET_MTF_VAL(BZ_X_MTF_1, BZ_X_MTF_2, nextSym);

      while (True) {

         if (nextSym == EOB) break;

         if (nextSym == BZ_RUNA || nextSym == BZ_RUNB) {

            es = -1;
            N = 1;
            do {
               /* Check that N doesn't get too big, so that es doesn't
                  go negative.  The maximum value that can be
                  RUNA/RUNB encoded is equal to the block size (post
                  the initial RLE), viz, 900k, so bounding N at 2
                  million should guard against overflow without
                  rejecting any legitimate inputs. */
               if (N >= 2*1024*1024) RETURN(BZ_DATA_ERROR);
               if (nextSym == BZ_RUNA) es = es + (0+1) * N; else
               if (nextSym == BZ_RUNB) es = es + (1+1) * N;
               N = N * 2;
               GET_MTF_VAL(BZ_X_MTF_3, BZ_X_MTF_4, nextSym);
            }
               while (nextSym == BZ_RUNA || nextSym == BZ_RUNB);

            es++;
#ifdef BZ_OPT_FAST_HUFFMAN
            /* Validate the entire run before updating frequencies or writing. */
            if (nblock < 0 || nblock > nblockMAX ||
                es <= 0 || es > nblockMAX - nblock)
               RETURN(BZ_DATA_ERROR);
            uc = s->mtfa[0];
#else
            uc = s->seqToUnseq[ s->mtfa[s->mtfbase[0]] ];
#endif
            s->unzftab[uc] += es;

            if (s->smallDecompress)
               while (es > 0) {
                  if (nblock >= nblockMAX) RETURN(BZ_DATA_ERROR);
                  s->ll16[nblock] = (UInt16)uc;
                  nblock++;
                  es--;
               }
            else
#ifdef BZ_OPT_FAST_HUFFMAN
            {
               /* Full groups only; never write past the decoded run. */
               while (es >= 16) {
                  s->tt[nblock + 0] = (UInt32)uc;
                  s->tt[nblock + 1] = (UInt32)uc;
                  s->tt[nblock + 2] = (UInt32)uc;
                  s->tt[nblock + 3] = (UInt32)uc;
                  s->tt[nblock + 4] = (UInt32)uc;
                  s->tt[nblock + 5] = (UInt32)uc;
                  s->tt[nblock + 6] = (UInt32)uc;
                  s->tt[nblock + 7] = (UInt32)uc;
                  s->tt[nblock + 8] = (UInt32)uc;
                  s->tt[nblock + 9] = (UInt32)uc;
                  s->tt[nblock + 10] = (UInt32)uc;
                  s->tt[nblock + 11] = (UInt32)uc;
                  s->tt[nblock + 12] = (UInt32)uc;
                  s->tt[nblock + 13] = (UInt32)uc;
                  s->tt[nblock + 14] = (UInt32)uc;
                  s->tt[nblock + 15] = (UInt32)uc;
                  nblock += 16;
                  es -= 16;
               }
               while (es > 0) {
                  s->tt[nblock++] = (UInt32)uc;
                  es--;
               }
            }
#else
               while (es > 0) {
                  if (nblock >= nblockMAX) RETURN(BZ_DATA_ERROR);
                  s->tt[nblock] = (UInt32)uc;
                  nblock++;
                  es--;
               };
#endif

            continue;

         } else {

            if (nblock >= nblockMAX) RETURN(BZ_DATA_ERROR);

            /*-- uc = MTF ( nextSym-1 ) --*/
#ifdef BZ_OPT_FAST_HUFFMAN
            {
               UInt32 nn = (UInt32)(nextSym - 1);
               if (nn >= (UInt32)s->nInUse) RETURN(BZ_DATA_ERROR);
               uc = s->mtfa[nn];
               memmove(s->mtfa + 1, s->mtfa, nn);
               s->mtfa[0] = uc;
            }
#else
            {
               Int32 ii, jj, kk, pp, lno, off;
               UInt32 nn;
               nn = (UInt32)(nextSym - 1);

               if (nn < MTFL_SIZE) {
                  /* avoid general-case expense */
                  pp = s->mtfbase[0];
                  uc = s->mtfa[pp+nn];
                  while (nn > 3) {
                     Int32 z = pp+nn;
                     s->mtfa[(z)  ] = s->mtfa[(z)-1];
                     s->mtfa[(z)-1] = s->mtfa[(z)-2];
                     s->mtfa[(z)-2] = s->mtfa[(z)-3];
                     s->mtfa[(z)-3] = s->mtfa[(z)-4];
                     nn -= 4;
                  }
                  while (nn > 0) { 
                     s->mtfa[(pp+nn)] = s->mtfa[(pp+nn)-1]; nn--; 
                  };
                  s->mtfa[pp] = uc;
               } else { 
                  /* general case */
                  lno = nn / MTFL_SIZE;
                  off = nn % MTFL_SIZE;
                  pp = s->mtfbase[lno] + off;
                  uc = s->mtfa[pp];
                  while (pp > s->mtfbase[lno]) { 
                     s->mtfa[pp] = s->mtfa[pp-1]; pp--; 
                  };
                  s->mtfbase[lno]++;
                  while (lno > 0) {
                     s->mtfbase[lno]--;
                     s->mtfa[s->mtfbase[lno]] 
                        = s->mtfa[s->mtfbase[lno-1] + MTFL_SIZE - 1];
                     lno--;
                  }
                  s->mtfbase[0]--;
                  s->mtfa[s->mtfbase[0]] = uc;
                  if (s->mtfbase[0] == 0) {
                     kk = MTFA_SIZE-1;
                     for (ii = 256 / MTFL_SIZE-1; ii >= 0; ii--) {
                        for (jj = MTFL_SIZE-1; jj >= 0; jj--) {
                           s->mtfa[kk] = s->mtfa[s->mtfbase[ii] + jj];
                           kk--;
                        }
                        s->mtfbase[ii] = kk + 1;
                     }
                  }
               }
            }
#endif
            /*-- end uc = MTF ( nextSym-1 ) --*/

#ifndef BZ_OPT_FAST_HUFFMAN
            uc = s->seqToUnseq[uc];
#endif
            s->unzftab[uc]++;
            if (s->smallDecompress)
               s->ll16[nblock] = (UInt16)uc; else
               s->tt[nblock]   = (UInt32)uc;
            nblock++;

            GET_MTF_VAL(BZ_X_MTF_5, BZ_X_MTF_6, nextSym);
            continue;
         }
      }

      /* Now we know what nblock is, we can do a better sanity
         check on s->origPtr.
      */
      if (s->origPtr < 0 || s->origPtr >= nblock)
         RETURN(BZ_DATA_ERROR);

      /*-- Set up cftab to facilitate generation of T^(-1) --*/
      /* Check: unzftab entries in range. */
      for (i = 0; i <= 255; i++) {
         if (s->unzftab[i] < 0 || s->unzftab[i] > nblock)
            RETURN(BZ_DATA_ERROR);
      }
      /* Actually generate cftab. */
      s->cftab[0] = 0;
      for (i = 1; i <= 256; i++) s->cftab[i] = s->unzftab[i-1];
      for (i = 1; i <= 256; i++) s->cftab[i] += s->cftab[i-1];
      /* Check: cftab entries in range. */
      for (i = 0; i <= 256; i++) {
         if (s->cftab[i] < 0 || s->cftab[i] > nblock) {
            /* s->cftab[i] can legitimately be == nblock */
            RETURN(BZ_DATA_ERROR);
         }
      }
#ifdef BZ_OPT_FAST_IBWT
      if (s->cftab[256] != nblock) RETURN(BZ_DATA_ERROR);
#endif
      /* Check: cftab entries non-descending. */
      for (i = 1; i <= 256; i++) {
         if (s->cftab[i-1] > s->cftab[i]) {
            RETURN(BZ_DATA_ERROR);
         }
      }

      s->state_out_len = 0;
      s->state_out_ch  = 0;
      BZ_INITIALISE_CRC ( s->calculatedBlockCRC );
#ifdef BZ_OPT_FAST_IBWT
      s->fastIBWT = False;
#endif
      s->state = BZ_X_OUTPUT;
      if (s->verbosity >= 2) VPrintf0 ( "rt+rld" );

      if (s->smallDecompress) {

         /*-- Make a copy of cftab, used in generation of T --*/
         for (i = 0; i <= 256; i++) s->cftabCopy[i] = s->cftab[i];

         /*-- compute the T vector --*/
         for (i = 0; i < nblock; i++) {
            uc = (UChar)(s->ll16[i]);
            SET_LL(i, s->cftabCopy[uc]);
            s->cftabCopy[uc]++;
         }

         /*-- Compute T^(-1) by pointer reversal on T --*/
         i = s->origPtr;
         j = GET_LL(i);
         do {
            Int32 tmp = GET_LL(j);
            SET_LL(j, i);
            i = j;
            j = tmp;
         }
            while (i != s->origPtr);

         s->tPos = s->origPtr;
         s->nblock_used = 0;
         if (s->blockRandomised) {
            BZ_RAND_INIT_MASK;
            BZ_GET_SMALL(s->k0); s->nblock_used++;
            BZ_RAND_UPD_MASK; s->k0 ^= BZ_RAND_MASK; 
         } else {
            BZ_GET_SMALL(s->k0); s->nblock_used++;
         }

      } else {

#ifdef BZ_OPT_FAST_IBWT
         if (!s->blockRandomised && nblock >= 299981 &&
             buildFastIBWT(s, nblock)) {
            s->fastIBWT = True;
            /* The first byte is F[origPtr]. Subsequent bytes alternate
               L[T^-2(origPtr)], F[T^-2(origPtr)], and so on. */
            s->k0 = BZ2_indexIntoF(s->origPtr, s->cftab);
            s->tPos = s->tt[s->origPtr] >> 8;
            s->nblock_used = 1;
         } else
#endif
         {
         /*-- compute the T^(-1) vector --*/
         for (i = 0; i < nblock; i++) {
            uc = (UChar)(s->tt[i] & 0xff);
            s->tt[s->cftab[uc]] |= (i << 8);
            s->cftab[uc]++;
         }

         s->tPos = s->tt[s->origPtr] >> 8;
         s->nblock_used = 0;
         if (s->blockRandomised) {
            BZ_RAND_INIT_MASK;
            BZ_GET_FAST(s->k0); s->nblock_used++;
            BZ_RAND_UPD_MASK; s->k0 ^= BZ_RAND_MASK; 
         } else {
            BZ_GET_FAST(s->k0); s->nblock_used++;
         }
         }

      }

      RETURN(BZ_OK);



    endhdr_2:

      GET_UCHAR(BZ_X_ENDHDR_2, uc);
      if (uc != 0x72) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_ENDHDR_3, uc);
      if (uc != 0x45) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_ENDHDR_4, uc);
      if (uc != 0x38) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_ENDHDR_5, uc);
      if (uc != 0x50) RETURN(BZ_DATA_ERROR);
      GET_UCHAR(BZ_X_ENDHDR_6, uc);
      if (uc != 0x90) RETURN(BZ_DATA_ERROR);

      s->storedCombinedCRC = 0;
      GET_UCHAR(BZ_X_CCRC_1, uc);
      s->storedCombinedCRC = (s->storedCombinedCRC << 8) | ((UInt32)uc);
      GET_UCHAR(BZ_X_CCRC_2, uc);
      s->storedCombinedCRC = (s->storedCombinedCRC << 8) | ((UInt32)uc);
      GET_UCHAR(BZ_X_CCRC_3, uc);
      s->storedCombinedCRC = (s->storedCombinedCRC << 8) | ((UInt32)uc);
      GET_UCHAR(BZ_X_CCRC_4, uc);
      s->storedCombinedCRC = (s->storedCombinedCRC << 8) | ((UInt32)uc);

      s->state = BZ_X_IDLE;
      RETURN(BZ_STREAM_END);

      default: AssertH ( False, 4001 );
   }

   AssertH ( False, 4002 );

   save_state_and_return:

#ifdef BZ_OPT_FAST_HUFFMAN
   if (retVal != BZ_OK || s->state == BZ_X_OUTPUT)
      returnUnreadHuffBytes(s, entryAvail);
#endif

   s->save_i           = i;
   s->save_j           = j;
   s->save_t           = t;
   s->save_alphaSize   = alphaSize;
   s->save_nGroups     = nGroups;
   s->save_nSelectors  = nSelectors;
   s->save_EOB         = EOB;
   s->save_groupNo     = groupNo;
   s->save_groupPos    = groupPos;
   s->save_nextSym     = nextSym;
   s->save_nblockMAX   = nblockMAX;
   s->save_nblock      = nblock;
   s->save_es          = es;
   s->save_N           = N;
   s->save_curr        = curr;
   s->save_zt          = zt;
   s->save_zn          = zn;
   s->save_zvec        = zvec;
   s->save_zj          = zj;
   s->save_gSel        = gSel;
   s->save_gMinlen     = gMinlen;
   s->save_gLimit      = gLimit;
   s->save_gBase       = gBase;
   s->save_gPerm       = gPerm;

   return retVal;   
}


/*-------------------------------------------------------------*/
/*--- end                                      decompress.c ---*/
/*-------------------------------------------------------------*/
