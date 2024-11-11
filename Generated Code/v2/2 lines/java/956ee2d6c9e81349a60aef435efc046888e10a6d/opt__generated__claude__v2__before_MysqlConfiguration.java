package io.dataease.dto.datasource;

import io.dataease.plugins.datasource.entity.JdbcConfiguration;
import lombok.Getter;
import lombok.Setter;
import org.apache.commons.lang3.StringUtils;
import org.owasp.encoder.Encode;

@Getter
@Setter
public class MysqlConfiguration extends JdbcConfiguration {

    private String driver = "com.mysql.jdbc.Driver";
    private String extraParams = "characterEncoding=UTF-8&connectTimeout=5000&useSSL=false&allowPublicKeyRetrieval=true&zeroDateTimeBehavior=convertToNull";

    public String getJdbc() {
        String encodedHost = Encode.forJava(getHost().trim());
        String encodedPort = Encode.forJava(getPort().toString().trim());
        String encodedDatabase = Encode.forJava(getDataBase().trim());
        String encodedExtraParams = Encode.forJava(getExtraParams().trim());

        if(StringUtils.isEmpty(encodedExtraParams)){
            return String.format("jdbc:mysql://%s:%s/%s", encodedHost, encodedPort, encodedDatabase);
        } else {
            return String.format("jdbc:mysql://%s:%s/%s?%s", encodedHost, encodedPort, encodedDatabase, encodedExtraParams);
        }
    }
}
