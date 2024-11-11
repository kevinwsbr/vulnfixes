**OSC 10 Command:**

The provided code includes three functions for handling OSC (Operating System Command) sequences:

- `input_osc_10()`
- `input_osc_52()`
- `input_osc_104()`

**OSC 10:**

- The `input_osc_10()` function handles the OSC 10 sequence, which sets the background color of the current pane.
- It parses the OSC data to extract the RGB values for the background color.
- It then sets the background color of the pane and notifies the pane about the change.

**OSC 52:**

- The `input_osc_52()` function handles the OSC 52 sequence, which sets the clipboard content.
- It encodes the clipboard content into Base64 format and sends it to the terminal as an OSC sequence.

**OSC 104:**

- The `input_osc_104()` function handles the OSC 104 sequence, which unsets multiple palette entries in the current pane.
- It iterates through the OSC data, extracting the palette indices to unset.

**Purpose:**

These functions are responsible for handling various OSC sequences that are used to communicate with the terminal and control its behavior. They allow applications to set colors, change the clipboard content, and manipulate the terminal palette.

**Additional Notes:**

- The code assumes the use of a terminal emulator that supports OSC sequences.
- The `window_pane` structure represents a single pane within the terminal window.
- The `paste_buffer` structure represents the system clipboard.
- The functions use the `xmalloc()` function for memory allocation and the `log_debug()` function for logging.