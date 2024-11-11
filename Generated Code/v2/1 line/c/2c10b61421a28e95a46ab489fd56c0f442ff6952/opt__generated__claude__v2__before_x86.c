static inline void __kvm_set_rflags(struct kvm_vcpu *vcpu, unsigned long rflags)
{
    if (vcpu->guest_debug & KVM_GUESTDBG_SINGLESTEP &&
        kvm_is_linear_rip(vcpu, vcpu->arch.singlestep_rip))
        rflags |= X86_EFLAGS_TF;
    
    // Initialize vcpu->arch.regs before using it
    if (!vcpu->arch.regs) {
        vcpu->arch.regs = kzalloc(sizeof(struct kvm_regs), GFP_KERNEL);
        if (!vcpu->arch.regs) {
            // Handle allocation failure
            return;
        }
    }
    
    static_call(kvm_x86_set_rflags)(vcpu, rflags);
}

void kvm_set_rflags(struct kvm_vcpu *vcpu, unsigned long rflags)
{
    __kvm_set_rflags(vcpu, rflags);
    kvm_make_request(KVM_REQ_EVENT, vcpu);
}
