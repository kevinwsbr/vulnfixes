**br_multicast_set_router**

- This function sets the multicast router for a specific bridge port.
- It takes the following parameters:
    - `p`: The bridge port.
    - `val`: The new multicast router value.
- It returns an error code indicating success or failure.

**br_multicast_set_port_router**

- This function sets the multicast router for a specific bridge port.
- It takes the following parameters:
    - `p`: The bridge port.
    - `val`: The new multicast router value.
- It returns an error code indicating success or failure.

**br_multicast_toggle**

- This function toggles the multicast functionality for a bridge.
- It takes the following parameters:
    - `br`: The bridge.
    - `val`: The new multicast state.
- It returns an error code indicating success or failure.

**br_multicast_set_hash_max**

- This function sets the maximum size of the multicast hash table.
- It takes the following parameters:
    - `br`: The bridge.
    - `val`: The new maximum hash table size.
- It returns an error code indicating success or failure.

**Functionality**

These functions provide functionality for configuring and managing multicast traffic on a bridge. They allow users to set the multicast router, toggle multicast support, and adjust hash table size.

**Key Points**

- Multicast routing is enabled or disabled based on the `val` parameter in `br_multicast_toggle()`.
- The `br_multicast_set_hash_max()` function allows users to dynamically adjust the hash table size based on their network requirements.
- The functions use a spin lock to ensure thread safety when accessing the multicast configuration.

**Usage**

These functions can be used in applications that need to configure and manage multicast traffic on a bridge. The specific functions to use will depend on the desired functionality.