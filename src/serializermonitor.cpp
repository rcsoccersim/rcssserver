// -*-c++-*-

/***************************************************************************
                            serializermonitor.cpp
                  Class for serializing data to monitors
                             -------------------
    begin                : 2007-11-22
    copyright            : (C) 2007 by The RoboCup Soccer Server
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

#include "serializermonitor.h"

#include "param.h"
#include "utility.h"
#include "object.h"
#include "player.h"
#include "team.h"
#include "xpmholder.h"

namespace rcss {

/*
//===================================================================
//
//  SerializerMonitorStdv1
//
//===================================================================
*/

SerializerMonitorStdv1::SerializerMonitorStdv1( const SerializerCommon::Ptr common )
    : SerializerMonitor( common )
{

}

SerializerMonitorStdv1::~SerializerMonitorStdv1()
{

}

const
SerializerMonitor::Ptr
SerializerMonitorStdv1::create()
{
    SerializerCommon::Creator cre_common;
    if ( ! SerializerCommon::factory().getCreator( cre_common, 8 ) )
    {
        return SerializerMonitor::Ptr();
    }

    SerializerMonitor::Ptr ptr( new SerializerMonitorStdv1( cre_common() ) );
    return ptr;
}

void
SerializerMonitorStdv1::serializeTeamGraphic( std::ostream & os,
                                              const Side side,
                                              const unsigned int x,
                                              const unsigned int y,
                                              const XPMHolder & xpm ) const
{
    os << "(team_graphic_"
       << ( side == LEFT ? "l" : "r" )
       << " (" << x << " " << y << " "
       << xpm << ")";
}


/*
//===================================================================
//
//  SerializerMonitorStdv3
//
//===================================================================
*/

const double SerializerMonitorStdv3::PREC = 0.0001;
const double SerializerMonitorStdv3::DPREC = 0.001;

SerializerMonitorStdv3::SerializerMonitorStdv3( const SerializerCommon::Ptr common )
    : SerializerMonitorStdv1( common )
{

}

SerializerMonitorStdv3::~SerializerMonitorStdv3()
{

}

const
SerializerMonitor::Ptr
SerializerMonitorStdv3::create()
{
    SerializerCommon::Creator cre_common;
    if ( ! SerializerCommon::factory().getCreator( cre_common, 8 ) )
    {
        return SerializerMonitor::Ptr();
    }

    SerializerMonitor::Ptr ptr( new SerializerMonitorStdv3( cre_common() ) );
    return ptr;
}


void
SerializerMonitorStdv3::serializeTeam( std::ostream & os,
                                       const int time, const int /*stime*/,
                                       const Team & team_l,
                                       const Team & team_r ) const
{
    os << "(team " << time
       << ' ' << ( team_l.name().empty() ? "null" : team_l.name().c_str() )
       << ' ' << ( team_r.name().empty() ? "null" : team_r.name().c_str() )
       << ' ' << team_l.point()
       << ' ' << team_r.point();

    if ( team_l.penaltyTaken() > 0 || team_r.penaltyTaken() > 0 )
    {
        os << ' ' << team_l.penaltyPoint()
           << ' ' << team_l.penaltyTaken() - team_l.penaltyPoint()
           << ' ' << team_r.penaltyPoint()
           << ' ' << team_r.penaltyTaken() - team_r.penaltyPoint();
    }
    os << ')';

}

void
SerializerMonitorStdv3::serializePlayMode( std::ostream & os,
                                           const int time, const int /*stime*/,
                                           const PlayMode pmode ) const
{
    static const char * playmode_strings[] = PLAYMODE_STRINGS;

    os << "(playmode " << time
       << ' ' << playmode_strings[pmode]
       << ')';
}


void
SerializerMonitorStdv3::serializeShowBegin( std::ostream & os,
                                            const int time, const int /*stime*/ ) const
{
    os << "(show " << time;
}

void
SerializerMonitorStdv3::serializeShowEnd( std::ostream & os ) const
{
    os << ')';
}

