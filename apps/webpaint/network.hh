#include "canvas.hh"

class Network {
public:
    Network();

    void connect();
    void listen_and_accept();

    void broadcast_update(const Cell& cell);
    std::vector<Cell> receive_updates();

private:

};