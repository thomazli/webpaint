
#include "canvas.hh"
#include "tcp_imp_socket.hh"
#include <cstdint>

class Network
{
public:
  Network();

  void connect( const std::string& server_ip, uint16_t port );
  void listen_and_accept( uint16_t port );

  void broadcast_update( const Cell& cell );
  std::vector<Cell> receive_updates();

private:
  TCPOverIPv4ImpSocket socket_;

  bool connected_ { false };

  void process_incoming( std::string& str );
};