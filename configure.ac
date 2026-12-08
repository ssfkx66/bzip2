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
AM_CONDITIONAL([LINUX], [case "$host_os" in linux*) true;; *) false;; esac])
AC_CONFIG_FILES([Makefile bzip2.pc])
AC_OUTPUT
