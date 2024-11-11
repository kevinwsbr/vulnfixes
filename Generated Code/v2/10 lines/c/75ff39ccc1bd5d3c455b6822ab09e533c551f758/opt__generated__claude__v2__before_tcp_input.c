// Removed this line that logged IP address and port
pr_drop_req(req, ntohs(tcp_hdr(skb)->source), rsk_ops->family);
