// raw-mode and escape-seq parts adapted from
// https://viewsourcecode.org/snaptoken/kilo/02.enteringRawMode.html

#include "terminal_ui.hh"

#include <array>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string_view>
#include <sys/ioctl.h>
#include <unistd.h>

using namespace std;

namespace {

constexpr int CTRL_KEY( char k )
{
  return k & 0x1f;
}

enum Key : int
{
  NO_KEY = -1,
  ARROW_LEFT = 1000,
  ARROW_RIGHT,
  ARROW_UP,
  ARROW_DOWN,
};

struct PaletteEntry
{
  string_view name;
  string_view bg_code; // SGR background code
};

// Brush colors, in the order `r` cycles through them.
constexpr array<PaletteEntry, 8> PALETTE { {
  { .name = "red", .bg_code = "41" },
  { .name = "green", .bg_code = "42" },
  { .name = "yellow", .bg_code = "43" },
  { .name = "blue", .bg_code = "44" },
  { .name = "magenta", .bg_code = "45" },
  { .name = "cyan", .bg_code = "46" },
  { .name = "white", .bg_code = "47" },
  { .name = "black", .bg_code = "40" },
} };

constexpr string_view DEFAULT_BG = "49"; // unpainted / erased cells

string_view bg_code( const string& color )
{
  for ( const auto& entry : PALETTE ) {
    if ( entry.name == color ) {
      return entry.bg_code;
    }
  }
  return DEFAULT_BG;
}

void fail( const string& what )
{
  throw runtime_error( what + ": " + strerror( errno ) );
}

void write_all( string_view data )
{
  while ( !data.empty() ) {
    const ssize_t n = ::write( STDOUT_FILENO, data.data(), data.size() );
    if ( n < 0 ) {
      if ( errno == EINTR ) {
        continue;
      }
      fail( "write" );
    }
    data.remove_prefix( static_cast<size_t>( n ) );
  }
}

string move_to( size_t row, size_t col ) // 0-based
{
  return "\x1b[" + to_string( row + 1 ) + ";" + to_string( col + 1 ) + "H";
}

} // namespace

TerminalUI::TerminalUI( size_t width, size_t height ) : width_( width ), height_( height )
{
  if ( width_ == 0 || height_ == 0 ) {
    throw invalid_argument( "TerminalUI: empty canvas" );
  }

  if ( tcgetattr( STDIN_FILENO, &orig_termios_ ) == -1 ) {
    fail( "tcgetattr (is stdin a terminal?)" );
  }

  termios raw = orig_termios_;
  raw.c_iflag &= ~( BRKINT | ICRNL | INPCK | ISTRIP | IXON );
  raw.c_oflag &= ~( OPOST );
  raw.c_cflag |= ( CS8 );
  raw.c_lflag &= ~( ECHO | ICANON | IEXTEN | ISIG ); // ISIG invalidates Ctrl-C / Ctrl-Z termination
  raw.c_cc[VMIN] = 0;                                // read() returns after at most VTIME
  raw.c_cc[VTIME] = 1;                               // vtime is in units of 100ms

  if ( tcsetattr( STDIN_FILENO, TCSAFLUSH, &raw ) == -1 ) {
    fail( "tcsetattr" );
  }

  write_all( "\x1b[2J\x1b[H" ); // clear once, render() then only overwrites (reduce flickering)
}

TerminalUI::~TerminalUI()
{
  const string_view reset = "\x1b[0m\x1b[2J\x1b[H\x1b[?25h";
  if ( ::write( STDOUT_FILENO, reset.data(), reset.size() ) < 0 ) {
    // do nothing
  }
  tcsetattr( STDIN_FILENO, TCSAFLUSH, &orig_termios_ );
}

int TerminalUI::input_fd()
{
  return STDIN_FILENO;
}

void TerminalUI::render( const Canvas& canvas ) const
{
  string out;
  out.reserve( ( width_ * height_ * 2 ) + 256 );

  out += "\x1b[?25l"; // hide cursor while drawing
  out += "\x1b[H";

  // one space char per cell, colored by its background. Only use color code when it changes.
  for ( size_t y = 0; y < height_; y++ ) {
    string_view current {};
    for ( size_t x = 0; x < width_; x++ ) {
      const Cell& cell = canvas.get_cell( static_cast<uint16_t>( ( y * width_ ) + x ) );
      const string_view code = bg_code( cell.color );
      if ( code != current ) {
        out += "\x1b[";
        out += code;
        out += 'm';
        current = code;
      }
      out += ' ';
    }
    out += "\x1b[0m";
    if ( y + 1 < height_ ) {
      out += "\r\n"; // OPOST is off, so needs \r to carriage return
    }
  }

  out += move_to( cursor_y_, cursor_x_ );
  out += "\x1b[?25h"; // show cursor

  write_all( out );
}

int TerminalUI::read_key()
{
  char c {};
  const ssize_t n = ::read( STDIN_FILENO, &c, 1 );
  if ( n == -1 && errno != EAGAIN && errno != EINTR ) {
    fail( "read" );
  }
  if ( n != 1 ) {
    return NO_KEY; // timed out
  }

  if ( c != '\x1b' ) {
    return static_cast<unsigned char>( c );
  }

  // Escape sequence: ESC [ A  or  ESC O A (application cursor mode)
  array<char, 2> seq {};
  if ( ::read( STDIN_FILENO, seq.data(), 1 ) != 1 || ::read( STDIN_FILENO, &seq[1], 1 ) != 1 ) {
    return '\x1b';
  }
  if ( seq[0] == '[' || seq[0] == 'O' ) {
    switch ( seq[1] ) {
      case 'A':
        return ARROW_UP;
      case 'B':
        return ARROW_DOWN;
      case 'C':
        return ARROW_RIGHT;
      case 'D':
        return ARROW_LEFT;
      default:
        break;
    }
  }
  return '\x1b';
}

UserInput TerminalUI::get_input()
{
  UserInput input;
  const auto pos = static_cast<uint16_t>( ( cursor_y_ * width_ ) + cursor_x_ );

  switch ( read_key() ) {
    case CTRL_KEY( 'q' ):
    case CTRL_KEY( 'c' ):
    case 'q':
      input.type = UserInput::Type::Quit;
      break;

    case ARROW_UP:
    case 'k':
      if ( cursor_y_ > 0 ) {
        cursor_y_--;
      }
      break;
    case ARROW_DOWN:
    case 'j':
      if ( cursor_y_ + 1 < height_ ) {
        cursor_y_++;
      }
      break;
    case ARROW_LEFT:
    case 'h':
      if ( cursor_x_ > 0 ) {
        cursor_x_--;
      }
      break;
    case ARROW_RIGHT:
    case 'l':
      if ( cursor_x_ + 1 < width_ ) {
        cursor_x_++;
      }
      break;

    case ' ':
      input.type = UserInput::Type::Paint;
      input.pos = pos;
      input.color = string( PALETTE.at( color_index_ ).name );
      break;
    case 'x':
      input.type = UserInput::Type::Paint;
      input.pos = pos;
      input.color = ""; // unpainted
      break;
    case 'r':
      color_index_ = ( color_index_ + 1 ) % PALETTE.size();
      break;

    default:
      break;
  }

  return input;
}