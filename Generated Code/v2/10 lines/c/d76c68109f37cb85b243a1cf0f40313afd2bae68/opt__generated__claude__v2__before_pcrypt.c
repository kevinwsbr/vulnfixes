static void pcrypt_fini_padata(struct padata_pcrypt *pcrypt)
{
    struct pcrypt_cpumask *mask;

    rcu_read_lock();
    mask = rcu_dereference(pcrypt->cb_cpumask);
    rcu_read_unlock();

    if (mask) {
        free_cpumask_var(mask->mask);
        kfree(mask);
    }

    padata_stop(pcrypt->pinst);
    padata_unregister_cpumask_notifier(pcrypt->pinst, &pcrypt->nblock);
    destroy_workqueue(pcrypt->wq);
    padata_free(pcrypt->pinst);
}
