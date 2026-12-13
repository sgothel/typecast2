prefix=@CMAKE_INSTALL_PREFIX@
exec_prefix=${prefix}
libdir=${exec_prefix}/lib@LIB_SUFFIX@
includedir=${prefix}/include/typecast2

Name: Typecast2
Description: C++ Library for OpenType Fonts
Version: @typecast2_VERSION_LONG@

Libs: -L${libdir} -ltypecast2
Cflags: -I${includedir}
