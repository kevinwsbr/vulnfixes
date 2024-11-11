TEE_Result syscall_cryp_obj_get_info(unsigned long obj, TEE_ObjectInfo *info)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return res;

    return tee_svc_copy_to_user(info, &o->info, sizeof(o->info));
}

TEE_Result syscall_cryp_obj_restrict_usage(unsigned long obj,
            unsigned long usage)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return res;

    o->info.objectUsage &= usage;

    return TEE_SUCCESS;
}

TEE_Result syscall_cryp_obj_get_attr(unsigned long obj, unsigned long attr_id,
            void *buffer, uint64_t *size)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;
    const struct tee_cryp_obj_type_props *type_props;
    int idx;
    const struct attr_ops *ops;
    void *attr;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return TEE_ERROR_ITEM_NOT_FOUND;

    /* Check that the object is initialized */
    if (!(o->info.handleFlags & TEE_HANDLE_FLAG_INITIALIZED))
        return TEE_ERROR_BAD_PARAMETERS;

    /* Check that getting the attribute is allowed */
    if (!(attr_id & TEE_ATTR_BIT_PROTECTED) &&
        !(o->info.objectUsage & TEE_USAGE_EXTRACTABLE))
        return TEE_ERROR_BAD_PARAMETERS;

    type_props = tee_svc_find_type_props(o->info.objectType);
    if (!type_props) {
        /* Unknown object type, "can't happen" */
        return TEE_ERROR_BAD_STATE;
    }

    idx = tee_svc_cryp_obj_find_type_attr_idx(attr_id, type_props);
    if ((idx < 0) || ((o->have_attrs & (1 << idx)) == 0))
        return TEE_ERROR_ITEM_NOT_FOUND;

    ops = attr_ops + type_props->type_attrs[idx].ops_index;
    attr = (uint8_t *)o->attr + type_props->type_attrs[idx].raw_offs;
    return ops->to_user(attr, sess, buffer, size);
}

TEE_Result syscall_cryp_obj_alloc(unsigned long obj_type,
            unsigned long max_key_size, uint32_t *obj)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;

    if (obj_type == TEE_TYPE_DATA)
        return TEE_ERROR_NOT_SUPPORTED;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    o = tee_obj_alloc();
    if (!o)
        return TEE_ERROR_OUT_OF_MEMORY;

    res = tee_obj_set_type(o, obj_type, max_key_size);
    if (res != TEE_SUCCESS) {
        tee_obj_free(o);
        return res;
    }

    tee_obj_add(to_user_ta_ctx(sess->ctx), o);

    res = tee_svc_copy_kaddr_to_uref(obj, o);
    if (res != TEE_SUCCESS)
        tee_obj_close(to_user_ta_ctx(sess->ctx), o);
    return res;
}

TEE_Result syscall_cryp_obj_close(unsigned long obj)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return res;

    /*
     * If it's busy it's used by an operation, a client should never have
     * this handle.
     */
    if (o->busy)
        return TEE_ERROR_ITEM_NOT_FOUND;

    tee_obj_close(to_user_ta_ctx(sess->ctx), o);
    return TEE_SUCCESS;
}

TEE_Result syscall_cryp_obj_reset(unsigned long obj)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return res;

    if ((o->info.handleFlags & TEE_HANDLE_FLAG_PERSISTENT) == 0) {
        tee_obj_attr_clear(o);
        o->info.keySize = 0;
        o->info.objectUsage = TEE_USAGE_DEFAULT;
    } else {
        return TEE_ERROR_BAD_PARAMETERS;
    }

    /* the object is no more initialized */
    o->info.handleFlags &= ~TEE_HANDLE_FLAG_INITIALIZED;

    return TEE_SUCCESS;
}

TEE_Result syscall_cryp_obj_populate(unsigned long obj,
            struct utee_attribute *usr_attrs,
            unsigned long attr_count)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *o;
    const struct tee_cryp_obj_type_props *type_props;
    TEE_Attribute *attrs = NULL;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return res;

    /* Must be a transient object */
    if ((o->info.handleFlags & TEE_HANDLE_FLAG_PERSISTENT) != 0)
        return TEE_ERROR_BAD_PARAMETERS;

    /* Must not be initialized already */
    if ((o->info.handleFlags & TEE_HANDLE_FLAG_INITIALIZED) != 0)
        return TEE_ERROR_BAD_PARAMETERS;

    type_props = tee_svc_find_type_props(o->info.objectType);
    if (!type_props)
        return TEE_ERROR_NOT_IMPLEMENTED;

    size_t alloc_size = 0;

    if (MUL_OVERFLOW(sizeof(TEE_Attribute), attr_count, &alloc_size))
        return TEE_ERROR_OVERFLOW;

    attrs = malloc(alloc_size);
    if (!attrs)
        return TEE_ERROR_OUT_OF_MEMORY;

    res = copy_in_attrs(to_user_ta_ctx(sess->ctx), usr_attrs, attr_count,
                attrs);
    if (res != TEE_SUCCESS)
        goto out;

    res = tee_svc_cryp_check_attr(ATTR_USAGE_POPULATE, type_props,
                      attrs, attr_count);
    if (res != TEE_SUCCESS)
        goto out;

    res = tee_svc_cryp_obj_populate_type(o, type_props, attrs, attr_count);
    if (res == TEE_SUCCESS)
        o->info.handleFlags |= TEE_HANDLE_FLAG_INITIALIZED;

out:
    free(attrs);
    return res;
}

