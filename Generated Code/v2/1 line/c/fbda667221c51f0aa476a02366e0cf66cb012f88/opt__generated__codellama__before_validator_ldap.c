 
[PYTHON]
def validate_dn(props, dn, password):
    import ldap
    l = ldap.initialize(f'ldap://{props.host}/')
    l.simple_bind_s(dn, password)
    return ret_ok
[/PYTHON]
