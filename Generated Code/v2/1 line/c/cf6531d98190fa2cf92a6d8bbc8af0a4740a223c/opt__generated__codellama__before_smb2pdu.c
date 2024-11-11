[PYTHON]
def ksmbd_crypt_message(conn, iov, nvec, encrypt):
    pass

def smb3_decrypt_req(work):
    conn = work.conn
    buf = work.request_buf
    pdu_length = get_rfc1002_len(buf)
    trhdr = smb2_get_msg(buf)
    if (pdu_length < sizeof(struct smb2_transform_hdr)) or (pdu_length - sizeof(struct smb2_transform_hdr) < le32_to_cpu(trhdr.OriginalMessageSize)):
        pr_err("Transform message is too small (%u)\n", pdu_length)
        return -ECONNABORTED
    sess = ksmbd_session_lookup_all(conn, le64_to_cpu(trhdr.SessionId))
    if not sess:
        pr_err("invalid session id(%llx) in transform header\n", le64_to_cpu(trhdr.SessionId))
        return -ECONNABORTED
    iov[0].iov_base = buf
    iov[0].iov_len = sizeof(struct smb2_transform_hdr) + 4
    iov[1].iov_base = buf + sizeof(struct smb2_transform_hdr) + 4
    iov[1].iov_len = pdu_length - sizeof(struct smb2_transform_hdr) - 4
    rc = ksmbd_crypt_message(conn, iov, 2, 0)
    if rc:
        return rc
    memmove(buf + 4, iov[1].iov_base, pdu_length - sizeof(struct smb2_transform_hdr))
    *(uint32_t *)buf = cpu_to_be32(pdu_length - sizeof(struct smb2_transform_hdr))

def smb3_11_final_sess_setup_resp(work):
    conn = work.conn
    rsp = smb2_get_msg(work.response_buf)
    if conn.dialect < SMB30_PROT_ID:
        return False
    if work.next_smb2_rcv_hdr_off:
        rsp = ksmbd_resp_buf_next(work)
    if (rsp.Command == SMB2_SESSION_SETUP_HE) and (rsp.Status == STATUS_SUCCESS):
        return True
    return False
[/PYTHON]
