<?php

require_once 'php/model/remotehtml/RemoteHTMLContent.php';
require_once 'php/model/remotehtml/dateparsing/DateFieldInformationFactory.php';

class RemoteHtmlContentDataAccess {
    private static function getConnection() {
        $host = getenv('DB_HOST');
        $port = getenv('DB_PORT');
        $dbname = getenv('DB_NAME');
        $user = getenv('DB_USER');
        $password = getenv('DB_PASSWORD');

        $connection = pg_connect("host=$host port=$port dbname=$dbname user=$user password=$password");
        if (!$connection) {
            throw new Exception("Could not connect to Postgres");
        }
        return $connection;
    }

    public static function getAll() {
        return self::getForQueryString('SELECT * FROM "DevNewsAggregatorConfiguration_htmlcontent" WHERE enabled = true');
    }

    public static function getForUser($userId) {
        $query = ' SELECT html_content.* ' .
                    ' FROM "DevNewsAggregatorConfiguration_htmlcontent" html_content ' .
                    ' INNER JOIN "DevNewsAggregatorConfiguration_htmlcontent_users" htmlcontent_users ' .
                    ' ON html_content.id = htmlcontent_users.htmlcontent_id ' .
                    ' WHERE html_content.enabled = true ' .
                    ' AND htmlcontent_users.user_id = $1 ';

        return self::getForQueryString($query, array($userId));
    }

    public static function getByName($name) {
        return self::getForQueryString('SELECT * FROM "DevNewsAggregatorConfiguration_htmlcontent" WHERE name = $1', array($name));
    }

    private static function getForQueryString($query, $params=array()) {
        $connection = self::getConnection();
        $result = pg_query_params($connection, $query, $params);
        if (!$result) {
            throw new Exception("Could not execute query");
        }

        $remoteHTMLContent = array();

        while($row = pg_fetch_assoc($result)) {
            $dateFieldInformation = DateFieldInformationFactory::create($row);
            $remoteHTMLContent[] = new RemoteHTMLContent(
                $row['url'],
                $row['name'],
                $row['scraping_strategy'],
                $row['outer_content_selector'],
                $row['inner_content_selector'],
                $row['title_selector'],
                $dateFieldInformation,
                (int)$row['ignore_first_n_posts'],
                (int)$row['ignore_last_n_posts']
            );
        }

        pg_close($connection);

        return $remoteHTMLContent;
    }
}
