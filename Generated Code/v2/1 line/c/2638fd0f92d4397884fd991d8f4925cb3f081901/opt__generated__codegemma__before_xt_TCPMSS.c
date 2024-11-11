iptables -t mangle -A PREROUTING -p tcp --dport 80 -j TCPMSS --mss 1400 --clamp-pmtu
