// -*-c++-*-

/***************************************************************************
                             initsenderlogger.cpp
               Classes for writing init messages for logger
                             -------------------
    begin                : 2008-02-16
    copyright            : (C) 2008 by The RoboCup Soccer Simulator
                           Maintenance Group.
    email                : sserver-admin@lists.sourceforge.net
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU LGPL as published by the Free Software  *
 *   Foundation; either version 3 of the License, or (at your option) any  *
 *   later version.                                                        *
 *                                                                         *
 ***************************************************************************/

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "initsenderlogger.h"

#include "serializermonitor.h"

#include "types.h"
#include "stadium.h"
#include "team.h"
#include "serverparam.h"
#include "playerparam.h"
#include "heteroplayer.h"
#include "byteorder.h"
#include "utility.h"

#include <iomanip>

namespace rcss {

/*
//===================================================================
//
//  CLASS: InitSenderLogger
//
//===================================================================
*/

InitSenderLogger::FactoryHolder &
InitSenderLogger::factory()
{
    static FactoryHolder rval;
    return rval;
}


InitSenderLogger::InitSenderLogger( const Params & params,
                                    const std::shared_ptr< InitSenderCommon > common )
    : InitSender( params.M_transport, common ),
      M_serializer( params.M_serializer ),
      M_self( params.M_self ),
      M_stadium( params.M_stadium )
{

}

InitSenderLogger::~InitSenderLogger()
{

}

/*
//===================================================================
//
//  CLASS: InitSenderLoggerV1
//
//===================================================================
*/

InitSenderLoggerV1::InitSenderLoggerV1( const Params & params )
    : InitSenderLogger( params,
                        std::shared_ptr< InitSenderCommon >
                        ( new InitSenderCommonV1( params.M_transport,
                                                  params.M_serializer,
                                                  params.M_stadium,
                                                  1 ) ) )
{

}

InitSenderLoggerV1::InitSenderLoggerV1( const Params & params,
                                        const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLogger( params, common )
{

}

InitSenderLoggerV1::~InitSenderLoggerV1()
{

}

void
InitSenderLoggerV1::sendHeader()
{

}

void
InitSenderLoggerV1::sendTail()
{

}

void
InitSenderLoggerV1::sendServerParams()
{

}

void
InitSenderLoggerV1::sendPlayerParams()
{

}

void
InitSenderLoggerV1::sendPlayerTypes()
{

}

void
InitSenderLoggerV1::sendPlayMode()
{

}

void
InitSenderLoggerV1::sendTeam()
{

}


/*
//===================================================================
//
//  CLASS: InitSenderLoggerV2
//
//===================================================================
*/

InitSenderLoggerV2::InitSenderLoggerV2( const Params & params )
    : InitSenderLoggerV1( params,
                          std::shared_ptr< InitSenderCommon >
                          ( new InitSenderCommonV1( params.M_transport,
                                                    params.M_serializer,
                                                    params.M_stadium,
                                                    1 ) ) )
{

}

InitSenderLoggerV2::InitSenderLoggerV2( const Params & params,
                                        const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLoggerV1( params, common )
{

}

InitSenderLoggerV2::~InitSenderLoggerV2()
{

}

void
InitSenderLoggerV2::sendHeader()
{
    char header[5];
    header[0] = 'U';
    header[1] = 'L';
    header[2] = 'G';
    header[3] = static_cast< char >( 2 );

    transport().write( header, 4 );
}

void
InitSenderLoggerV2::sendServerParams()
{

}

void
InitSenderLoggerV2::sendPlayerParams()
{

}

void
InitSenderLoggerV2::sendPlayerTypes()
{

}

void
InitSenderLoggerV2::sendPlayMode()
{

}

void
InitSenderLoggerV2::sendTeam()
{

}

/*
//===================================================================
//
//  InitSenderLoggerV3
//
//===================================================================
*/

InitSenderLoggerV3::InitSenderLoggerV3( const Params & params )
    : InitSenderLoggerV2( params,
                          std::shared_ptr< InitSenderCommon >
                          ( new InitSenderCommonV1( params.M_transport,
                                                    params.M_serializer,
                                                    params.M_stadium,
                                                    1 ) ) )
{

}

InitSenderLoggerV3::InitSenderLoggerV3( const Params & params,
                                        const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLoggerV2( params, common )
{

}

InitSenderLoggerV3::~InitSenderLoggerV3()
{

}

void
InitSenderLoggerV3::sendHeader()
{
    char header[5];
    header[0] = 'U';
    header[1] = 'L';
    header[2] = 'G';
    header[3] = static_cast< char >( REC_VERSION_3 );

    transport().write( header, 4 );
}

void
InitSenderLoggerV3::sendServerParams()
{
    Int16 mode = rcss::host_to_net16( PARAM_MODE );
    server_params_t param = ServerParam::instance().convertToStruct();

    transport().write( reinterpret_cast< const char * >( &mode ),
                       sizeof( mode ) );
    transport().write( reinterpret_cast< const char * >( &param ),
                       sizeof( param ) );
}

void
InitSenderLoggerV3::sendPlayerParams()
{
    Int16 mode = rcss::host_to_net16( PPARAM_MODE );
    player_params_t param = PlayerParam::instance().convertToStruct();

    transport().write( reinterpret_cast< const char * >( &mode ),
                       sizeof( mode ) );
    transport().write( reinterpret_cast< const char * >( &param ),
                       sizeof( param ) );
}

void
InitSenderLoggerV3::sendPlayerTypes()
{
    Int16 mode = rcss::host_to_net16( PT_MODE );

    for ( int i = 0; i < PlayerParam::instance().playerTypes(); ++i )
    {
        const HeteroPlayer * p = stadium().playerType( i );
        if ( p )
        {
            player_type_t param = p->convertToStruct( i );
            transport().write( reinterpret_cast< const char * >( &mode ),
                               sizeof( mode ) );
            transport().write( reinterpret_cast< const char * >( &param ),
                               sizeof( param ) );
        }
    }
}


void
InitSenderLoggerV3::sendPlayMode()
{
    Int16 mode = rcss::host_to_net16( PM_MODE );
    char pm = static_cast< char >( stadium().playmode() );

    transport().write( reinterpret_cast< const char * >( &mode ),
                       sizeof( mode ) );
    transport().write( reinterpret_cast< const char * >( &pm ),
                       sizeof( char ) );
}

void
InitSenderLoggerV3::sendTeam()
{
    Int16 mode = rcss::host_to_net16( TEAM_MODE );
    team_t teams[2];

    std::strncpy( teams[0].name,
                  stadium().teamLeft().name().c_str(),
                  std::min( stadium().teamLeft().name().length() + 1, size_t( 16 ) ) );
    teams[0].score = rcss::host_to_net16( stadium().teamLeft().point() );

    std::strncpy( teams[1].name,
                  stadium().teamRight().name().c_str(),
                  std::min( stadium().teamRight().name().length() + 1, size_t( 16 ) ) );
    teams[1].score = rcss::host_to_net16( stadium().teamRight().point() );

    transport().write( reinterpret_cast< const char * >( &mode ),
                       sizeof( mode ) );
    transport().write( reinterpret_cast< const char * >( teams ),
                       sizeof( team_t ) * 2 );
}


/*
//===================================================================
//
//  InitSenderLoggerV4
//
//===================================================================
*/

InitSenderLoggerV4::InitSenderLoggerV4( const Params & params )
    : InitSenderLoggerV3( params,
                          std::shared_ptr< InitSenderCommon >
                          ( new InitSenderCommonV8( params.M_transport,
                                                    params.M_serializer,
                                                    params.M_stadium,
                                                    999,  // accept all parameters
                                                    true ) ) ) // new line
{
    // The version of the common sender has to be "8".
    // The client version is set to "999" in order to send all parameters.
}

InitSenderLoggerV4::InitSenderLoggerV4( const Params & params,
                                        const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLoggerV3( params, common )
{

}

InitSenderLoggerV4::~InitSenderLoggerV4()
{

}

void
InitSenderLoggerV4::sendHeader()
{
    transport() << "ULG4" << std::endl;
}


void
InitSenderLoggerV4::sendTail()
{
    // write the game result
    sendTeam();
}


void
InitSenderLoggerV4::sendServerParams()
{
    commonSender().sendServerParams();
}

void
InitSenderLoggerV4::sendPlayerParams()
{
    commonSender().sendPlayerParams();
}

void
InitSenderLoggerV4::sendPlayerTypes()
{
    commonSender().sendPlayerTypes();
}


void
InitSenderLoggerV4::sendPlayMode()
{
    serializer().serializePlayMode( transport(),
                                    stadium().time(), stadium().stoppageTime(),
                                    stadium().playmode() );
    transport() << std::endl;
}

void
InitSenderLoggerV4::sendTeam()
{
    serializer().serializeTeam( transport(),
                                stadium().time(), stadium().stoppageTime(),
                                stadium().teamLeft(),
                                stadium().teamRight() );
    transport() << std::endl;
}


/*
//===================================================================
//
//  InitSenderLoggerV5
//
//===================================================================
*/

InitSenderLoggerV5::InitSenderLoggerV5( const Params & params )
    : InitSenderLoggerV4( params,
                          std::shared_ptr< InitSenderCommon >
                          ( new InitSenderCommonV8( params.M_transport,
                                                    params.M_serializer,
                                                    params.M_stadium,
                                                    999,  // accept all parameters
                                                    true ) ) ) // new line
{
    // The version of the common sender has to be "8".
    // The client version is set to "999" in order to send all parameters.
}

InitSenderLoggerV5::InitSenderLoggerV5( const Params & params,
                                        const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLoggerV4( params, common )
{

}

InitSenderLoggerV5::~InitSenderLoggerV5()
{

}

void
InitSenderLoggerV5::sendHeader()
{
    transport() << "ULG5" << std::endl;
}


/*
//===================================================================
//
//  InitSenderLoggerV6
//
//===================================================================
*/

InitSenderLoggerV6::InitSenderLoggerV6( const Params & params )
    : InitSenderLoggerV5( params,
                          std::shared_ptr< InitSenderCommon >
                          ( new InitSenderCommonV8( params.M_transport,
                                                    params.M_serializer,
                                                    params.M_stadium,
                                                    999,  // accept all parameters
                                                    true ) ) ) // new line
{
    // The version of the common sender has to be "8".
    // The client version is set to "999" in order to send all parameters.
}

InitSenderLoggerV6::InitSenderLoggerV6( const Params & params,
                                        const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLoggerV5( params, common )
{

}

InitSenderLoggerV6::~InitSenderLoggerV6()
{

}

void
InitSenderLoggerV6::sendHeader()
{
    transport() << "ULG6" << std::endl;
}

/*
//===================================================================
//
//  InitSenderLoggerJSON
//
//===================================================================
*/

InitSenderLoggerJSON::InitSenderLoggerJSON( const Params & params )
    : InitSenderLogger( params,
                        std::shared_ptr< InitSenderCommon >( new InitSenderCommonJSON( params.M_transport,
                                                                                       params.M_serializer,
                                                                                       params.M_stadium,
                                                                                       999,  // accept all parameters
                                                                                       true ) ) ) // new line
{
    // The client version is set to "999" in order to send all parameters.
}

InitSenderLoggerJSON::InitSenderLoggerJSON( const Params & params,
                                            const std::shared_ptr< InitSenderCommon > common )
    : InitSenderLogger( params, common )
{

}

InitSenderLoggerJSON::~InitSenderLoggerJSON()
{

}

void
InitSenderLoggerJSON::sendHeader()
{
    //transport() << "JSON\n";
    transport() << "[\n";

    // transport() << '{'
    //             << json_quoted( "type" ) << ':' << json_quoted( "header" );

    transport() << '{'
                << json_quoted( "version" ) << ':' << json_quoted( VERSION )
                << "}";

    transport() << ",\n";
    const std::time_t t = stadium().getStartTime();
    transport() << '{'
                << json_quoted( "timestamp" ) << ':'
                << '"' << std::put_time( std::localtime( &t ), "%FT%T%z" ) << '"'
                << '}';
}


void
InitSenderLoggerJSON::sendTail()
{
    // write the game result
    sendTeam();

    transport() << '\n'
                << ']' << std::endl;
}


void
InitSenderLoggerJSON::sendPlayMode()
{
    transport() << ",\n";
    serializer().serializePlayMode( transport(),
                                    stadium().time(), stadium().stoppageTime(),
                                    stadium().playmode() );
    transport() << std::flush;
}

void
InitSenderLoggerJSON::sendTeam()
{
    transport() << ",\n";
    serializer().serializeTeam( transport(),
                                stadium().time(), stadium().stoppageTime(),
                                stadium().teamLeft(),
                                stadium().teamRight() );
    transport() << std::flush;
}


namespace initsender {

template< typename Sender >
InitSenderLogger::Ptr
create( const InitSenderLogger::Params & params )
{
    return InitSenderLogger::Ptr( new Sender( params ) );
}

RegHolder vl1 = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerV1 >, 1 );
RegHolder vl2 = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerV2 >, 2 );
RegHolder vl3 = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerV3 >, 3 );
RegHolder vl4 = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerV4 >, 4 );
RegHolder vl5 = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerV5 >, 5 );
RegHolder vl6 = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerV6 >, 6 );

RegHolder vljson = InitSenderLogger::factory().autoReg( &create< InitSenderLoggerJSON >, -1 );

}

}