void
SerializerMonitorStdv3::serializePlayModeId( std::ostream & os,
                                             const PlayMode pmode ) const
{
    os << " (pm " << pmode << ')';
}

void
SerializerMonitorStdv3::serializeScore( std::ostream & os,
                                        const Team & team_l,
                                        const Team & team_r ) const
{
    os << " (tm"
       << ' ' << ( team_l.name().empty() ? "null" : team_l.name().c_str() )
       << ' ' << ( team_r.name().empty() ? "null" : team_r.name().c_str() )
       << ' ' << team_l.point()
       << ' ' << team_r.point();

    if ( team_l.penaltyTaken() > 0 || team_r.penaltyTaken() > 0 )
    {
        os << ' ' << team_l.penaltyPoint()
           << ' ' << team_l.penaltyTaken() - team_l.penaltyPoint()
           << ' ' << team_r.penaltyPoint()
           << ' ' << team_r.penaltyTaken() - team_r.penaltyPoint();
    }
    os << ')';
}

void
SerializerMonitorStdv3::serializeBall( std::ostream & os,
                                       const Ball & ball ) const
{
    os << " (" << BALL_NAME_SHORT
       << ' ' << Quantize( ball.pos().x, PREC )
       << ' ' << Quantize( ball.pos().y, PREC )
       << ' ' << Quantize( ball.vel().x, PREC )
       << ' ' << Quantize( ball.vel().y, PREC )
       << ')';
}

void
SerializerMonitorStdv3:: serializePlayerBegin( std::ostream & os,
                                               const Player & player ) const
{
    os << " ("
       << '(' << SideStr( player.side() ) << ' ' << player.unum() << ')'
       << ' ' << player.playerTypeId()
       << ' ' << std::hex << std::showbase
       << player.state()
       << std::dec << std::noshowbase;
}

void
SerializerMonitorStdv3::serializePlayerEnd( std::ostream & os ) const
{
    os << ')';
}

void
SerializerMonitorStdv3::serializePlayerPos( std::ostream & os,
                                                const Player & player ) const
{
    os << ' ' << Quantize( player.pos().x, PREC )
       << ' ' << Quantize( player.pos().y, PREC )
       << ' ' << Quantize( player.vel().x, PREC )
       << ' ' << Quantize( player.vel().y, PREC )
       << ' ' << Quantize( Rad2Deg( player.angleBodyCommitted() ), DPREC )
       << ' ' << Quantize( Rad2Deg( player.angleNeckCommitted() ), DPREC );
}

void
SerializerMonitorStdv3::serializePlayerArm( std::ostream & os,
                                            const Player & player ) const
{
    if ( player.arm().isPointing() )
    {
        os << ' ' << Quantize( player.arm().dest().getX(), PREC )
           << ' ' << Quantize( player.arm().dest().getY(), PREC );
//         rcss::geom::Vector2D arm_dest;
//         if ( player.arm().getRelDest( rcss::geom::Vector2D( player.pos().x,
//                                                             player.pos().y ),
//                                       0.0,
//                                       arm_dest ) )
//         {
//             os << ' ' << Quantize( arm_dest.getMag(), PREC )
//                << ' ' << Quantize( Rad2Deg( arm_dest.getHead() ), DPREC );
//         }
    }
}

void
SerializerMonitorStdv3::serializePlayerViewMode( std::ostream & os,
                                                 const Player & player ) const
{
    os << " (v "
       << ( player.highQuality() ? "h " : "l " )
       << Quantize( Rad2Deg( player.visibleAngle() ), DPREC ) << ')';
}

void
SerializerMonitorStdv3::serializePlayerStamina( std::ostream & os,
                                                const Player & player ) const
{
    os << " (s "
       << player.stamina() << ' '
       << player.effort() << ' '
       << player.recovery() << ')';
}

void
SerializerMonitorStdv3::serializePlayerFocus( std::ostream & os,
                                              const Player & player ) const
{
    if ( player.isEnabled()
         && player.getFocusTarget() )
    {
        os << " (f "
           << SideStr( player.getFocusTarget()->side() ) << ' '
           << player.getFocusTarget()->unum() << ')';
    }
}

