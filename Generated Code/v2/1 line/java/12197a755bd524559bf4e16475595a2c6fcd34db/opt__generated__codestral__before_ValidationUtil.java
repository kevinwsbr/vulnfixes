@Component
@Profile("!test")
public class ValidationUtil implements IValidationUtil {
    private static final Logger logger = LoggerFactory.getLogger(ValidationUtil.class);

    @Value("${nimble.keycloak.public-key}")
    private String keycloakPublicKey;

    @Value("${nimble.keycloak.issuer}")
    private String issuer;

    public Claims validateToken(String token) throws AuthenticationException {
        try {
            RsaKeyUtil rsaKeyUtil = new RsaKeyUtil();
            PublicKey publicKey = rsaKeyUtil.fromPemEncoded(keycloakPublicKey);

            Claims claims = (Claims) Jwts.parser()
                .setSigningKey(publicKey)
                .requireIssuer(issuer)
                .parse(token.replace("Bearer ", "")).getBody();

            // Check if the token has expired
            if (claims.getExpiration().before(new Date())) {
                throw new AuthenticationException("Token has expired");
            }

            return claims;
        } catch (Exception e){
            throw new AuthenticationException(String.format("Failed to check user authorization for token: %s", token), e);
        }
    }

    // Rest of the code...
}
