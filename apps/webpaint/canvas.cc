#include "canvas.hh"

#include <cstddef>
#include <stdexcept>

using namespace std;

// serialise this cell
string Cell::cell_to_string() const
{
  return to_string( pos ) + "," + color + "," + to_string( version );
}

// deserialise a string to populate this cell
void Cell::string_to_cell( const string& str )
{
  // get all the substrings
  vector<string> substrs;
  size_t start = 0;
  size_t end = str.find( ',' );
  while ( end != string::npos ) {
    substrs.push_back( str.substr( start, end - start ) );
    start = end + 1;
    end = str.find( ',', start );
  }
  substrs.push_back( str.substr( start ) );

  // populate Cell struct with error checks
  if ( substrs.size() != 3 ) {
    throw runtime_error( "string_to_cell: invalid string" );
  }

  // pos
  uint64_t val = stoul( substrs[0] );
  if ( val > UINT16_MAX ) {
    throw out_of_range( "string_to_cell: invalid cell position" );
  }
  pos = static_cast<uint16_t>( val );

  // color
  color = substrs[1];

  // version
  version = stoull( substrs[2] );
}

Canvas::Canvas( size_t width, size_t height ) : cells_( width * height ), width_( width ), height_( height ) {}

Cell Canvas::paint_cell( uint16_t pos, const std::string& color )
{
  Cell& cell = cells_.at( pos );

  clock_ += 1;

  cell.pos = pos;
  cell.color = color;
  cell.version = clock_;
  return cell;
}

bool Canvas::apply_update( const Cell& new_cell )
{
  Cell& cur_cell = cells_.at( new_cell.pos );

  clock_ = max( clock_, new_cell.version ) + 1;

  if ( new_cell.version > cur_cell.version
       || ( new_cell.version == cur_cell.version && new_cell.color > cur_cell.color ) ) {
    cur_cell = new_cell;
    return true;
  } else {
    return false;
  }
}

const Cell& Canvas::get_cell(uint16_t pos) const {
  return cells_.at(pos);
}
