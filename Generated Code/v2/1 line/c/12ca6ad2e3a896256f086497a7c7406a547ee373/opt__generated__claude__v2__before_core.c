static int perf_release(struct inode *inode, struct file *file)
{
    struct perf_event *event = file->private_data;
    
    // Add a check to ensure event is not NULL before using it
    if (event) {
        put_event(event);
    }
    
    return 0;
}
