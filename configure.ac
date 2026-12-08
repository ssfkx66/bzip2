AC_PREREQ([2.69])
AC_INIT([bzip2], [1.0.8], [jseward@acm.org])
AC_CONFIG_SRCDIR([bzlib.h])
AC_CONFIG_MACRO_DIR([m4])
AM_INIT_AUTOMAKE([foreign subdir-objects])
AC_USE_SYSTEM_EXTENSIONS
AC_PROG_CC
AC_CANONICAL_HOST
AC_SYS_LARGEFILE
AC_PROG_LN_S
LT_INIT
AC_ARG_ENABLE([aocl],
  [AS_HELP_STRING([--disable-aocl], [disable all AOCL-derived optimizations])],
  [], [enable_aocl=yes])
AS_CASE([$enable_aocl], [yes|no], [],
  [AC_MSG_ERROR([--enable-aocl accepts only yes or no])])
AC_ARG_WITH([bulk-copy],
  [AS_HELP_STRING([--with-bulk-copy=bzip2|aocl|both],
    [select compression output copy implementation @<:@default=aocl@:>@])],
  [bz_bulk_copy=$withval], [bz_bulk_copy=])
AC_ARG_ENABLE([bulk-copy],
  [AS_HELP_STRING([--disable-bulk-copy], [legacy alias for --with-bulk-copy=bzip2])],
  [AS_CASE([$enableval], [yes], [bz_bulk_legacy=aocl],
    [no], [bz_bulk_legacy=bzip2],
    [AC_MSG_ERROR([--enable-bulk-copy accepts only yes or no])])],
  [bz_bulk_legacy=])
AS_IF([test "x$bz_bulk_copy" != x && test "x$bz_bulk_legacy" != x &&
       test "x$bz_bulk_copy" != "x$bz_bulk_legacy"],
  [AC_MSG_ERROR([conflicting bulk-copy options])])
AS_IF([test "x$bz_bulk_copy" = x], [bz_bulk_copy=${bz_bulk_legacy:-aocl}])
AS_CASE([$bz_bulk_copy], [bzip2|aocl|both], [],
  [AC_MSG_ERROR([--with-bulk-copy requires bzip2, aocl or both])])
AS_IF([test "x$enable_aocl" = xno], [bz_bulk_copy=bzip2])
AS_CASE([$bz_bulk_copy],
  [aocl|both], [AC_DEFINE([BZ_OPT_BULK_COPY], [1], [Enable bulk-copy optimization])])
AS_IF([test "x$bz_bulk_copy" = xboth],
  [AC_DEFINE([BZ_OPT_BULK_COPY_FALLBACK], [1], [Include original output-copy fallback])])
AC_MSG_NOTICE([bulk-copy implementation: $bz_bulk_copy])
AC_ARG_WITH([bwt],
  [AS_HELP_STRING([--with-bwt=bzip2|aocl|libsais|both],
    [select BWT block sorter @<:@default=aocl@:>@])],
  [bz_bwt=$withval], [bz_bwt=])
AC_ARG_ENABLE([fast-blocksort],
  [AS_HELP_STRING([--disable-fast-blocksort], [legacy alias for --with-bwt=bzip2])],
  [AS_CASE([$enableval], [yes], [bz_bwt_legacy=aocl],
    [no], [bz_bwt_legacy=bzip2],
    [AC_MSG_ERROR([--enable-fast-blocksort accepts only yes or no])])],
  [bz_bwt_legacy=])
AS_IF([test "x$bz_bwt" != x && test "x$bz_bwt_legacy" != x &&
       test "x$bz_bwt" != "x$bz_bwt_legacy"],
  [AC_MSG_ERROR([conflicting BWT options])])
AS_IF([test "x$bz_bwt" = x], [bz_bwt=${bz_bwt_legacy:-aocl}])
AS_CASE([$bz_bwt], [bzip2|aocl|libsais|both], [],
  [AC_MSG_ERROR([--with-bwt requires bzip2, aocl, libsais or both])])
