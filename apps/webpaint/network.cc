#include "network.hh"
#include "address.hh"
#include "canvas.hh"
#include "tcp_config.hh"
#include "tcp_over_ip.hh"
#include "wrapping_integers.hh"

#include <cstdint>
#include <iostream>
#include <queue>
#include <random>
#include <sys/types.h>
#include <vector>

using namespace std;

Network::Network( uint16_t physical_port, const string& virtual_ip, const string& virtual_next_hop )
  : socket_( Address { "0", physical_port }, Address { virtual_ip }, Address { virtual_next_hop } )
{}

void Network::connect( const Address& physical_dest, const Address& virtual_dest )
{
  socket_.connect( physical_dest, virtual_dest );

  connected_ = true;

  cout << "Connected to " << socket_.peer_address().to_string() << endl;
}

void Network::listen_and_accept( uint16_t port )
{
  socket_.bind( Address { "0", port } );
  socket_.listen_and_accept();

  connected_ = true;

  cout << "Connected to " << socket_.peer_address().to_string() << endl;
}

void Network::broadcast_update( const Cell& cell )
{
  string message = cell.cell_to_string() + '\x1F';
  socket_.write_all( message );
}

std::vector<Cell> Network::receive_updates()
{
  string buffer( 4096, '\0' );
  socket_.read(buffer);
  incoming_buffer_ += buffer;
  return process_incoming();
}

// given the string to process, applies updates + deletes all applied updates
// from the original string
vector<Cell> Network::process_incoming()
{
  vector<Cell> updates;

  // parse bytestream for individual updates
  queue<string> substrs;
  size_t start = 0;
  size_t end = incoming_buffer_.find( '\x1F' );
  while ( end != std::string::npos ) {
    substrs.push( incoming_buffer_.substr( start, end - start ) );
    start = end + 1;
    end = incoming_buffer_.find( '\x1F', start );
  }

  // clear complete updates from the stream, leaves only incomplete updates
  incoming_buffer_.erase( 0, start );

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
      updates.push_back(incoming_cell);
    }
  }

  return updates;
}