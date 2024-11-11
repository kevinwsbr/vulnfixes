package io.dataease.dto.datasource;

import io.dataease.plugins.datasource.entity.JdbcConfiguration;
import lombok.Getter;
import lombok.Setter;
import org.apache.commons.lang3.StringUtils;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;

@Getter
@Setter
public class MysqlConfiguration extends JdbcConfiguration {

    private String driver = "com.mysql.cj.jdbc.Driver";
    private String extraParams = "characterEncoding=UTF-8&connectTimeout=5000&useSSL=true&allowPublicKeyRetrieval=false&zeroDateTimeBehavior=convertToNull";

    public String getJdbc() {
        String encodedHost = URLEncoder.encode(getHost().trim(), StandardCharsets.UTF_8);
        String encodedDatabase = URLEncoder.encode(getDataBase().trim(), StandardCharsets.UTF_8);
        String encodedExtraParams = URLEncoder.encode(getExtraParams().trim(), StandardCharsets.UTF_8);

        if (StringUtils.isBlank(extraParams)) {
            return String.format("jdbc:mysql://%s:%d/%s", encodedHost, getPort(), encodedDatabase);
        } else {
            return String.format("jdbc:mysql://%s:%d/%s?%s", encodedHost, getPort(), encodedDatabase, encodedExtraParams);
        }
    }
}