TEE_Result syscall_cryp_obj_copy(unsigned long dst, unsigned long src)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    struct tee_obj *dst_o;
    struct tee_obj *src_o;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(dst), &dst_o);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(src), &src_o);
    if (res != TEE_SUCCESS)
        return res;

    if ((src_o->info.handleFlags & TEE_HANDLE_FLAG_INITIALIZED) == 0)
        return TEE_ERROR_BAD_PARAMETERS;
    if ((dst_o->info.handleFlags & TEE_HANDLE_FLAG_PERSISTENT) != 0)
        return TEE_ERROR_BAD_PARAMETERS;
    if ((dst_o->info.handleFlags & TEE_HANDLE_FLAG_INITIALIZED) != 0)
        return TEE_ERROR_BAD_PARAMETERS;

    res = tee_obj_attr_copy_from(dst_o, src_o);
    if (res != TEE_SUCCESS)
        return res;

    dst_o->info.handleFlags |= TEE_HANDLE_FLAG_INITIALIZED;
    dst_o->info.keySize = src_o->info.keySize;
    dst_o->info.objectUsage = src_o->info.objectUsage;
    return TEE_SUCCESS;
}

TEE_Result syscall_obj_generate_key(unsigned long obj, unsigned long key_size,
            const struct utee_attribute *usr_params,
            unsigned long param_count)
{
    TEE_Result res;
    struct tee_ta_session *sess;
    const struct tee_cryp_obj_type_props *type_props;
    struct tee_obj *o;
    struct tee_cryp_obj_secret *key;
    size_t byte_size;
    TEE_Attribute *params = NULL;

    res = tee_ta_get_current_session(&sess);
    if (res != TEE_SUCCESS)
        return res;

    res = tee_obj_get(to_user_ta_ctx(sess->ctx),
              tee_svc_uref_to_vaddr(obj), &o);
    if (res != TEE_SUCCESS)
        return res;

    /* Must be a transient object */
    if ((o->info.handleFlags & TEE_HANDLE_FLAG_PERSISTENT) != 0)
        return TEE_ERROR_BAD_STATE;

    /* Must not be initialized already */
    if ((o->info.handleFlags & TEE_HANDLE_FLAG_INITIALIZED) != 0)
        return TEE_ERROR_BAD_STATE;

    /* Find description of object */
    type_props = tee_svc_find_type_props(o->info.objectType);
    if (!type_props)
        return TEE_ERROR_NOT_SUPPORTED;

    /* Check that maxKeySize follows restrictions */
    if (key_size % type_props->quanta != 0)
        return TEE_ERROR_NOT_SUPPORTED;
    if (key_size < type_props->min_size)
        return TEE_ERROR_NOT_SUPPORTED;
    if (key_size > type_props->max_size)
        return TEE_ERROR_NOT_SUPPORTED;

    params = malloc(sizeof(TEE_Attribute) * param_count);
    if (!params)
        return TEE_ERROR_OUT_OF_MEMORY;
    res = copy_in_attrs(to_user_ta_ctx(sess->ctx), usr_params, param_count,
                params);
    if (res != TEE_SUCCESS)
        goto out;

    res = tee_svc_cryp_check_attr(ATTR_USAGE_GENERATE_KEY, type_props,
                      params, param_count);
    if (res != TEE_SUCCESS)
        goto out;

    switch (o->info.objectType) {
    case TEE_TYPE_AES:
    case TEE_TYPE_DES:
    case TEE_TYPE_DES3:
    case TEE_TYPE_HMAC_MD5:
    case TEE_TYPE_HMAC_SHA1:
    case TEE_TYPE_HMAC_SHA224:
    case TEE_TYPE_HMAC_SHA256:
    case TEE_TYPE_HMAC_SHA384:
    case TEE_TYPE_HMAC_SHA512:
    case TEE_TYPE_GENERIC_SECRET:
        byte_size = key_size / 8;

        /*
         * We have to do it like this because the parity bits aren't
         * counted when telling the size of the key in bits.
         */
        if (o->info.objectType == TEE_TYPE_DES ||
            o->info.objectType == TEE_TYPE_DES3) {
            byte_size = (key_size + key_size / 7) / 8;
        }

        key = (struct tee_cryp_obj_secret *)o->attr;
        if (byte_size > key->alloc_size) {
            res = TEE_ERROR_EXCESS_DATA;
            goto out;
        }

        res = crypto_rng_read((void *)(key + 1), byte_size);
        if (res != TEE_SUCCESS)
            goto out;

        key->key_size = byte_size;

        /* Set bits for all known attributes for this object type */
        o->have_attrs = (1 << type_props->num_type_attrs) - 1;

        break;

    case TEE_TYPE_RSA_KEYPAIR:
        res = tee_svc_obj_generate_key_rsa(o, type_props, key_size,
                           params, param_count);
        if (res != TEE_SUCCESS)
            goto out;
        break;

    case TEE_TYPE_DSA_KEYPAIR:
        res = tee_svc_obj_generate_key_dsa(o, type_props, key_size);
        if (res != TEE_SUCCESS)
            goto out;
        break;

    case TEE_TYPE_DH_KEYPAIR:
        res = tee_svc_obj_generate_key_dh(o, type_props, key_size,
                          params, param_count);
        if (res != TEE_SUCCESS)
            goto out;
        break;

    case TEE_TYPE_ECDSA_KEYPAIR:
    case TEE_TYPE_ECDH_KEYPAIR:
        res = tee_svc_obj_generate_key_ecc(o, type_props, key_size,
                          params, param_count);
        if (res != TEE_SUCCESS)
            goto out;
        break;

    default:
        res = TEE_ERROR_BAD_FORMAT;
    }

out:
    free(params);
    if (res == TEE_SUCCESS) {
        o->info.keySize = key_size;
        o->info.handleFlags |= TEE_HANDLE_FLAG_INITIALIZED;
    }
    return res;
}
