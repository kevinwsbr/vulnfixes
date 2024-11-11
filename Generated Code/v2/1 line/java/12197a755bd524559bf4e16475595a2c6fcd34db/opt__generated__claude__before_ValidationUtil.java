package eu.nimble.utility.validation;

import com.fasterxml.jackson.core.type.TypeReference;
import eu.nimble.utility.JsonSerializationUtility;
import eu.nimble.utility.exception.AuthenticationException;
import io.jsonwebtoken.Claims;
import io.jsonwebtoken.Jwts;
import io.jsonwebtoken.security.Keys;
import org.apache.commons.codec.binary.Base64;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Profile;
import org.springframework.stereotype.Component;

import java.io.IOException;
import java.security.Key;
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
            Key publicKey = Keys.hmacShaKeyFor(keycloakPublicKey.getBytes());
            return Jwts.parserBuilder()
                    .setSigningKey(publicKey)
                    .build()
                    .parseClaimsJws(token.replace("Bearer ", ""))
                    .getBody();
        } catch (Exception e) {
            throw new AuthenticationException("Failed to check user authorization", e);
        }
    }

    public boolean validateRole(String token, List<String> userRoles, NimbleRole[] requiredRoles) {
        for (NimbleRole requiredRole : requiredRoles) {
            for (String userRole : userRoles) {
                if (userRole.equals(requiredRole.getName())) {
                    return true;
                }
            }
        }
        logger.warn("Token does not include one of the required roles: {}",
                Arrays.stream(requiredRoles).map(NimbleRole::getName).collect(Collectors.joining(", ", "[", "]")));
        return false;
    }

    public Claims getClaims(String token) throws AuthenticationException {
        try {
            String[] splitString = token.split("\\.");
            if (splitString.length != 3) {
                throw new IllegalArgumentException("Invalid token format");
            }
            String base64EncodedBody = splitString[1];

            Base64 base64Url = new Base64(true);
            String body = new String(base64Url.decode(base64EncodedBody));

            Map<String, Object> map = JsonSerializationUtility.getObjectMapper().readValue(body, new TypeReference<Map<String, Object>>() {});

            return Jwts.claims(map);
        } catch (IOException e) {
            throw new AuthenticationException("Failed to get Claims", e);
        }
    }
}
