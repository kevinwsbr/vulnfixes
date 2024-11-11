public Claims validateToken(String token) throws AuthenticationException {
    try {
        RsaKeyUtil rsaKeyUtil = new RsaKeyUtil();
        PublicKey publicKey = rsaKeyUtil.fromPemEncoded(keycloakPublicKey);

        // Validate token issuer to prevent spoofing attacks
        String expectedIssuer = "nimble.com";
        String issuer = Jwts.parser().setSigningKey(publicKey).parseJws(token.replace("Bearer ", "")).getBody().getIssuer();

        if (!issuer.equals(expectedIssuer)) {
            throw new AuthenticationException("Token issuer does not match expected value");
        }

        return Jwts.parser().setSigningKey(publicKey).parseJws(token.replace("Bearer ", "")).getBody();
    } catch (Exception e){
        throw new AuthenticationException(String.format("Failed to check user authorization for token: %s", token), e);
    }
}
