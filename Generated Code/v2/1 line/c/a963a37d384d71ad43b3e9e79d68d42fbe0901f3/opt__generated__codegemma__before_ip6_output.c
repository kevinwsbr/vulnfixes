// Push pending frames for a socket
int err = ip6_push_pending_frames(sk);

// Flush pending frames for a socket
ip6_flush_pending_frames(sk);
