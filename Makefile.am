lib_LTLIBRARIES = libbz2.la
AM_CPPFLAGS = -D_FILE_OFFSET_BITS=64
libbz2_la_SOURCES = \
	huffman.c \
	crctable.c \
	randtable.c \
	compress.c \
	decompress.c \
	bzlib.c

if APPLE_CRC32
libbz2_la_SOURCES += crc32vec-x86_64.S
endif

if TRADITIONAL_BWT
libbz2_la_SOURCES += blocksort.c
endif
if LIBSAIS_BWT
libbz2_la_SOURCES += libsais.c libsais.h
endif

libbz2_la_LDFLAGS = \
	-version-info 1:8:0 \
	-no-undefined

include_HEADERS = bzlib.h

noinst_HEADERS = bzlib_private.h

bin_PROGRAMS = bzip2 bzip2recover

bzip2_SOURCES = bzip2.c
bzip2_LDADD = libbz2.la

bzip2recover_SOURCES = bzip2recover.c

bin_SCRIPTS = bzgrep bzmore bzdiff

man_MANS = bzip2.1 bzgrep.1 bzmore.1 bzdiff.1

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = bzip2.pc


install-exec-hook:
if LINUX
	$(MAKE) $(AM_MAKEFLAGS) install-legacy-soname
endif
	rm -f $(DESTDIR)$(bindir)/`echo "bunzip2" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzcat" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzegrep" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzfgrep" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzless" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzcmp" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	$(LN_S) `echo "bzip2" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'` $(DESTDIR)$(bindir)/`echo "bunzip2" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	$(LN_S) `echo "bzip2" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'` $(DESTDIR)$(bindir)/`echo "bzcat" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	$(LN_S) `echo "bzgrep" | sed 's,^.*/,,;$(transform)'` $(DESTDIR)$(bindir)/`echo "bzegrep" | sed 's,^.*/,,;$(transform)'`
	$(LN_S) `echo "bzgrep" | sed 's,^.*/,,;$(transform)'` $(DESTDIR)$(bindir)/`echo "bzfgrep" | sed 's,^.*/,,;$(transform)'`
	$(LN_S) `echo "bzmore" | sed 's,^.*/,,;$(transform)'` $(DESTDIR)$(bindir)/`echo "bzless" | sed 's,^.*/,,;$(transform)'`
	$(LN_S) `echo "bzdiff" | sed 's,^.*/,,;$(transform)'` $(DESTDIR)$(bindir)/`echo "bzcmp" | sed 's,^.*/,,;$(transform)'`

install-data-hook:
	echo ".so man1/`echo "bzip2" | sed 's,^.*/,,;$(transform)'`.1" >$(DESTDIR)$(mandir)/man1/`echo "bunzip2" | sed 's,^.*/,,;$(transform)'`.1
	echo ".so man1/`echo "bzip2" | sed 's,^.*/,,;$(transform)'`.1" >$(DESTDIR)$(mandir)/man1/`echo "bzcat" | sed 's,^.*/,,;$(transform)'`.1
	echo ".so man1/`echo "bzgrep" | sed 's,^.*/,,;$(transform)'`.1" >$(DESTDIR)$(mandir)/man1/`echo "bzegrep" | sed 's,^.*/,,;$(transform)'`.1
	echo ".so man1/`echo "bzgrep" | sed 's,^.*/,,;$(transform)'`.1" >$(DESTDIR)$(mandir)/man1/`echo "bzfgrep" | sed 's,^.*/,,;$(transform)'`.1
	echo ".so man1/`echo "bzmore" | sed 's,^.*/,,;$(transform)'`.1" >$(DESTDIR)$(mandir)/man1/`echo "bzless" | sed 's,^.*/,,;$(transform)'`.1
	echo ".so man1/`echo "bzdiff" | sed 's,^.*/,,;$(transform)'`.1" >$(DESTDIR)$(mandir)/man1/`echo "bzcmp" | sed 's,^.*/,,;$(transform)'`.1

uninstall-hook:
if LINUX
	$(MAKE) $(AM_MAKEFLAGS) uninstall-legacy-soname
endif
	rm -f $(DESTDIR)$(bindir)/`echo "bunzip2" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzcat" | sed 's,^.*/,,;$(transform);s/$$/$(EXEEXT)/'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzegrep" | sed 's,^.*/,,;$(transform)'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzfgrep" | sed 's,^.*/,,;$(transform)'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzless" | sed 's,^.*/,,;$(transform)'`
	rm -f $(DESTDIR)$(bindir)/`echo "bzcmp" | sed 's,^.*/,,;$(transform)'`
	rm -f $(DESTDIR)$(mandir)/man1/`echo "bunzip2" | sed 's,^.*/,,;$(transform)'`.1
	rm -f $(DESTDIR)$(mandir)/man1/`echo "bzcat" | sed 's,^.*/,,;$(transform)'`.1
	rm -f $(DESTDIR)$(mandir)/man1/`echo "bzegrep" | sed 's,^.*/,,;$(transform)'`.1
	rm -f $(DESTDIR)$(mandir)/man1/`echo "bzfgrep" | sed 's,^.*/,,;$(transform)'`.1
	rm -f $(DESTDIR)$(mandir)/man1/`echo "bzless" | sed 's,^.*/,,;$(transform)'`.1
	rm -f $(DESTDIR)$(mandir)/man1/`echo "bzcmp" | sed 's,^.*/,,;$(transform)'`.1