AS_IF([test "x$enable_aocl" = xno], [bz_bwt=bzip2])
AS_IF([test "x$bz_bwt" = xaocl || test "x$bz_bwt" = xboth],
  [AC_CACHE_CHECK([for little-endian integer byte swaps], [bz_cv_bswap],
    [AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[#include <stdint.h>
#if !defined(__BYTE_ORDER__) || !defined(__ORDER_LITTLE_ENDIAN__) || __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error unsupported byte order
#endif]], [[uint64_t x = 1; uint32_t y = 1;
return __builtin_bswap64(x) == __builtin_bswap32(y);]])],
      [bz_cv_bswap=yes], [bz_cv_bswap=no])])
   AS_IF([test "x$bz_cv_bswap" = xyes],
     [AC_DEFINE([BZ_OPT_FAST_BLOCKSORT], [1], [Enable fast-blocksort optimization])],
     [AC_MSG_ERROR([AOCL blocksort requires little-endian byte swaps; use --with-bwt=bzip2])])])
AS_IF([test "x$bz_bwt" = xlibsais || test "x$bz_bwt" = xboth],
  [AC_DEFINE([BZ_OPT_LIBSAIS], [1], [Use AOCL circular SA-IS BWT])])
AS_IF([test "x$bz_bwt" = xboth],
  [AC_DEFINE([BZ_OPT_LIBSAIS_FALLBACK], [1], [Include traditional blocksort fallback])])
AM_CONDITIONAL([LIBSAIS_BWT], [test "x$bz_bwt" = xlibsais || test "x$bz_bwt" = xboth])
AM_CONDITIONAL([TRADITIONAL_BWT], [test "x$bz_bwt" != xlibsais])
AC_MSG_NOTICE([BWT implementation: $bz_bwt])
AC_ARG_WITH([huffman-iterations],
  [AS_HELP_STRING([--with-huffman-iterations=1|2|3|4],
    [Huffman refinement iterations for libsais blocks @<:@default=4@:>@])],
  [bz_huff_iters=$withval], [bz_huff_iters=4])
AS_CASE([$bz_huff_iters], [1|2|3|4], [],
  [AC_MSG_ERROR([--with-huffman-iterations requires 1, 2, 3 or 4])])
AS_IF([test "x$bz_bwt" = xlibsais || test "x$bz_bwt" = xboth],
  [AC_DEFINE_UNQUOTED([BZ_SAIS_HUFFMAN_ITERATIONS], [$bz_huff_iters],
    [Huffman refinement iterations for libsais blocks])],
  [AS_IF([test "x$bz_huff_iters" != x4],
    [AC_MSG_ERROR([non-default Huffman iterations require libsais or both])])])
AC_MSG_NOTICE([Huffman iterations for libsais: $bz_huff_iters; traditional: 4])
AC_ARG_ENABLE([huffman-decoder],
  [AS_HELP_STRING([--disable-huffman-decoder],
    [disable fast Huffman decoding @<:@default=enabled@:>@])],
  [], [enable_huffman_decoder=yes])
AS_CASE([$enable_huffman_decoder], [yes|no], [],
  [AC_MSG_ERROR([--enable-huffman-decoder accepts only yes or no])])
AS_IF([test "x$enable_aocl" = xno], [enable_huffman_decoder=no])
AS_IF([test "x$enable_huffman_decoder" = xyes],
  [AC_DEFINE([BZ_OPT_FAST_HUFFMAN], [1], [Enable direct Huffman lookup])])
AC_MSG_NOTICE([fast Huffman decoder: $enable_huffman_decoder])
AC_ARG_ENABLE([fast-ibwt],
  [AS_HELP_STRING([--disable-fast-ibwt],
    [disable two-step inverse BWT for large FAST blocks @<:@default=enabled@:>@])],
  [], [enable_fast_ibwt=yes])
AS_CASE([$enable_fast_ibwt], [yes|no], [],
  [AC_MSG_ERROR([--enable-fast-ibwt accepts only yes or no])])
