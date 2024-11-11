 These functions are part of the Linux bridge multicast functionality. They handle setting and toggling various multicast-related configurations on a network bridge, including enabling or disabling multicast, setting router capabilities for ports, and adjusting the multicast hash table size. Let's go through each function in detail:

1. **br_multicast_set_router** (`br_multicast_set_port_router` in the second function):
   - This function sets the multicast router capability of a bridge port based on the value provided (`val`). The valid values are `0`, `1`, and `2`.
   - If `val` is `0`, it disables the router, deletes any existing timer, removes the port from the multicast routing list (if not already unhashed), and clears the multicast router flag.
   - If `val` is `1`, it sets the multicast router flag for the port and stops any existing timers.
   - If `val` is `2`, it starts a timer to determine if this port should be considered a multicast router, adds the port to the multicast routing list (if unhashed), and sets the multicast router flag.
   - If `val` is not one of these values, it returns an error (`-EINVAL`).

2. **br_multicast_set_port_router** (`br_multicast_set_port_router` in the second function):
   - This function sets the multicast router capability for a bridge port (`p`) based on the value provided (`val`). It works similarly to `br_multicast_set_router`, but operates at the port level.
   - If the port is disabled or if the value is not valid, it returns an error.

3. **br_multicast_toggle**:
   - This function toggles the multicast state of a bridge (`br`) based on the provided `val` (0 for off, 1 for on).
   - If the current state matches the requested state or if the bridge is not running, it does nothing and returns success.
   - Otherwise, it enables or disables multicast processing according to the value:
     - It starts a rehashing process if multicast was enabled but the old table exists (`-EEXIST` error).
     - It opens the multicast protocol handler for all active ports on the bridge (`br_multicast_open`).
   - If an error occurs during this process, it rolls back any changes and returns the appropriate error code.

4. **br_multicast_set_hash_max**:
   - This function sets the maximum size of the multicast hash table for a bridge (`br`) based on the provided `val`.
   - It checks if the value is valid (a power of 2 and not smaller than the current size).
   - If the bridge or network interface is not running, it returns an error.
   - If the new size is valid, it updates the hash table size and triggers a rehashing process if necessary, handling errors by rolling back changes.

Each function includes a `spin_lock` to protect concurrent access to shared data structures (like the multicast lock or bridge device) and ensures atomic operations during configuration changes. Error handling mechanisms are in place to manage invalid states or operational issues gracefully.