void
SerializerMonitorStdv3::serializePlayerCounts( std::ostream & os,
                                               const Player & player ) const
{
     os << " (c "
        << player.kickCount() << ' '
        << player.dashCount() << ' '
        << player.turnCount() << ' '
        << player.catchCount() << ' '
        << player.moveCount() << ' '
        << player.turnNeckCount() << ' '
        << player.changeViewCount() << ' '
        << player.sayCount() << ' '
        << player.tackleCount() << ' '
        << player.arm().getCounter() << ' '
        << player.attentiontoCount() << ')';
}

/*
//===================================================================
//
//  SerializerMonitorStdv4
//
//===================================================================
*/

SerializerMonitorStdv4::SerializerMonitorStdv4( const SerializerCommon::Ptr common )
    : SerializerMonitorStdv3( common )
{

}

SerializerMonitorStdv4::~SerializerMonitorStdv4()
{

}

const
SerializerMonitor::Ptr
SerializerMonitorStdv4::create()
{
    SerializerCommon::Creator cre_common;
    if ( ! SerializerCommon::factory().getCreator( cre_common, 15 ) )
    {
        return SerializerMonitor::Ptr();
    }

    SerializerMonitor::Ptr ptr( new SerializerMonitorStdv4( cre_common() ) );
    return ptr;
}

void
SerializerMonitorStdv4::serializePlayerStamina( std::ostream & os,
                                                const Player & player ) const
{
    os << " (s "
       << player.stamina() << ' '
       << player.effort() << ' '
       << player.recovery() << ' '
       << player.staminaCapacity() << ')';
}

/*
//===================================================================
//
//  SerializerMonitorStdv5
//
//===================================================================
*/

SerializerMonitorStdv5::SerializerMonitorStdv5( const SerializerCommon::Ptr common )
        : SerializerMonitorStdv4( common )
{

}

SerializerMonitorStdv5::~SerializerMonitorStdv5()
{

}

const
SerializerMonitor::Ptr
SerializerMonitorStdv5::create()
{
    SerializerCommon::Creator cre_common;
    if ( ! SerializerCommon::factory().getCreator( cre_common, 18 ) )
    {
        return SerializerMonitor::Ptr();
    }

    SerializerMonitor::Ptr ptr( new SerializerMonitorStdv5( cre_common() ) );
    return ptr;
}

void
SerializerMonitorStdv5::serializePlayerCounts( std::ostream & os,
                                               const Player & player ) const
{
    os << " (c "
       << player.kickCount() << ' '
       << player.dashCount() << ' '
       << player.turnCount() << ' '
       << player.catchCount() << ' '
       << player.moveCount() << ' '
       << player.turnNeckCount() << ' '
       << player.changeViewCount() << ' '
       << player.sayCount() << ' '
       << player.tackleCount() << ' '
       << player.arm().getCounter() << ' '
       << player.attentiontoCount() << ' '
       << player.changeFocusCount() << ')';
}

void
SerializerMonitorStdv5::serializePlayerFocusPoint( std::ostream & os,
                                                   const Player & player ) const
{
    os << " (fp "
       << Quantize( player.focusDist(), PREC ) << ' '
       << Quantize( Rad2Deg( player.focusDir() ), PREC ) << ')';
}
/*
//===================================================================
//
//  SerializerMonitorJSON (JSON)
//
//===================================================================
*/

SerializerMonitorJSON::SerializerMonitorJSON( const SerializerCommon::Ptr common )
    : SerializerMonitor( common )
{

}

SerializerMonitorJSON::~SerializerMonitorJSON()
{

}

