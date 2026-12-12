# The version of CMakeLists.txt is the same as the one of configure.ac, and
# the first lines of NEWS have it, as check-news of "make dist" requires
# (docs/plan/2026-12-08-00_dev-environment.md, D9 and S23). It needs no
# Python.
add_test(NAME version
  COMMAND ${CMAKE_COMMAND}
          -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
          -DVERSION=${PROJECT_VERSION}
          -P ${CMAKE_CURRENT_SOURCE_DIR}/check_version.cmake)

# Smoke tests of rcssserver and rcssclient, written in Python 3 with its
# standard library only (docs/plan/2026-12-08-00_dev-environment.md, D6 and
# D13 to D15). Each test uses its own ports (from its base port to the base
# port + 3, see smoke_test.py), so that the tests can run at the same time
# (ctest -j). The ports avoid the default ones (6000 to 6002) of a server
# that may be running.

find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_Interpreter_FOUND)
  message(STATUS "Python 3 is not found. The smoke tests are not added.")
  return()
endif()

set(SMOKE_TEST ${CMAKE_CURRENT_SOURCE_DIR}/smoke_test.py)

function(add_smoke_test name base_port)
  add_test(NAME smoke_${name}
    COMMAND ${Python3_EXECUTABLE} ${SMOKE_TEST} ${name}
            $<TARGET_FILE:RCSSServer> ${base_port} ${ARGN})
  set_tests_properties(smoke_${name} PROPERTIES TIMEOUT 60)
endfunction()

add_smoke_test(start_stop 16000)
add_smoke_test(tcp 16010)
add_smoke_test(websocket 16020)
add_smoke_test(monitor_commands 16040)
add_smoke_test(json_strings 16050)
add_smoke_test(home 16060)
if(ENABLE_RCSSCLIENT)
  add_smoke_test(rcssclient 16030 $<TARGET_FILE:RCSSClient>)
endif()
