#include "address.hh"
#include "debug.hh"
#include "webpaint/canvas.hh"
#include "webpaint/network.hh"
#include "webpaint/terminal_ui.hh"

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

constexpr size_t DEFAULT_WIDTH = 80;
constexpr size_t DEFAULT_HEIGHT = 24;

constexpr uint16_t DEFAULT_PORT = 2222;

namespace {

// void test_cell_serialising() {
//     struct Cell cell1;
//     cell1.pos = 8;
//     cell1.color = "blue";
//     cell1.version = 2342343234;

//     string cell1_string = cell1.cell_to_string();

//     cout << "Cell 1: " << cell1_string << endl;

//     struct Cell cell2;
//     cell2.string_to_cell( cell1_string );

//     cout << "Cell 2: " << cell2.cell_to_string() << endl; // should be the same output as cell 1
// }


void program_body( const string& mode, const string& friend_ip = "" )
{
  // Set up network (one server one client for now)
  if ( mode != "server" && mode != "client" ) {
    throw runtime_error( "invalid mode" );
  }

  Network network( mode == "server" ? 40000 : 40001,
                   mode == "server" ? "10.0.0.1" : "10.0.0.2",
                   mode == "server" ? "10.0.0.2" : "10.0.0.1" );

  if ( mode == "client" ) {
    network.connect( Address { friend_ip, 40000 }, Address { "10.0.0.1", DEFAULT_PORT } );
  } else if ( mode == "server" ) {
    network.listen_and_accept( DEFAULT_PORT );
  }

  Canvas canvas( DEFAULT_WIDTH, DEFAULT_HEIGHT );

  // game loop
  while ( true ) {
    continue;
    // get input

    // if (key == )
    // Cell updated_cell = canvas.paint_cell(uint16_t pos, const std::string &color);
    // network.broadcast_update(updated_cell);
  }
}

}

int main( int argc, char* argv[] )
{
  // just for me to make sure my functions worked but can comment out later
  // test_cell_serialising();

  try {
    if ( argc <= 0 ) {
      abort(); // For sticklers: don't try to access argv[0] if argc <= 0.
    }

    if ( argc == 2 && string( argv[1] ) == "server" ) {
      program_body( "server" );
    } else if ( argc == 3 && string( argv[1] ) == "client" ) {
      program_body( "client", argv[2] );
    } else {
      throw runtime_error( "Usage: webpaint server | webpaint client <ip>" );
    }
  } catch ( const exception& e ) {
    cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}