check-local: bzip2
	@cat $(srcdir)/words1
	./bzip2 -1  <$(srcdir)/sample1.ref >sample1.rb2
	./bzip2 -2  <$(srcdir)/sample2.ref >sample2.rb2
	./bzip2 -3  <$(srcdir)/sample3.ref >sample3.rb2
	./bzip2 -d  <$(srcdir)/sample1.bz2 >sample1.tst
	./bzip2 -d  <$(srcdir)/sample2.bz2 >sample2.tst
	./bzip2 -ds <$(srcdir)/sample3.bz2 >sample3.tst
if LIBSAIS_BWT
	./bzip2 -d <sample1.rb2 >sample1.roundtrip
	./bzip2 -ds <sample2.rb2 >sample2.roundtrip
	./bzip2 -d <sample3.rb2 >sample3.roundtrip
	cmp sample1.roundtrip $(srcdir)/sample1.ref
	cmp sample2.roundtrip $(srcdir)/sample2.ref
	cmp sample3.roundtrip $(srcdir)/sample3.ref
else
	cmp $(srcdir)/sample1.bz2 sample1.rb2
	cmp $(srcdir)/sample2.bz2 sample2.rb2
	cmp $(srcdir)/sample3.bz2 sample3.rb2
endif
	cmp sample1.tst $(srcdir)/sample1.ref
	cmp sample2.tst $(srcdir)/sample2.ref
	cmp sample3.tst $(srcdir)/sample3.ref
	@cat $(srcdir)/words3

EXTRA_DIST = \
	APPLE-CRC32-NOTICE.txt \
	LIBSAIS-LICENSE.txt LICENSE CHANGES AOCL-LICENSE.txt AOCL-NOTICE.txt Makefile-libbz2_so README.COMPILATION.PROBLEMS autogen.sh \
	$(bin_SCRIPTS) \
	$(man_MANS) \
	README.autotools \
	README.XML.STUFF \
	bz-common.xsl \
	bz-fo.xsl \
	bz-html.xsl \
	bzip.css \
	bzip2.1.preformatted \
	bzip2.pc.in \
	bzip2.txt \
	dlltest.c \
	dlltest.dsp \
	entities.xml \
	format.pl \
	libbz2.def \
	libbz2.dsp \
	makefile.msc \
	manual.html \
	manual.pdf \
	manual.ps \
	manual.xml \
	mk251.c \
	sample1.bz2 \
	sample1.ref \
	sample2.bz2 \
	sample2.ref \
	sample3.bz2 \
	sample3.ref \
	spewG.c \
	unzcrash.c \
	words0 \
	words1 \
	words2 \
	words3 \
	xmlproc.sh

CLEANFILES = sample1.roundtrip sample2.roundtrip sample3.roundtrip sample1.rb2 sample2.rb2 sample3.rb2 sample1.tst sample2.tst sample3.tst

# Keep all original ELF exports, including historical private symbols.
# The compatibility alias is needed only for shared Linux builds.
if LINUX
.PHONY: install-legacy-soname uninstall-legacy-soname
install-legacy-soname:
	@if test -f "$(DESTDIR)$(libdir)/libbz2.so.1"; then \
	  cd "$(DESTDIR)$(libdir)" && rm -f libbz2.so.1.0 && $(LN_S) libbz2.so.1 libbz2.so.1.0; \
	fi
uninstall-legacy-soname:
	rm -f "$(DESTDIR)$(libdir)/libbz2.so.1.0"
endif

# Licensing and project acknowledgements.
# Original third-party notices are retained.
licensedir = $(datadir)/licenses/bzip2

dist_license_DATA = \
        LICENSE \
        AUTHORS \
        AI-GENERATED-NOTICE.txt \
        THIRD-PARTY-NOTICES.txt \
        AOCL-LICENSE.txt \
        AOCL-NOTICE.txt \
        AMD-LIBSAIS-NOTICE.txt \
        LIBSAIS-LICENSE.txt \
        APPLE-CRC32-NOTICE.txt \
        AUTOTOOLS-NOTICE.txt

licensetextdir = $(licensedir)/LICENSES

dist_licensetext_DATA = \
        LICENSES/bzip2-1.0.6.txt \
        LICENSES/Apache-2.0.txt \
        LICENSES/BSD-3-Clause.txt \
        LICENSES/CC0-1.0.txt \
        LICENSES/0BSD.txt \
        LICENSES/WTFNMFPL.txt
