if (WARN_ON_ONCE(vcpu->mmio_cur_fragment >= KVM_MAX_MMIO_FRAGMENTS))
    return -EINVAL;

frag = &vcpu->mmio_fragments[vcpu->mmio_cur_fragment];