const
SerializerMonitor::Ptr
SerializerMonitorJSON::create()
{
    // The version of JSON-based common serializer is always -1
    SerializerCommon::Creator cre_common;
    if ( ! SerializerCommon::factory().getCreator( cre_common, -1 ) ) // *** versin of common = -1 ***
    {
        return SerializerMonitor::Ptr();
    }

    SerializerMonitor::Ptr ptr( new SerializerMonitorJSON( cre_common() ) );
    return ptr;
}

namespace {

std::string
to_string( const Side side )
{
    return ( side == LEFT
             ? "l"
             : side == RIGHT
             ? "r"
             : "n" );
}

void
time_to_json( std::ostream & os,
              const int time,
              const int stime )
{
    os << json_quoted( "time" ) << ':' << time;
    if ( stime > 0 )
    {
        os << ',';
        os << json_quoted( "stime" ) << ':' << stime;
    }
}

void
team_to_json( std::ostream & os,
              const Team & team )
{
    const std::string side = to_string( team.side() );
    if ( side != "l" && side != "r" )
    {
        return;
    }

    os << json_quoted( side ) << ':'; // key

    os << '{'; // begin value object
    os << json_quoted( "name" ) << ':';
    if ( team.name().empty() ) os << "null"; else os << json_quoted( team.name() );

    os << ','
       << json_quoted( "score" ) << ':' << team.point();
    if ( team.penaltyTaken() > 0 )
    {
        os << ',';
        os << json_quoted( "pen_score" ) << ':' << team.penaltyPoint() << ','
           << json_quoted( "pen_miss" ) << ':' << team.penaltyTaken() - team.penaltyPoint();
    }

    os << '}'; // end value object
}

// void
// teams_to_json( std::ostream & os,
//                const Team & team_l,
//                const Team & team_r )
// {
//     os << json_quoted( "teams" ) << ':';
//     os << '{';
//     team_to_json( os, team_l ); os << ',';
//     team_to_json( os, team_r );
//     os << '}';
// }

}

void
SerializerMonitorJSON::serializeTeam( std::ostream & os,
                                       const int time, const int stime,
                                       const Team & team_l,
                                       const Team & team_r ) const
{
    os << '{'; // begin team
    os << json_quoted( "team" ) << ':'; // key

    os << '{'; // start object
    time_to_json( os, time, stime ); os << ',';
    team_to_json( os, team_l ); os << ',';
    team_to_json( os, team_r );
    os << '}'; // end object

    os << '}'; // end team
}


void
SerializerMonitorJSON::serializePlayMode( std::ostream & os,
                                           const int time, const int stime,
                                           const PlayMode pmode ) const
{
    os << '{';
    os << json_quoted( "playmode" ) << ':';

    os << '{';
    time_to_json( os, time, stime );
    os << ',';
    serializePlayModeId( os, pmode );
    os << '}';

    os << '}';
}


void
SerializerMonitorJSON::serializeShowBegin( std::ostream & os,
                                            const int time, const int stime ) const
{
    os << '{';
    os << json_quoted( "show" ) << ':';

    os << '{';
    time_to_json( os, time, stime );
}


void
SerializerMonitorJSON::serializeShowEnd( std::ostream & os ) const
{
    os << '}';
    os << '}';
}


void
SerializerMonitorJSON::serializePlayModeId( std::ostream & os,
                                             const PlayMode pmode ) const
{
    static const char * playmode_strings[] = PLAYMODE_STRINGS;
    os << json_quoted( "mode" ) << ':' << json_quoted( playmode_strings[pmode] );
}


void
SerializerMonitorJSON::serializeScore( std::ostream & os,
                                        const Team & team_l,
                                        const Team & team_r ) const
{
    os << json_quoted( "team" ) << ':';

    os << '{'; // start object
    team_to_json( os, team_l ); os << ',';
    team_to_json( os, team_r );
    os << '}'; // end object
}


namespace {
constexpr double POS_PREC = 0.0001;
constexpr double DIR_PREC = 0.001;
}

