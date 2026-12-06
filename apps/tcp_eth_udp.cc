#include "tcp_udp_socket.hh"
#include "bidirectional_stream_copy.hh"

using namespace std;

namespace {

// In "client" mode, this program initiates a TCP/IP connection to a given virtual address, encapsulated
// in Ethernet, encapsulated in UDP sent to a given physical (real) address. The Ethernet frames
// are sent to the "default router" (the computer's 0/0 route): a virtual IP address that can be
// whatever you want in the network you and your labmates design.

// NOLINTBEGIN(*-swappable-*)
void be_client( const string& physical_src_port,
                const string& physical_dest,
                const string& virtual_default_router,
                const string& virtual_src,
                const string& virtual_dest )
// NOLINTEND(*-swappable-*)
{
  TCP_over_IP_over_Ethernet_over_UDP_Socket sock {
    Address { "0", physical_src_port }, Address { virtual_src }, Address { virtual_default_router } };

  const Address virtual_dest_addr = parse_ip_port( virtual_dest );

  sock.connect( parse_ip_port( physical_dest ), virtual_dest_addr );

  bidirectional_stream_copy( sock, virtual_dest_addr.to_string() );

  sock.wait_until_closed();
}

// In "server" mode, this program binds to a given virtual address (virtual_src) and waits
// for an incoming TCP/IP connection. It will accept any Ethernet frame arriving on a real-world
// UDP port given in the physical_src_port param. Any Ethernet frame in reply is sent to the
// "default router" (the computer's 0/0 route): a virtual IP address that can be whatever you
// want in the network you and your labmates design.

// NOLINTBEGIN(*-swappable-*)
void be_server( const string& physical_src_port, const string& virtual_default_router, const string& virtual_src )
// NOLINTEND(*-swappable-*)
{
  const Address virtual_src_addr { parse_ip_port( virtual_src ) };

  TCP_over_IP_over_Ethernet_over_UDP_Socket sock {
    Address { "0", physical_src_port }, virtual_src_addr, Address { virtual_default_router } };

  sock.bind( virtual_src_addr );

  sock.listen_and_accept();

  bidirectional_stream_copy( sock, sock.peer_address().to_string() );

  sock.wait_until_closed();
}

void print_usage( const string_view argv0 )
{
  cerr << "Usage: " << argv0 << " ARGS\n\n"
       << "      ARGS = client <physical src port> <physical dest addr:port> <virtual default router> <virtual "
          "local addr> <virtual peer addr:port>\n"
       << "   or ARGS = server <physical src port> <virtual default router> <virtual local addr:port>\n\n";
}
} // namespace

int main( int argc, char* argv[] )
{
  try {
    if ( argc <= 0 ) {
      abort(); // For sticklers: don't try to access argv[0] if argc <= 0.
    }

    auto args = span( argv, argc );

    if ( args.size() == 7 and args[1] == "client"sv ) {
      be_client( args[2], args[3], args[4], args[5], args[6] );
    } else if ( args.size() == 5 and args[1] == "server"sv ) {
      be_server( args[2], args[3], args[4] );
    } else {
      print_usage( args[0] );
      return EXIT_FAILURE;
    }
  } catch ( const exception& e ) {
    cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
