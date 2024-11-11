/*
 * This routine is called when we receive a TCP packet that
 * could be a SYN-ACK to our SYN for an open_request.
 */
int tcp_check_req(struct sock *sk, struct sk_buff *skb,
		  struct request_sock *req,
		  bool fastopen)
{
	struct tcp_options_received tmp_opt;
	struct tcp_sock *tp = tcp_sk(sk);
	const struct tcphdr *th = tcp_hdr(skb);
	__u32 flg = tcp_flag_word(th) & (TCP_FLAG_RST|TCP_FLAG_SYN|TCP_FLAG_ACK);
	bool paws_reject = false;
	bool own_req;

	tmp_opt.saw_tstamp = 0;
	if (th->doff > (sizeof(struct tcphdr) >> 2)) {
		tcp_parse_options(skb, &tmp_opt, 0, NULL);

		if (tmp_opt.saw_tstamp) {
			tmp_opt.ts_recent = req->ts_recent;
			/* We do not store true stamp, but it is not required,
			 * it can be estimated (approximately)
			 * from another data.
			 */
			tmp_opt.ts_recent_stamp = get_seconds() - ((TCP_TIMEOUT_INIT/HZ)<<req->num_timeout);
			paws_reject = tcp_paws_reject(&tmp_opt, th->rst);
		}
	}

	/* Check for pure retransmitted SYN. */
	if (TCP_SKB_CB(skb)->seq == tcp_rsk(req)->rcv_isn &&
	    flg == TCP_FLAG_SYN &&
	    !paws_reject) {
		/*
		 * RFC793 draws (Incorrectly! It was fixed in RFC1122)
		 * this case on figure 6 and figure 8, but formal
		 * protocol description says NOTHING.
		 * To be more exact, it says that we should send ACK,
		 * because this segment (at least, if it has no data)
		 * is out of window.
		 *
		 *  CONCLUSION: RFC793 (even with RFC1122) DOES NOT
		 *  describe SYN-RECV state. All the description
		 *  is wrong, we cannot believe to it and should
		 *  rely only on common sense and implementation
		 *  experience.
		 *
		 * Enforce "SYN-ACK" according to figure 8, figure 6
		 * of RFC793, fixed by RFC1122.
		 */
		req->rsk_ops->rtx_syn_ack(sk, req);
		return 1;
	}

	/* Further reproduces section "SEGMENT ARRIVES"
	   for state SYN-RECEIVED of RFC793.
	   It is broken, however, it does not work only
	   when SYNs are crossed.

	   You would think that SYN crossing is impossible here, since
	   we should have a SYN_SENT socket (from connect()) on our end,
	   but this is not true if the crossed SYNs were sent to both
	   ends by a malicious third party.  We must defend against this,
	   and to do that we first verify the ACK (as per RFC793, page
	   36) and reset if it is invalid.  Is this a true full defense?
	   To convince ourselves, let's consider a way in which the ACK
	   test can still pass in this 'malicious crossed SYNs' case.
	   Malicious sender sends identical SYNs (and thus identical sequence
	   numbers) to both A and B:

		A: gets SYN, seq=7
		B: gets SYN, seq=7

	   By our good fortune, both A and B select the same initial
	   send sequence number of 200. So we have:

		A: sends SYN|ACK, seq=200, ack_seq=8
		B: sends SYN|ACK, seq=200, ack_seq=8

	   So without any further protection, A will think that its
	   SYN|ACK was acked by B, and vice versa.  Each will consider
	   the other to be established, B will try to do a fast-open,
	   A will allow data to flow on the socket, and the only result
	   is chaos (but not malicious chaos).  To prevent this, we
	   require the following test:
	 */

	if (flg == TCP_FLAG_SYN) {
		/* Unexpected SYN, reset and drop. */
		goto reset_and_undo;
	} else if (flg == (TCP_FLAG_SYN|TCP_FLAG_ACK)) {
		if (!after(TCP_SKB_CB(skb)->ack_seq, tcp_rsk(req)->snt_isn)) {
			/* Broken TCP implementation or spoofing attack.
			 * Pretend that we received this packet later,
			 * when we will have correct ISN in SYN-SENT.
			 */
			return 1;
		}
	} else if (th->ack) {
		/* Our SYN-ACK was not acknowledged
		 * or ACK is partial.
		 */
		if (!after(TCP_SKB_CB(skb)->ack_seq, tcp_rsk(req)->snt_isn) ||
		    before(TCP_SKB_CB(skb)->ack_seq, tcp_rsk(req)->snt_isn + 1))
			return 1;
	}

	/* RFC1323: H1. Apply PAWS check first. */
	if (paws_reject) {
		if (!th->rst) {
			req->rsk_ops->send_ack(sk, skb, req);
			return 1;
		}
		/* Broken case, pretend that it was ACK. */
		flg |= TCP_FLAG_ACK;
	}

	/* Now check sequence number */
	if (flg & TCP_FLAG_ACK) {
		/* RFC793, page 41: "In all states except SYN-SENT, all reset
		 * (RST) segments are validated by checking their SEQ-fields."
		 * And page 46: "If an incoming segment is not acceptable,
		 * an acknowledgment should be sent in reply (unless the RST
		 * bit is set, if so drop the segment and return)".
		 */
		if (th->rst) {
			if (TCP_SKB_CB(skb)->seq == tcp_rsk(req)->rcv_nxt)
				return 1;

			req->rsk_ops->send_ack(sk, skb, req);
			return 1;
		}
		if (TCP_SKB_CB(skb)->seq == tcp_rsk(req)->rcv_nxt) {
			/* Ack matches the SYN we sent. */
			if (tmp_opt.saw_tstamp && !after(TCP_SKB_CB(skb)->seq, tcp_rsk(req)->rcv_nxt)) {
				req->ts_recent = tmp_opt.rcv_tsval;
				req->ts_recent_stamp = get_seconds();
			}
			/* RFC1323: The window in SYN_SENT state is
			 * never scaled.
			 */
			tp->snd_wnd = ntohs(th->window);
			tcp_ecn_rcv_synack(tp, th);
		} else {
			/* Segment sequence number does not match. */
			req->rsk_ops->send_ack(sk, skb, req);
			return 1;
		}
	} else {
		/* We have already sent a SYN-ACK, receiving a pure SYN
		 * is bogus.
		 */
		goto reset_and_undo;
	}

	/* OK, ACK is valid, create big socket and
	 * feed this segment to it. It will repeat all
	 * the tests. THIS SEGMENT MUST MOVE SOCKET TO
	 * ESTABLISHED STATE. If it will be dropped after
	 * socket is created, wait for troubles.
	 */
	own_req = inet_ehash_nolisten(req, NULL);
	if (!own_req)
		return 1;

	if (fastopen) {
		sk = req->sk;
		tcp_rsk(req)->rcv_nxt = TCP_SKB_CB(skb)->seq;
	} else {
		sk = tcp_create_openreq_child(sk, req, skb);
		if (!sk)
			goto reset_and_undo;

		if (tcp_sk(sk)->rx_opt.saw_tstamp) {
			tcp_sk(sk)->rx_opt.ts_recent	= tmp_opt.rcv_tsval;
			tcp_sk(sk)->rx_opt.ts_recent_stamp = get_seconds();
			tcp_sk(sk)->tcp_header_len =
				sizeof(struct tcphdr) + TCPOLEN_TSTAMP_ALIGNED;
		}
	}

	if (fastopen) {
		tcp_sk(sk)->copied_seq = tcp_rsk(req)->rcv_nxt;
		tcp_sk(sk)->rcv_nxt = tcp_rsk(req)->rcv_nxt;
	}
	tcp_sk(sk)->rcv_wup = tcp_sk(sk)->rcv_nxt;
	__inet_csk_reqsk_queue_unlink(req, sk);
	sk_setup_caps(sk, dst);

	tcp_init_buffer_space(sk);

	if (fastopen) {
		tcp_sk(sk)->rcv_nxt = TCP_SKB_CB(skb)->seq + 1;
		sk->sk_data_ready(sk);
	} else {
		tcp_init_metrics(sk);
	}

	if (!sock_flag(sk, SOCK_DEAD)) {
		sk->sk_state_change(sk);
		sk_wake_async(sk, SOCK_WAKE_IO, POLL_OUT);
	}
	return 0;

reset_and_undo:
	req->rsk_ops->send_reset(sk, skb);
	inet_csk_reqsk_queue_drop(sk, req);
	return 1;
}
EXPORT_SYMBOL(tcp_check_req);
