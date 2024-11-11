   import io.jsonwebtoken.Jwts;
   import java.security.PublicKey;
   import org.jose4j.keys.RsaKeyUtil;
   import eu.nimble.utility.exception.AuthenticationException;
   import io.jsonwebtoken.Claims;

   // ... other imports and class declarations ...

   public Claims validateToken(String token) throws AuthenticationException {
       try {
           RsaKeyUtil rsaKeyUtil = new RsaKeyUtil();
           PublicKey publicKey = rsaKeyUtil.fromPemEncoded(keycloakPublicKey);

           // Validate the token signature and retrieve the claims
           return Jwts.parserBuilder()
                   .setSigningKey(publicKey)
                   .build()
                   .parseClaimsJws(token.replace("Bearer ", ""))
                   .getBody();
       } catch (Exception e){
           throw new AuthenticationException(String.format("Failed to check user authorization for token: %s", token), e);
       }
   }
