add_subdirectory(conf)
add_subdirectory(gzip)
add_subdirectory(clang)

add_library(RCSSBase INTERFACE)
add_library(RCSS::Base ALIAS RCSSBase)

target_compile_definitions(RCSSBase
  INTERFACE
    HAVE_CONFIG_H
)

# The build directory first, so that its config.h is found before the one
# that ./configure of autotools may have written in the source directory
# (docs/plan/2026-12-09-00_cmake-include-order.md, D1).
target_include_directories(RCSSBase
  INTERFACE
    ${PROJECT_BINARY_DIR}
    ${PROJECT_SOURCE_DIR}
)

#set_property(TARGET RCSSBase PROPERTY
#  PUBLIC_HEADER
#    factory.hpp
#    parser.h
#)

#install(TARGETS RCSSBase
#    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/rcssbase
#)

install(FILES
  factory.hpp
  parser.h
  vector.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/rcss
)
