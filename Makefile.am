ACLOCAL_AMFLAGS=-I m4

LIBTOOL_DEPS = @LIBTOOL_DEPS@
libtool:	$(LIBTOOL_DEPS)
	$(SHELL) ./config.status --recheck

SUBDIRS = \
	rcss \
	src \
	.

# The files of the CMake build are in the tarball too, so that it can be
# built with CMake (docs/plan/2026-12-08-00_dev-environment.md, S12), and so
# is docs/build.md, which README.md points to (D19).
EXTRA_DIST = \
	README.md \
	docs/build.md \
	CMakeLists.txt \
	config.h.cmake \
	cmake-helper.sh \
	cmake/Dist.cmake \
	cmake/DistCheck.cmake \
	cmake/Uninstall.cmake \
	test/CMakeLists.txt \
	test/check_version.cmake \
	test/smoke_test.py

CLEANFILES = \
	*~ \
	core \
	*.tar.gz \
	*.tmp

#DISTCLEANFILES =
