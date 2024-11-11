package eu.nimble.utility.validation;

import com.fasterxml.jackson.core.type.TypeReference;
import eu.nimble.utility.JsonSerializationUtility;
import eu.nimble.utility.exception.AuthenticationException;
import io.jsonwebtoken.Claims;
import io.jsonwebtoken.Jwts;
import io.jsonwebtoken.SignatureAlgorithm;
import org.apache.commons.codec.binary.Base64;
import org.jose4j.keys.RsaKeyUtil;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Profile;
import org.springframework.stereotype.Component;

import java.io.IOException;
import java.security.PublicKey;
import java.util.Arrays;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

@Component
@Profile("!test")
public class ValidationUtil implements IValidationUtil {
    private static final Logger logger = LoggerFactory.getLogger(ValidationUtil.class);

    @Value("${nimble.keycloak.public-key}")
    private String keycloakPublicKey;

    public Claims validateToken(String token) throws AuthenticationException {
        try {
            RsaKeyUtil rsaKeyUtil = new RsaKeyUtil();
            PublicKey publicKey = rsaKeyUtil.fromPemEncoded(keycloakPublicKey);

            return Jwts.parser()
                    .setSigningKey(publicKey)
                    .requireIssuer("trusted-issuer")
                    .parseClaimsJws(token.replace("Bearer ", ""))
                    .getBody();
        } catch (Exception e){
            throw new AuthenticationException(String.format("Failed to check user authorization for token: %s", token), e);
        }
    }

    public boolean validateRole(String token, List<String> userRoles, NimbleRole[] requiredRoles) {
        Claims claims = validateToken(token);
        List<String> tokenRoles = claims.get("roles", List.class);
        
        if (tokenRoles == null || !tokenRoles.equals(userRoles)) {
            logger.warn("Token roles do not match user roles");
            return false;
        }

        for (NimbleRole requiredRole : requiredRoles) {
            if (tokenRoles.contains(requiredRole.getName())) {
                return true;
            }
        }
        
        logger.warn("Token: {} does not include one of the roles: {}", token,
                Arrays.stream(requiredRoles).map(NimbleRole::getName).collect(Collectors.joining(", ","[","]")));
        return false;
    }

    public Claims getClaims(String token) throws AuthenticationException {
        return validateToken(token);
    }
}
