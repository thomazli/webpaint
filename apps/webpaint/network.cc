#include "network.hh"
#include "address.hh"
#include "tcp_config.hh"
#include "tcp_over_ip.hh"
#include "wrapping_integers.hh"

#include <cstdint>
#include <queue>
#include <random>
#include <sys/types.h>

using namespace std;

constexpr const char* LOCAL_ADDRESS_DFLT = "169.254.144.9";

Network::Network() : socket_( TCPOverIPv4OverTunFdAdapter { TunFD { "tun144" } } ) {}

void Network::connect( const string& server_ip, uint16_t port )
{
  TCPConfig c_tcp {};
  c_tcp.isn = Wrap32 { random_device()() };

  FdAdapterConfig c_ad {};
  c_ad.source = Address { LOCAL_ADDRESS_DFLT, 3333 };
  c_ad.destination = Address {server_ip, port};

  socket_.connect( c_tcp, c_ad );

  connected_ = true;
}

void Network::listen_and_accept( uint16_t port )
{
  TCPConfig c_tcp {};
  c_tcp.isn = Wrap32 { random_device()() };

  FdAdapterConfig c_ad {};
  c_ad.source = Address { "0", port };

  socket_.listen_and_accept( c_tcp, c_ad );

  connected_ = true;
}

// given the string to process, applies updates + deletes all applied updates
// from the original string
void Network::process_incoming( string& str )
{
  // parse bytestream for individual updates
  queue<string> substrs;
  size_t start = 0;
  size_t end = str.find( '\x1F' );
  while ( end != std::string::npos ) {
    substrs.push( str.substr( start, end - start ) );
    start = end + 1;
    end = str.find( '\x1F', start );
  }

  // clear complete updates from the stream, leaves only incomplete updates
  str.erase( 0, start );

  // go through all substrings and apply updates
  while ( !substrs.empty() ) {
    string cur = substrs.front();
    substrs.pop();

    if ( cur == "" ) {
      continue;
    }

    else {
      struct Cell incoming_cell;
      incoming_cell.string_to_cell( cur );
      // apply_update( incoming_cell );
    }
  }
}