exit:
    usb_set_intfdata(interface, NULL);

    if (priv) {
        kfree(priv->fw_data);
        mutex_destroy(&priv->usb_buf_mutex);
        mutex_destroy(&priv->h2c_mutex);
    }
    usb_put_dev(udev);

    ieee80211_free_hw(hw);

    return ret;
