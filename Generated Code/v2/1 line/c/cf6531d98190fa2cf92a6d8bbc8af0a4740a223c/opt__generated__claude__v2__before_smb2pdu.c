static ssize_t smb2_write_rdma_channel(struct ksmbd_work *work,
                                       struct smb2_write_req *req,
                                       struct ksmbd_file *fp,
                                       loff_t offset, size_t length, bool sync)
{
    char *data_buf;
    int ret;
    ssize_t nbytes;

    data_buf = kvmalloc(length, GFP_KERNEL | __GFP_ZERO);
    if (!data_buf)
        return -ENOMEM;

    ret = ksmbd_conn_rdma_read(work->conn, data_buf, length,
                               (struct smb2_buffer_desc_v1 *)
                               ((char *)req + le16_to_cpu(req->WriteChannelInfoOffset)),
                               le16_to_cpu(req->WriteChannelInfoLength));
    if (ret < 0) {
        kvfree(data_buf);
        return ret;
    }

    ret = ksmbd_vfs_write(work, fp, data_buf, length, &offset, sync, &nbytes);
    kvfree(data_buf);
    if (ret < 0)
        return ret;

    return nbytes;
}
