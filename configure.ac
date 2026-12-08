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
AM_CONDITIONAL([LINUX], [case "$host_os" in linux*) true;; *) false;; esac])
AC_CONFIG_FILES([Makefile bzip2.pc])
AC_OUTPUT