void
SerializerMonitorJSON::serializeBall( std::ostream & os,
                                       const Ball & ball ) const
{
    os << json_quoted( "ball" ) << ':'
       << '{';
    os << json_quoted( "x" ) << ':' << Quantize( ball.pos().x, POS_PREC )
       << ','
       << json_quoted( "y" ) << ':' << Quantize( ball.pos().y, POS_PREC )
       << ','
       << json_quoted( "vx" ) << ':' << Quantize( ball.vel().x, POS_PREC )
       << ','
       << json_quoted( "vy" ) << ':' << Quantize( ball.vel().y, POS_PREC );
    os << '}';

}

void
SerializerMonitorJSON::serializePlayerArrayBegin( std::ostream & os ) const
{
    os << json_quoted( "players" ) << ':'
       << '[';
}

void
SerializerMonitorJSON::serializePlayerArrayEnd( std::ostream & os ) const
{
    os << ']';
}

void
SerializerMonitorJSON::serializePlayerBegin( std::ostream & os,
                                              const Player & player ) const
{
    os << '{'
       << json_quoted( "side" ) << ':' << json_quoted( to_string( player.side() ) )
       << ','
       << json_quoted( "unum" ) << ':' << player.unum()
       << ','
       << json_quoted( "type" ) << ':' << player.playerTypeId()
       << ','
       << json_quoted( "state" ) << ':' << player.state();
}


void
SerializerMonitorJSON::serializePlayerEnd( std::ostream & os ) const
{
    os << '}';
}


void
SerializerMonitorJSON::serializePlayerPos( std::ostream & os,
                                            const Player & player ) const
{
    os << ','
       << json_quoted( "x" ) << ':' << Quantize( player.pos().x, POS_PREC )
       << ','
       << json_quoted( "y" ) << ':' << Quantize( player.pos().y, POS_PREC );
    os << ','
       << json_quoted( "vx" ) << ':' << Quantize( player.vel().x, POS_PREC )
       << ','
       << json_quoted( "vy" ) << ':' << Quantize( player.vel().y, POS_PREC );

    os << ','
       << json_quoted( "body" ) << ':' << Quantize( Rad2Deg( player.angleBodyCommitted() ), DIR_PREC );
    os << ','
       << json_quoted( "neck" ) << ':' << Quantize( Rad2Deg( player.angleNeckCommitted() ), DIR_PREC );
}


void
SerializerMonitorJSON::serializePlayerArm( std::ostream & os,
                                            const Player & player ) const
{
    if ( player.arm().isPointing() )
    {
        os << ','
           << json_quoted( "px" ) << ':' << Quantize( player.arm().dest().getX(), POS_PREC )
           << ','
           << json_quoted( "py" ) << ':' << Quantize( player.arm().dest().getY(), POS_PREC );
    }
}


void SerializerMonitorJSON::serializePlayerViewMode( std::ostream & os,
                                                      const Player & player ) const
{
    os << ','
       << json_quoted( "vq" ) << ':' << json_quoted( player.highQuality() ? "h" : "l" )
       << ','
       << json_quoted( "vw" ) << ':' << Quantize( Rad2Deg( player.visibleAngle() ), DIR_PREC );
}


void
SerializerMonitorJSON::serializePlayerFocusPoint( std::ostream & os,
                                                  const Player & player ) const
{
    os << ',';
    os << json_quoted( "fdist" ) << ':' << Quantize( player.focusDist(), POS_PREC )
       << ','
       << json_quoted( "fdir" ) << ':' << Quantize( Rad2Deg( player.focusDir() ), DIR_PREC );
}


void
SerializerMonitorJSON::serializePlayerStamina( std::ostream & os,
                                               const Player & player ) const
{
    os << ','
       << json_quoted( "stamina" ) << ':' << player.stamina()
       << ','
       << json_quoted( "effort" ) << ':' << player.effort()
       << ','
       << json_quoted( "recovery" ) << ':' << player.recovery()
       << ','
       << json_quoted( "capacity" ) << ':' << player.staminaCapacity();
}


