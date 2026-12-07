`webpaint`: real-time collaborative painting over TCP!
====================================================

# Usage
Run `./webpaint server` or `./webpaint client <peer address>` (from `./build/apps`).

Use the arrow keys (or <kbd>hjkl</kbd>) to move the cursor, space (or <kbd>x</kbd> to paint current cell), <kbd>r</kbd> to rotate through the available colors, and <kbd>q</kbd> to quit the program.

# Design
- `Canvas` handles the internal state of the drawing surface. You can call `paint_cell()` to paint a cell on the canvas with the desired color locally, or use `apply_update()` to merge a received cell update to your own board. 
- `Network` maintains all the TCP connections with all peers, and supports `broadcast_update()` to send a cell update message to all peers and `receive_updates()` to get the received cell updates.
- `TerminalUI` draws the internal canvas on the terminal screen, and handles user input from the keyboard.

# Build from source
These labs are open to the public under the (friendly, but also mandatory)
condition that to preserve their value as a teaching tool, solutions not
be posted publicly by anybody.

Website: https://cs144.stanford.edu

Before setting up build system, copy your own `/src` folder into the root directory of the repo.
Also copy your `ip_raw.cc` and `webget.cc` implementations into `/apps/`.

To set up the build system: `cmake -S . -B build`

To compile: `cmake --build build --target webpaint`

---

For testing the rest of the imp system/development:

To run some tests (most tests are only available after pushing to the Stanford server): `cmake --build build --target check[checkpoint_num]`

or `cmake --build build --target test`

To run speed benchmarks: `cmake --build build --target speed`

To run clang-tidy (which suggests improvements): `cmake --build build --target tidy`

To format code: `cmake --build build --target format`
