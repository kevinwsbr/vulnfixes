 The provided code is a part of a larger program that appears to handle the Compression Control Protocol (CCP) for PPP (Point-to-Point Protocol). The `handle_ccp` function handles incoming CCP packets, while the `show_time` function prints time information.

Here's a summary of what each function does:

1. `handle_ccp(cp, dp, len)`: This function processes incoming CCP packets. It takes three arguments: `cp` (a pointer to a packet structure), `dp` (a pointer to the data in the packet), and `len` (the length of the packet). The function checks if the packet is valid and then handles it based on its code (CONFACK, CONFNAK, CONFREJ, or RESETACK). It updates the compression state accordingly.

2. `show_time(f, c)`: This function prints time information. It takes two arguments: `f` (a file pointer), and `c` (a code indicating the type of time information to print). The function reads data from the file and calculates a timestamp or duration based on the value of `c`. If `abs_times` is true, it prints an absolute time; otherwise, it prints a relative time.

The code also defines a list of compressors that are supported (currently only BSD Compress and Deflate). These compressors can be enabled or disabled by defining appropriate preprocessor macros (DO_BSD_COMPRESS and DO_DEFLATE).