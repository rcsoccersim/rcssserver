#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.69])
LT_PREREQ([2.2])
AC_INIT([RCSSServer],[19.0.0],[https://github.com/rcsoccersim/],[rcssserver])

#AM_INIT_AUTOMAKE([gnu 1.7.2 check-news dist-bzip2 dist-zip])
AM_INIT_AUTOMAKE([gnu 1.7.2 check-news foreign])
AC_CONFIG_SRCDIR([config.h.in])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIR([m4])

##################################################
# Checks for programs.
##################################################

AC_PROG_CXX
AC_PROG_AWK
AC_PROG_CC
AC_PROG_CPP
AC_PROG_INSTALL
AC_PROG_LN_S
AC_PROG_MAKE_SET

##################################################
# Checks for libraries.
##################################################
AC_CHECK_LIB([m], [cos])
AX_CHECK_ZLIB([],
              [AC_MSG_NOTICE(Zlib not found.)])

##################################################
# check flex
##################################################

AC_SUBST([FLEX])
AC_SUBST([FLEXFLAGS])
AC_SUBST([AM_FLEXFLAGS])
#AC_ARG_WITH([flex],
#            [  --with-flex=FLEX_PATH   set the flex path. it is possible to specify a
#                          certain flex to generate lexer sources.])
#if test x$with_flex != x && test -x "$with_flex" ; then
#  FLEX="$with_flex"
AC_ARG_VAR(FLEX, [name and location of the fast lexical analyser generator.
If it is not set, configure looks for flex in your PATH])
if test -z "$FLEX" ; then
#  AC_CHECK_PROG([FLEX],[flex],flex)
  AX_PROG_FLEX([FLEX="$LEX"],[FLEX=""])
fi
AM_FLEXFLAGS="-olex.yy.c"

if test -z "$FLEX" ; then
  AC_MSG_ERROR([
    \`flex' is missing on your system.  Please install it first.]);
fi

##################################################
# check bison
##################################################

#AC_PROG_YACC
AX_PROG_BISON([],
              [AC_MSG_ERROR([
     \`bison' is missing on your system.  Please install it first.]);])

##################################################
# libtool settings
##################################################

AC_ENABLE_SHARED
AC_DISABLE_STATIC
#LT_INIT([shared disable-static])
#LT_LANG([C++])
AC_PROG_LIBTOOL
#AC_ENABLE_SHARED
#AC_DISABLE_STATIC
AC_SUBST(LIBTOOL_DEPS)
##LIBS="$LIBS $lt_cv_dlopen_libs"

#AC_ARG_VAR(SED, [name and location of sed executable.  If it is not
#set, configure looks for sed in your PATH])
#
#grep "SED=" ./libtool >& /dev/null
#if test "$?" -ne 0; then
#    if test -z "$SED" ; then
#      AC_PATH_PROG(SED, sed)
#    fi
#    if test -z "$SED"; then
#        AC_MSG_ERROR([
#            sed cannot be found on your system.  Please install it in
#            your PATH, or specify it's location to configure.  e.g.
#            `./configure SED=/bin/sed`], 1)
#    fi
#    mv libtool libtool.tmp
#    ${AWK} -v SED="$SED" '/# libtool/ \
#    { if( done != "true" ) { print "SED=\"" SED "\""; done = "true"; } } \
#    { print; }' libtool.tmp > libtool
#    chmod +x libtool
#fi
#
#echo `pwd`
#mv libtool libtool.tmp
#${AWK} -v EGREP="${EGREP}" '/# libtool/ \
#{ if( done != "true" ) { print "EGREP=\"" EGREP "\""; done = "true"; } } \
#{ print; }' libtool.tmp > libtool
#chmod +x libtool
#rm -f libtool.tmp

##################################################
# check C++
##################################################

# C++20 (docs/plan/2026-12-11-00_cxx20-byte-order.md, D1 and S4), in ISO
# C++20 (-std=c++20, noext), as CMAKE_CXX_STANDARD and CMAKE_CXX_EXTENSIONS
# of CMakeLists.txt (docs/plan/2026-12-12-01_cmake-cxx-extensions.md, D1)
AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])

##################################################
# check boost
##################################################

# 1.70 for boost::asio::io_context (1.66) and Boost.Beast's tcp_stream (1.70).
# Only the headers are used. Boost.System has been header-only since 1.69, and
# 1.89 removed its stub library, so it is not checked as a library
# (docs/plan/2026-12-08-00_dev-environment.md, S5).
AX_BOOST_BASE([1.70.0])
CPPFLAGS="$CPPFLAGS $BOOST_CPPFLAGS"
LDFLAGS="$LDFLAGS $BOOST_LDFLAGS"

# boost::asio uses pthread functions
AC_SEARCH_LIBS([pthread_create], [pthread], [],
               [AC_MSG_ERROR([pthread is required.])])

##################################################
# enable/disable rcssclient
##################################################

AC_SUBST(RCSSCLIENT)
AC_ARG_ENABLE(rcssclient,
[  --enable-rcssclient[=ARG] build rcssclient, a sample client [ARG=yes]],
if test -n $enableval; then
  if test $enableval = yes; then
    RCSSCLIENT=rcssclient$EXEEXT
    echo enabling rcssclient
  elif test $enableval = no; then
    RCSSCLIENT=
    echo disabling rcssclient
  fi
fi
, RCSSCLIENT=rcssclient$EXEEXT)

AC_ARG_VAR(RCSSCLIENT_LIBS, The libs rcssclient needs)

##################################################
# generated files
##################################################

AC_CONFIG_FILES([Makefile
                rcss/Makefile
                rcss/conf/Makefile
                rcss/gzip/Makefile
                rcss/clang/Makefile
                src/Makefile
                src/rcsoccersim],
                [test -f src/rcsoccersim && chmod +x src/rcsoccersim])
AC_OUTPUT
