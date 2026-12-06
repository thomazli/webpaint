#pragma once

#include "canvas.hh"

#include <cstddef>
#include <cstdint>
#include <string>
#include <termios.h>

// what user asked for with one keypress
struct UserInput
{
  enum class Type : std::uint8_t
  {
    None,  // no key, or a key that only moved the cursor / changed the brush
    Paint, // paint `pos` with `color`
    Quit,
  };

  Type type { Type::None };
  uint16_t pos {};
  std::string color {};
};

class TerminalUI
{
public:
  TerminalUI( size_t width, size_t height );
  ~TerminalUI();

  TerminalUI( const TerminalUI& ) = delete;
  TerminalUI& operator=( const TerminalUI& ) = delete;
  TerminalUI( TerminalUI&& ) = delete;
  TerminalUI& operator=( TerminalUI&& ) = delete;

  // redraw canvas and the cursor.
  void render( const Canvas& canvas ) const;

  // read one keypress (waits at most ~100 ms) and turn it into an action.
  UserInput get_input();

  // file descriptor to poll() for keyboard input.
  static int input_fd();

private:
  size_t width_;
  size_t height_;
  size_t cursor_x_ {};
  size_t cursor_y_ {};
  size_t color_index_ {};
  termios orig_termios_ {};

  static int read_key();
};