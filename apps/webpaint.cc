#include "debug.hh"
#include "tcp_imp_socket.hh"
#include "webpaint/canvas.hh"
#include "webpaint/network.hh"
#include "webpaint/terminal_ui.hh"

#include <iostream>
#include <queue>
#include <string>
#include <vector>

using namespace std;

namespace {

// this uses "," as the delimeter but change it to something else if any of the color codes contain ","
struct Cell{
    uint16_t pos; // position in grid
    string color;
    uint64_t version; 

    // serialise this cell 
    string cell_to_string() const {
        return std::to_string(pos) + "," + color + "," + std::to_string(version);
    }

    // deserialise a string to populate this cell 
    void string_to_cell( const string& str ) {
        // get all the substrings
        vector<string> substrs; 
        size_t start = 0;
        size_t end = str.find(',');
        while (end != std::string::npos) {
            substrs.push_back(str.substr(start, end - start)); 
            start = end + 1; 
            end = str.find(',', start);
        }
        substrs.push_back(str.substr(start));

        // populate Cell struct with error checks
        if (substrs.size() != 3) {
            throw runtime_error("string_to_cell: invalid string");
        }

        // pos
        uint64_t val = stoul(substrs[0]);
        if (val > UINT16_MAX) {
            throw out_of_range("string_to_cell: invalid cell position");
        }
        pos = static_cast<uint16_t>(val);

        // color
        color = substrs[1];

        // version
        version = stoull(substrs[2]);
    }
};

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