
#include "canvas.hh"
#include "tcp_udp_socket.hh"
#include <cstdint>

class Network
{
public:
  Network( uint16_t physical_port, const string& virtual_ip, const string& virtual_next_hop );

  void connect( const Address& physical_dest, const Address& virtual_dest );
  void listen_and_accept( uint16_t port );

  void broadcast_update( const Cell& cell );
  std::vector<Cell> receive_updates();

  //for poll(): receive_updates() won't block once this fd is readable
  int fd_num() const {return socket_.fd_num();}

private:
  UDPTCPSocket socket_;

  bool connected_ { false };
  string incoming_buffer_ {};

  std::vector<Cell> process_incoming();
};