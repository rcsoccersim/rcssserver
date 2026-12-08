
bison_target(player_command_parser
    player_command_parser.ypp
    ${CMAKE_CURRENT_BINARY_DIR}/player_command_parser.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/player_command_parser.hpp
)
flex_target(player_command_tokenizer
    player_command_tok.lpp
    ${CMAKE_CURRENT_BINARY_DIR}/raw_player_command_tok.cpp
)
add_flex_bison_dependency(player_command_tokenizer player_command_parser)

add_custom_command(
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/player_command_tok.cpp"
  COMMAND ${CMAKE_COMMAND}
  ARGS
    "-DGENERATED_FILE_PATH=\"${CMAKE_CURRENT_BINARY_DIR}/raw_player_command_tok.cpp\""
    "-DCORRECT_HEADER_NAME=player_command_tok.h"
    "-DOUTPUT_FILE_PATH=\"${CMAKE_CURRENT_BINARY_DIR}/player_command_tok.cpp\""
    "-P" "${CMAKE_CURRENT_SOURCE_DIR}/fix_lexer_file.cmake"
  MAIN_DEPENDENCY "${CMAKE_CURRENT_BINARY_DIR}/raw_player_command_tok.cpp"
)

add_executable(RCSSServer
    audio.cpp
    bodysender.cpp
    coach.cpp
    csvsaver.cpp
    dispsender.cpp
    field.cpp
    fullstatesender.cpp
    heteroplayer.cpp
    initsender.cpp
    initsendercoach.cpp
    initsenderlogger.cpp
    initsendermonitor.cpp
    initsenderonlinecoach.cpp
    initsenderplayer.cpp
    landmarkreader.cpp
	leg.cpp
    logger.cpp
    main.cpp
    monitor.cpp
    pcombuilder.cpp
    pcomparser.cpp
    player.cpp
    playerparam.cpp
    object.cpp
    referee.cpp
    remoteclient.cpp
    resultsaver.cpp
    serializer.cpp
    serializercoachstdv1.cpp
    serializercoachstdv7.cpp
    serializercoachstdv8.cpp
    serializercoachstdv13.cpp
    serializercoachstdv14.cpp
	serializercommonstdv1.cpp
    serializercommonstdv7.cpp
    serializercommonstdv8.cpp
    serializercommonjson.cpp
    serializermonitor.cpp
    serializeronlinecoachstdv1.cpp
    serializeronlinecoachstdv6.cpp
    serializeronlinecoachstdv7.cpp
    serializeronlinecoachstdv8.cpp
    serializeronlinecoachstdv13.cpp
    serializeronlinecoachstdv14.cpp
    serializerplayerstdv1.cpp
    serializerplayerstdv5.cpp
    serializerplayerstdv7.cpp
    serializerplayerstdv8.cpp
    serializerplayerstdv13.cpp
    serializerplayerstdv14.cpp
	serializerplayerstdv18.cpp
    serverparam.cpp
    stadium.cpp
    stdoutsaver.cpp
    stdtimer.cpp
    synctimer.cpp
    team.cpp
    transport/closeonexec.cpp
    transport/datagrambuf.cpp
    transport/messagebuf.cpp
    transport/pendingconnections.cpp
    transport/tcpacceptor.cpp
    transport/tcpconnection.cpp
    transport/tcplisten.cpp
    transport/udpacceptor.cpp
    transport/udpconnection.cpp
    transport/wsacceptor.cpp
    transport/wsconnection.cpp
    transport/wsserver.cpp
    utility.cpp
    visualsendercoach.cpp
    visualsenderplayer.cpp
    weather.cpp
    xmlreader.cpp
    xpmholder.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/player_command_parser.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/player_command_tok.cpp
)

target_link_libraries(RCSSServer
  PRIVATE
    RCSS::CLangParser
    RCSS::ConfParser
    RCSS::GZ
    ZLIB::ZLIB
    Boost::boost
    Threads::Threads
	)

target_include_directories(RCSSServer
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(RCSSServer
  PUBLIC
    HAVE_CONFIG_H
)

target_compile_options(RCSSServer
  PRIVATE
    -W -Wall
)

set_target_properties(RCSSServer
  PROPERTIES
    RUNTIME_OUTPUT_NAME "rcssserver"
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)

# rcssclient, a sample client (ENABLE_RCSSCLIENT, the same as
# --enable-rcssclient of configure)
if(ENABLE_RCSSCLIENT)
  add_executable(RCSSClient
      client.cpp
      transport/datagrambuf.cpp
  )

  target_link_libraries(RCSSClient
    PRIVATE
      Boost::boost
      Threads::Threads
  )

  set_target_properties(RCSSClient
    PROPERTIES
      RUNTIME_OUTPUT_NAME "rcssclient"
      RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
  )

  install(TARGETS RCSSClient
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  )
endif()

set(prefix ${CMAKE_INSTALL_PREFIX})
set(exec_prefix ${CMAKE_INSTALL_PREFIX})
set(libdir ${CMAKE_INSTALL_FULL_LIBDIR})
configure_file(rcsoccersim.in rcsoccersim @ONLY)

install(TARGETS RCSSServer
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    COMPONENT Libraries
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/rcsoccersim DESTINATION ${CMAKE_INSTALL_BINDIR})
