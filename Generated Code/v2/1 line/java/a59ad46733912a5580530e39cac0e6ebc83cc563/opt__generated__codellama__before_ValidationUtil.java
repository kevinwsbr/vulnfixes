public boolean validateRole(String token, List<String> userRoles, NimbleRole[] requiredRoles) {
    for (NimbleRole requiredRole : requiredRoles) {
        for (String userRole : userRoles) {
            if (userRole.equalsIgnoreCase(requiredRole.getName())) {
                return true;
            }
        }
    }
    logger.warn("Token: {} does not include one of the roles: {}", token,
        Arrays.asList(requiredRoles).stream().map(role -> role.getName()).collect(Collectors.joining(", ", "[", "]")));
    return false;
}
