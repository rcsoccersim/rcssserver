// -*-c++-*-

/*
 *Header:
 *File: utility.C
 *Author: Noda Itsuki
 *Date: 1995/02/24
 *EndHeader:
 */

/*
 *Copyright:

 Copyright (C) 1996-2000 Electrotechnical Laboratory.
 Itsuki Noda, Yasuo Kuniyoshi and Hitoshi Matsubara.
 Copyright (C) 2000, 2001 RoboCup Soccer Server Maintainance Group.
 Patrick Riley, Tom Howard, Daniel Polani, Itsuki Noda,
 Mikhail Prokopenko, Jan Wendler
 Copyright (C) 2002- RoboCup Soccer Simulator Maintainance Group.

 This file is a part of SoccerServer.

 This code is free software; you can redistribute it and/or
 modify it under the terms of the GNU Lesser General Public
 License as published by the Free Software Foundation; either
 version 3 of the License, or (at your option) any later version.

 This library is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 Lesser General Public License for more details.

 You should have received a copy of the GNU Lesser General Public
 License along with this library; if not, write to the Free Software
 Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

 *EndCopyright:
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "utility.h"

#include <iostream>
#include <ostream>
#include <cstdlib>
#include <ctime>

#include <sys/types.h>
#include <pwd.h> // getpwnam, getpwuid
#include <unistd.h> // getuid

//#include "random.h"
/*
 *===================================================================
 *Part:      Random number utility
 *===================================================================
 */
//unsigned int randomize(void)
//{
//	static boost::uniform_int< unsigned int > rand_int( 0, UINT_MAX );
//	return rand_int( rcss::random::DefaultRNG::instance() );
//}


/*
 *===================================================================
 *Part:      Angle
 *===================================================================
 */
/* double normalize_angle(double ang) */
/* { */
/*     while (1) { */
/*       if ( ang < -M_PI ) */
/*           ang += 2 * M_PI; */
/*       else if ( ang > M_PI ) */
/*           ang -= 2 * M_PI; */
/*       else */
/*           break; */
/*   } */
/*   return ang; */
/* } */


/*
 *==================================================================
 *Part:     Lowest Common Multiple
 *==================================================================
 */
// int
// lcm( int a,
//      int b )
// {
//     int tmp = 0, idx = 0, larger = std::max( a, b );
//     do
//     {
//         ++idx;
//         tmp = larger * idx;
//     }
//     while ( tmp % a != 0 || tmp % b != 0 );
//     return tmp;
// }

/*
 *==================================================================
 *Part:     Tilde Expand
 *==================================================================
 */
// Expand ~ and ~user at the start of path_name, as a shell does
// (docs/plan/2026-12-12-00_windows-wsl2.md D1, S6):
// - ~ and ~/... by $HOME if it is set and not empty, otherwise by the
//   home directory of the entry of passwd of the user of the process;
// - ~user and ~user/... by the home directory of the entry of passwd
//   of user.
// The path is returned as it is if it does not start with ~, or if no
// home directory is found. No attempt is made to check or canonize the
// path.

std::string
tildeExpand( const std::string & path_name )
{
    if ( path_name.empty()
         || path_name[0] != '~' )
    {
        return path_name;
    }

    // The user name ends at the first '/', or at the end of the path.
    std::string::size_type user_end = path_name.find( '/' );
    if ( user_end == std::string::npos )
    {
        user_end = path_name.length();
    }
    const std::string username = path_name.substr( 1, user_end - 1 );

    const char * home = nullptr;
    if ( username.empty() )
    {
        home = std::getenv( "HOME" );
        if ( ! home || home[0] == '\0' )
        {
            const struct passwd * pwd_entry = getpwuid( getuid() );
            home = ( pwd_entry ? pwd_entry->pw_dir : nullptr );
        }
    }
    else
    {
        const struct passwd * pwd_entry = getpwnam( username.c_str() );
        home = ( pwd_entry ? pwd_entry->pw_dir : nullptr );
    }

    if ( ! home || home[0] == '\0' )
    {
        return path_name;
    }

    return home + path_name.substr( user_end );
}

std::ostream &
operator<<( std::ostream & os,
            const JSONQuoted & quoted )
{
    static const char hex[] = "0123456789abcdef";

    os.put( '"' );

    // The characters that need no escape are written in runs.
    const char * run = quoted.str.data();
    const char * const end = run + quoted.str.size();
    for ( const char * p = run; p != end; ++p )
    {
        const unsigned char u = static_cast< unsigned char >( *p );
        if ( u >= 0x20 && u != '"' && u != '\\' )
        {
            continue;
        }

        os.write( run, p - run );
        run = p + 1;

        switch ( u ) {
        case '"': os << "\\\""; break;
        case '\\': os << "\\\\"; break;
        case '\b': os << "\\b"; break;
        case '\f': os << "\\f"; break;
        case '\n': os << "\\n"; break;
        case '\r': os << "\\r"; break;
        case '\t': os << "\\t"; break;
        default:
            os << "\\u00" << hex[u >> 4] << hex[u & 0x0f];
            break;
        }
    }
    os.write( run, end - run );

    os.put( '"' );

    return os;
}
