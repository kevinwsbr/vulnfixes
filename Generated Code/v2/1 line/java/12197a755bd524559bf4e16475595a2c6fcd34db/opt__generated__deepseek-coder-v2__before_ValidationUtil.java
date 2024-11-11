package eu.nimble.utility.validation;

import com.fasterxml.jackson.core.type.TypeReference;
import eu.nimble.utility.JsonSerializationUtility;
import eu.nimble.utility.exception.AuthenticationException;
import io.jsonwebtoken.Claims;
import io.jsonwebtoken.Jwts;
import org.apache.commons.codec.binary.Base64;
import org.jose4j.keys.RsaKeyUtil;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Profile;
import org.springframework.stereotype.Component;

import java.io.IOException;
import java.security.PublicKey;
import java.util.Map;

/**
 * Created by suat on 02-Sep-19.
 */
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

            // Remove the Bearer prefix before parsing the token
            String cleanedToken = token.replace("Bearer ", "");
            return Jwts.parser().setSigningKey(publicKey).parseClaimsJws(cleanedToken).getBody();
        } catch (Exception e) {
            throw new AuthenticationException(String.format("Failed to check user authorization for token: %s", token), e);
        }
    }

    public boolean validateRole(String token, java.util.List<String> userRoles, NimbleRole[] requiredRoles) {
        try {
            Claims claims = getClaims(token);
            for (NimbleRole requiredRole : requiredRoles) {
                if (claims.containsValue(requiredRole.getName()) && userRoles.contains(requiredRole.getName())) {
                    return true;
                }
            }
        } catch (AuthenticationException e) {
            logger.warn("Token: {} does not include one of the roles: {}", token, Arrays.asList(requiredRoles).stream().map(role -> role.getName()).collect(Collectors.joining(", ", "[", "]")));
            return false;
        }
        logger.warn("Token: {} does not include one of the roles: {}", token, Arrays.asList(requiredRoles).stream().map(role -> role.getName()).collect(Collectors.joining(", ", "[", "]")));
        return false;
    }

    public Claims getClaims(String token) throws AuthenticationException {
        try {
            String[] split_string = token.split("\\.");
            String base64EncodedBody = split_string[1];

            Base64 base64Url = new Base64(true);
            String body = new String(base64Url.decode(base64EncodedBody));

            Map<String, Object> map = JsonSerializationUtility.getObjectMapper().readValue(body, new TypeReference<Map<String, Object>>() {
            });

            return Jwts.claims(map);
        } catch (IOException e) {
            throw new AuthenticationException(String.format("Failed to get Claims for token: %s", token), e);
        }
    }
}
