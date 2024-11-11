/*
 * Queue control via timer control port:
 * this function is exported as a callback of timer port.
 */
int snd_seq_control_queue(struct snd_seq_event *ev, int atomic, int hop)
{
    struct snd_seq_queue *q;

    if (snd_BUG_ON(!ev))
        return -EINVAL;
    q = queueptr(ev->data.queue.queue);

    if (q == NULL)
        return -EINVAL;

    mutex_lock(&q->timer_mutex);

    if (!queue_access_lock(q, ev->source.client)) {
        mutex_unlock(&q->timer_mutex);
        queuefree(q);
        return -EPERM;
    }

    snd_seq_queue_process_event(q, ev, atomic, hop);

    queue_access_unlock(q);
    mutex_unlock(&q->timer_mutex);
    queuefree(q);
    return 0;
}
