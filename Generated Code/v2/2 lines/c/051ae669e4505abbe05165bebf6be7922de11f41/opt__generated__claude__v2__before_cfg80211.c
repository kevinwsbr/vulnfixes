static int wilc_wfi_cfg_allocate_wpa_entry(struct wilc_priv *priv, u8 idx)
{
    if (idx >= WILC_MAX_NUM_PMKIDS)
        return -EINVAL;

    if (!priv->wilc_gtk[idx]) {
        priv->wilc_gtk[idx] = kzalloc(sizeof(*priv->wilc_gtk[idx]),
                          GFP_KERNEL);
        if (!priv->wilc_gtk[idx])
            return -ENOMEM;
    }

    if (!priv->wilc_ptk[idx]) {
        priv->wilc_ptk[idx] = kzalloc(sizeof(*priv->wilc_ptk[idx]),
                          GFP_KERNEL);
        if (!priv->wilc_ptk[idx])
            return -ENOMEM;
    }

    return 0;
}

static int wilc_wfi_cfg_allocate_wpa_igtk_entry(struct wilc_priv *priv, u8 idx)
{
    if (idx < 4 || idx >= WILC_MAX_NUM_PMKIDS + 4)
        return -EINVAL;

    idx -= 4;
    if (!priv->wilc_igtk[idx]) {
        priv->wilc_igtk[idx] = kzalloc(sizeof(*priv->wilc_igtk[idx]),
                           GFP_KERNEL);
        if (!priv->wilc_igtk[idx])
            return -ENOMEM;
    }
    return 0;
}
