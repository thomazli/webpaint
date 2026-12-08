
#include "canvas.hh"
#include "tcp_udp_socket.hh"
#include <cstdint>

class Network
{
public:
  Network( uint16_t physical_port, const std::string& virtual_ip, const std::string& virtual_next_hop );

  void connect( const Address& physical_dest, const Address& virtual_dest );
  void listen_and_accept( uint16_t port );

  bool eof() { return socket_.eof(); };
  void shutdown() { socket_.shutdown( SHUT_WR ); }
  void wait_until_closed() { socket_.wait_until_closed(); };

  void broadcast_update( const Cell& cell );
  std::vector<Cell> receive_updates();

  // for poll(): receive_updates() won't block once this fd is readable
  int fd_num() const { return socket_.fd_num(); }

private:
  UDPTCPSocket socket_;

  std::string incoming_buffer_ {};

  std::vector<Cell> process_incoming();
};