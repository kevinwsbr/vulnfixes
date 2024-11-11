validator_ldap {
    basedn "ou=users,dc=example,dc=com";
    filter "${user} = ${user}";
    validate_dn "/path/to/validate_dn.sh";
}
