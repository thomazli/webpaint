#include "debug.hh"
#include "tcp_imp_socket.hh"
#include "webpaint/canvas.hh"
#include "webpaint/network.hh"
#include "webpaint/terminal_ui.hh"

#include <cstddef>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

using namespace std;

constexpr size_t DEFAULT_WIDTH = 80;
constexpr size_t DEFAULT_HEIGHT = 24;

namespace {


void test_cell_serialising() {
    struct Cell cell1;
    cell1.pos = 8;
    cell1.color = "blue";
    cell1.version = 2342343234;

    string cell1_string = cell1.cell_to_string();

    cout << "Cell 1: " << cell1_string << endl;

    struct Cell cell2;
    cell2.string_to_cell( cell1_string );

    cout << "Cell 2: " << cell2.cell_to_string() << endl; // should be the same output as cell 1
}

// takes a cell and sends it as an update on the bytestream
// delimeter between cells is the '\x1F' character
void send_update( const struct Cell& cell, CS144TCPSocket sock ) {
    string update_string = cell.cell_to_string() + '\x1F';
    sock.write_all(update_string);
}

// given a new cell, apply the update
void apply_update( struct Cell new_cell ) {
    (void) new_cell;
}

// given the string to process, applies updates + deletes all applied updates
// from the original string
void process_incoming( string& str ) {
    // parse bytestream for individual updates
    queue<string> substrs; 
    size_t start = 0;
    size_t end = str.find('\x1F');
    while (end != std::string::npos) {
        substrs.push(str.substr(start, end - start)); 
        start = end + 1; 
        end = str.find('\x1F', start);
    }

    // clear complete updates from the stream, leaves only incomplete updates
    str.erase( 0, start );

    // go through all substrings and apply updates
    while (!substrs.empty()) {
        string cur = substrs.front();
        substrs.pop();

        if ( cur == "" ) {
            continue;
        }

        else {
            struct Cell incoming_cell;
            incoming_cell.string_to_cell( cur );
            apply_update(incoming_cell); 
        }

    }
}

void program_body( const string& friend_ip ) {
    Address add( friend_ip, 2222 ); // second argument is the port so i just randomly put something first

    // initialising connection
    CS144TCPSocket sock;
    // i'm guessing one person needs to open and then the other person sends a connect request?? 


    Canvas canvas(DEFAULT_WIDTH, DEFAULT_HEIGHT);
    Network network;

    // game loop
    while (true) {

        // get input

        // if (key == )
        Cell updated_cell = canvas.paint_cell(uint16_t pos, const std::string &color);
        network.broadcast_update(updated_cell);
    }

}

}


int main( int argc, char* argv[] ) {
    // just for me to make sure my functions worked but can comment out later
    test_cell_serialising();

    // actual program
    try {
        if ( argc <= 0 ) {
            abort(); // For sticklers: don't try to access argv[0] if argc <= 0.
        }

        if ( argc != 2 ) {
            throw runtime_error("wrong number of arguments :(");
        }

        program_body( argv[1] );
    } catch ( const exception& e ) {
        cerr << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}