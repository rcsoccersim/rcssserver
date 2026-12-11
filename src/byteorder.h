// -*-c++-*-

/*!
  \file byteorder.h
  \brief The conversion of integers to the byte order of the network
*/

/*
 *Copyright:

 Copyright (C) The RoboCup Soccer Simulator Maintenance Group.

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

/////////////////////////////////////////////////////////////////////

#ifndef RCSSSERVER_BYTEORDER_H
#define RCSSSERVER_BYTEORDER_H

#include "types.h"

#include <array>
#include <bit>
#include <cstdint>

// The values of the binary formats (the monitor protocols v1 and v2, and the
// game logs v1 to v3) are written in the byte order of the network (big
// endian). These functions convert them in place of htons and htonl, which
// need the headers of the network of each platform
// (docs/plan/2026-12-11-00_cxx20-byte-order.md, D1, S8 to S10).

namespace rcss {

// A mixed-endian host is not supported, rather than converted wrongly.
static_assert( std::endian::native == std::endian::big
               || std::endian::native == std::endian::little,
               "the host must be big endian or little endian" );

// std::byteswap of C++23 can replace these two (docs/dev/todo.md).
constexpr
std::uint16_t
byteswap16( const std::uint16_t value )
{
    return static_cast< std::uint16_t >( ( value << 8 ) | ( value >> 8 ) );
}

constexpr
std::uint32_t
byteswap32( const std::uint32_t value )
{
    return ( ( value & 0x000000FFu ) << 24 )
        | ( ( value & 0x0000FF00u ) << 8 )
        | ( ( value & 0x00FF0000u ) >> 8 )
        | ( ( value & 0xFF000000u ) >> 24 );
}

/*!
  \brief convert a 16-bit value from the byte order of the host to the one of
  the network, as htons
  \param value the value in the byte order of the host
  \return the value in the byte order of the network

  The parameter is Int16, not a template parameter: the callers pass int
  values and enums, which are truncated to 16 bits, as htons does.
*/
constexpr
Int16
host_to_net16( const Int16 value )
{
    if constexpr ( std::endian::native == std::endian::big )
    {
        return value;
    }
    else
    {
        return static_cast< Int16 >( byteswap16( static_cast< std::uint16_t >( value ) ) );
    }
}

/*!
  \brief convert a 32-bit value from the byte order of the host to the one of
  the network, as htonl
  \param value the value in the byte order of the host
  \return the value in the byte order of the network
*/
constexpr
Int32
host_to_net32( const Int32 value )
{
    if constexpr ( std::endian::native == std::endian::big )
    {
        return value;
    }
    else
    {
        return static_cast< Int32 >( byteswap32( static_cast< std::uint32_t >( value ) ) );
    }
}

// The bytes of converted values in memory, checked on every build.
static_assert( std::bit_cast< std::array< std::uint8_t, 2 > >( host_to_net16( 0x1234 ) )
               == std::array< std::uint8_t, 2 >{ 0x12, 0x34 } );
static_assert( std::bit_cast< std::array< std::uint8_t, 2 > >( host_to_net16( -2 ) )
               == std::array< std::uint8_t, 2 >{ 0xFF, 0xFE } );
static_assert( std::bit_cast< std::array< std::uint8_t, 4 > >( host_to_net32( 0x12345678 ) )
               == std::array< std::uint8_t, 4 >{ 0x12, 0x34, 0x56, 0x78 } );
static_assert( std::bit_cast< std::array< std::uint8_t, 4 > >( host_to_net32( -2 ) )
               == std::array< std::uint8_t, 4 >{ 0xFF, 0xFF, 0xFF, 0xFE } );

}

#endif
