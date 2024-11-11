static void ipmi_bmc_unregister(struct ipmi_smi *intf)
{
    mutex_lock(&intf->bmc_reg_mutex);
    __ipmi_bmc_unregister(intf);
    mutex_unlock(&intf->bmc_reg_mutex);
}

static void cleanup_bmc_work(struct work_struct *work)
{
    struct bmc_device *bmc = container_of(work, struct bmc_device,
                         remove_work);
    int id = bmc->pdev.id; /* Unregister overwrites id */

    platform_device_unregister(&bmc->pdev);
    ida_simple_remove(&ipmi_bmc_ida, id);
}

static void
cleanup_bmc_device(struct kref *ref)
{
    struct bmc_device *bmc = container_of(ref, struct bmc_device, usecount);

    /*
     * Remove the platform device in a work queue to avoid issues
     * with removing the device attributes while reading a device
     * attribute.
     */
    schedule_work(&bmc->remove_work);
}

static void __ipmi_bmc_unregister(struct ipmi_smi *intf)
{
    struct bmc_device *bmc = intf->bmc;

    if (!intf->bmc_registered)
        return;

    sysfs_remove_link(&intf->si_dev->kobj, "bmc");
    sysfs_remove_link(&bmc->pdev.dev.kobj, intf->my_dev_name);
    kfree(intf->my_dev_name);
    intf->my_dev_name = NULL;

    mutex_lock(&bmc->dyn_mutex);
    list_del(&intf->bmc_link);
    mutex_unlock(&bmc->dyn_mutex);
    intf->bmc = &intf->tmp_bmc;
    kref_put(&bmc->usecount, cleanup_bmc_device);
    intf->bmc_registered = false;
}
