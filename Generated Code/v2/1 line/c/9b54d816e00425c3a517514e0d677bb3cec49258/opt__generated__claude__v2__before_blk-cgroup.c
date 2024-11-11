/**
 * blkg_free - free a blkg
 * @blkg: blkg to free
 *
 * Free @blkg which may be partially allocated.
 */
static void blkg_free(struct blkcg_gq *blkg)
{
    int i;

    if (!blkg)
        return;

    for (i = 0; i < BLKCG_MAX_POLS; i++) {
        if (blkg->pd[i]) {
            blkcg_policy[i]->pd_free_fn(blkg->pd[i]);
            blkg->pd[i] = NULL;  // Set to NULL after freeing
        }
    }

    if (blkg->blkcg != &blkcg_root)
        blk_exit_rl(&blkg->rl);

    blkg_rwstat_exit(&blkg->stat_ios);
    blkg_rwstat_exit(&blkg->stat_bytes);
    kfree(blkg);
}

/**
 * blkcg_deactivate_policy - deactivate a blkcg policy on a request_queue
 * @q: request_queue of interest
 * @pol: blkcg policy to deactivate
 *
 * Deactivate @pol on @q.  Follows the same synchronization rules as
 * blkcg_activate_policy().
 */
void blkcg_deactivate_policy(struct request_queue *q,
                             const struct blkcg_policy *pol)
{
    struct blkcg_gq *blkg;

    if (!blkcg_policy_enabled(q, pol))
        return;

    if (q->mq_ops)
        blk_mq_freeze_queue(q);
    else
        blk_queue_bypass_start(q);

    spin_lock_irq(q->queue_lock);

    __clear_bit(pol->plid, q->blkcg_pols);

    list_for_each_entry(blkg, &q->blkg_list, q_node) {
        /* grab blkcg lock too while removing @pd from @blkg */
        spin_lock(&blkg->blkcg->lock);

        if (blkg->pd[pol->plid]) {
            if (pol->pd_offline_fn)
                pol->pd_offline_fn(blkg->pd[pol->plid]);
            pol->pd_free_fn(blkg->pd[pol->plid]);
            blkg->pd[pol->plid] = NULL;  // Set to NULL after freeing
        }

        spin_unlock(&blkg->blkcg->lock);
    }

    spin_unlock_irq(q->queue_lock);

    if (q->mq_ops)
        blk_mq_unfreeze_queue(q);
    else
        blk_queue_bypass_end(q);
}
