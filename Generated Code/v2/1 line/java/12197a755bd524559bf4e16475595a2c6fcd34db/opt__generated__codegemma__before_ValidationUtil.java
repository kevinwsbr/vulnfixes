public Claims validateToken(String token) throws AuthenticationException {
    try {
        RsaKeyUtil rsaKeyUtil = new RsaKeyUtil();
        PublicKey publicKey = rsaKeyUtil.fromPemEncoded(keycloakPublicKey);

        Claims claims = (Claims) Jwts.parser().setSigningKey(publicKey).parse(token.replace("Bearer ", "")).getBody();

        // Validate the issuer of the token
        String issuer = claims.getIssuer();
        if (!issuer.equals("your_issuer")) {
            throw new AuthenticationException("Invalid issuer in token");
        }

        return claims;
    } catch (Exception e){
        throw new AuthenticationException(String.format("Failed to check user authorization for token: %s", token), e);
    }
}