AS_IF([test "x$enable_aocl" = xno], [enable_fast_ibwt=no])
AS_IF([test "x$enable_fast_ibwt" = xyes],
  [AC_DEFINE([BZ_OPT_FAST_IBWT], [1], [Enable two-step inverse BWT])])
AC_MSG_NOTICE([fast inverse BWT: $enable_fast_ibwt])
AC_ARG_ENABLE([fast-rle],
  [AS_HELP_STRING([--disable-fast-rle],
    [disable batched FAST RLE output @<:@default=enabled@:>@])],
  [], [enable_fast_rle=yes])
AS_CASE([$enable_fast_rle], [yes|no], [],
  [AC_MSG_ERROR([--enable-fast-rle accepts only yes or no])])
AS_IF([test "x$enable_aocl" = xno], [enable_fast_rle=no])
AS_IF([test "x$enable_fast_rle" = xyes],
  [AC_DEFINE([BZ_OPT_FAST_RLE], [1], [Enable batched FAST RLE output])])
AC_MSG_NOTICE([fast RLE output: $enable_fast_rle])
AC_ARG_ENABLE([batch-input],
  [AS_HELP_STRING([--disable-batch-input],
    [disable batched compression input accounting @<:@default=enabled@:>@])],
  [], [enable_batch_input=yes])
AS_CASE([$enable_batch_input], [yes|no], [],
  [AC_MSG_ERROR([--enable-batch-input accepts only yes or no])])
AS_IF([test "x$enable_aocl" = xno], [enable_batch_input=no])
AS_IF([test "x$enable_batch_input" = xyes],
  [AC_DEFINE([BZ_OPT_BATCH_INPUT], [1], [Enable batched input accounting])])
AC_MSG_NOTICE([batch input accounting: $enable_batch_input])
dnl Apple CRC folding is independent of the AOCL master switch.
AC_ARG_ENABLE([apple-crc32],
  [AS_HELP_STRING([--enable-apple-crc32@<:@=auto|yes|no@:>@],
    [batch decompression CRC with x86-64 PCLMUL/SSSE3 dispatch @<:@default=auto@:>@])],
  [], [enable_apple_crc32=auto])
AS_CASE([$enable_apple_crc32], [auto|yes|no], [],
  [AC_MSG_ERROR([--enable-apple-crc32 accepts auto, yes or no])])
bz_apple_crc32=no
AS_IF([test "x$enable_apple_crc32" != xno], [
  AS_CASE([$host_cpu:$host_os], [x86_64:linux*], [
    AC_CACHE_CHECK([for x86-64 CPU feature builtins], [bz_cv_crc_cpu], [
      AC_LINK_IFELSE([AC_LANG_PROGRAM([[#if !defined(__x86_64__) || !defined(__ELF__) || !defined(__LP64__)
#error requires x86-64 ELF LP64
#endif]], [[return !(__builtin_cpu_supports("pclmul") &&
                           __builtin_cpu_supports("ssse3"));]])],
        [bz_cv_crc_cpu=yes], [bz_cv_crc_cpu=no])])
    AS_IF([test "x$bz_cv_crc_cpu" = xyes], [bz_apple_crc32=yes])])
])
AS_IF([test "x$enable_apple_crc32" = xyes && test "x$bz_apple_crc32" != xyes],
  [AC_MSG_ERROR([Apple CRC32 requires x86-64 Linux ELF LP64 and CPU feature builtins])])
AS_IF([test "x$bz_apple_crc32" = xyes],
  [AC_DEFINE([BZ_OPT_APPLE_CRC32], [1], [Batch output CRC with Apple vector folding])])
AM_CONDITIONAL([APPLE_CRC32], [test "x$bz_apple_crc32" = xyes])
AM_PROG_AS
AC_MSG_NOTICE([Apple CRC32: $bz_apple_crc32])
AM_CONDITIONAL([LINUX], [case "$host_os" in linux*) true;; *) false;; esac])
AC_CONFIG_FILES([Makefile bzip2.pc])
AC_OUTPUT