void SerializerMonitorJSON::serializePlayerFocus( std::ostream & os,
                                                   const Player & player ) const
{
    if ( player.isEnabled()
         && player.getFocusTarget() )
    {
        os << ','
           << json_quoted( "fside" ) << ':' << json_quoted( to_string( player.getFocusTarget()->side() ) )
           << ','
           << json_quoted( "fnum" ) << ':' << player.getFocusTarget()->unum();
    }
}


void
SerializerMonitorJSON::serializePlayerCounts( std::ostream & os,
                                               const Player & player ) const

{
    os << ','
       // << json_quoted( "count" ) << ':'
       // << '{' // begin object
       << json_quoted( "kick" ) << ':' << player.kickCount()
       << ','
       << json_quoted( "dash" ) << ':' << player.dashCount()
       << ','
       << json_quoted( "turn" ) << ':' << player.turnCount()
       << ','
       << json_quoted( "catch" ) << ':' << player.catchCount()
       << ','
       << json_quoted( "move" ) << ':' << player.moveCount()
       << ','
       << json_quoted( "turn_neck" ) << ':' << player.turnNeckCount()
       << ','
       << json_quoted( "change_view" ) << ':' << player.changeViewCount()
       << ','
       << json_quoted( "say" ) << ':' << player.sayCount()
       << ','
       << json_quoted( "tackle" ) << ':' << player.tackleCount()
       << ','
       << json_quoted( "pointto" ) << ':' << player.arm().getCounter()
       << ','
       << json_quoted( "attentionto" ) << ':' << player.attentiontoCount()
       << ','
       << json_quoted( "change_focus" ) << ':' << player.changeFocusCount()
       // << '}'// end object
        ;
}


void
SerializerMonitorJSON::serializeTeamGraphic( std::ostream & os,
                                              const Side side,
                                              const unsigned int x,
                                              const unsigned int y,
                                              const XPMHolder & xpm ) const
{
    if ( ! xpm.valid()
         || xpm.colors() >= static_cast< int >( xpm.data().size() ) )
    {
        return;
    }

    os << '{'
       << json_quoted( "team_graphic" ) << ':';

    os << '{'; // begin body

    os << json_quoted( "side" ) << ':' << json_quoted( to_string( side ) );

    os << ',';
    os << json_quoted( "x" ) << ':' << x
       << ','
       << json_quoted( "y" ) << ':' << y;

    os << ',';
    os << json_quoted( "xpm" ) << ':'
       << '['; // begin xpm array
    bool first = true;
    for ( std::string str : xpm.data() )
    {
        if ( first ) first = false; else os << ',';

        std::replace( str.begin(), str.end(), '\t', ' ' );
        os << json_quoted( str );
    }
    os << ']'; // end xpm array

    os << '}'; // end body

    os << '}'; // end team_graphic
}

void
SerializerMonitorJSON::serializeMsg( std::ostream & os,
                                     const int time, const int stime,
                                     const int board,
                                     const char * msg ) const
{
    os << '{'
       << json_quoted( "msg" ) << ':';

    os << '{'; // begin object
    time_to_json( os, time, stime );

    os << ',';
    os << json_quoted( "board" ) << ':' << board;

    os << ',';
    os << json_quoted( "message" ) << ':' << json_quoted( msg );

    os << '}'; // end object

    os << '}';

}

/*
//===================================================================
//
//  Factory registration
//
//===================================================================
*/

namespace {
RegHolder v1 = SerializerMonitor::factory().autoReg( &SerializerMonitorStdv1::create, 1 );
RegHolder v2 = SerializerMonitor::factory().autoReg( &SerializerMonitorStdv1::create, 2 );
RegHolder v3 = SerializerMonitor::factory().autoReg( &SerializerMonitorStdv3::create, 3 );
RegHolder v4 = SerializerMonitor::factory().autoReg( &SerializerMonitorStdv4::create, 4 );
RegHolder v5 = SerializerMonitor::factory().autoReg( &SerializerMonitorStdv5::create, 5 );
RegHolder vjson = SerializerMonitor::factory().autoReg( &SerializerMonitorJSON::create, -1 );

}

}
