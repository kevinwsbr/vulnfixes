<?php

include_once(dirname(__FILE__).'/../../config/config.php');
include_once(dirname(__FILE__).'/../../include/db.php');

function file_header($mime) {
    $days = 90;
    $if_modified_since = isset($_SERVER['HTTP_IF_MODIFIED_SINCE']) ? preg_replace('/;.*$/', '', $_SERVER['HTTP_IF_MODIFIED_SINCE']) : '';
    $gmdate_mod = gmdate('D, d M Y H:i:s') . ' GMT';

    if ($if_modified_since == $gmdate_mod) {
        header("HTTP/1.0 304 Not Modified");
        exit;
    }
    header("Last-Modified: $gmdate_mod");
    header('Expires: ' . gmdate('D, d M Y H:i:s', time() + (60*60*24*$days)) . ' GMT');
    header("Access-Control-Allow-Origin: *");
    header("Content-type: " . htmlspecialchars($mime));
}

function insert_log($ip, $fetch, $ok, $ref, $cacheInUse, $url, $http_code, $size) {
    global $LM_CCPWGL_PROXYAUDIT, $LM_CCPWGL_CACHESCHEMA;
    
    if ($LM_CCPWGL_PROXYAUDIT) {
        $url = is_null($url) ? 'NULL' : "'" . mysqli_real_escape_string($GLOBALS['mysqli'], $url) . "'";
        $http_code = is_null($http_code) ? 'NULL' : intval($http_code);
        $cacheInUse = in_array($cacheInUse, [0, 1]) ? $cacheInUse : 0;
        
        $query = "INSERT INTO `" . mysqli_real_escape_string($GLOBALS['mysqli'], $LM_CCPWGL_CACHESCHEMA) . "`.`lmproxylog` VALUES(DEFAULT, NOW(),
            '" . mysqli_real_escape_string($GLOBALS['mysqli'], $ip) . "',
            '" . mysqli_real_escape_string($GLOBALS['mysqli'], $fetch) . "',
            '" . mysqli_real_escape_string($GLOBALS['mysqli'], $ok) . "',
            '" . mysqli_real_escape_string($GLOBALS['mysqli'], $ref) . "',
            $cacheInUse,
            $url,
            $http_code,
            " . intval($size) . "
        )";
        mysqli_query($GLOBALS['mysqli'], $query);
    }
}

$addr = isset($_GET['fetch']) ? $_GET['fetch'] : '';

if ($LM_CCPWGL_PROXYAUDIT) {
    $ip = $_SERVER['REMOTE_ADDR'];
    $ref = isset($_SERVER['HTTP_REFERER']) ? $_SERVER['HTTP_REFERER'] : '';
    $fetch = isset($_GET['fetch']) ? substr($_GET['fetch'], 0, 256) : '';
    
    $query = "CREATE TABLE IF NOT EXISTS `" . mysqli_real_escape_string($GLOBALS['mysqli'], $LM_CCPWGL_CACHESCHEMA) . "`.`lmproxylog` (
      `logID` bigint(11) NOT NULL AUTO_INCREMENT,
      `timestamp` datetime NOT NULL,
      `ip` varchar(23) NOT NULL,
      `fetch` varchar(256) NOT NULL,
      `status` varchar(24) NOT NULL,
      `referer` varchar(256) NOT NULL,
      `cacheUsed` int(11) NOT NULL,
      `url` varchar(256) NULL,
      `http_code` int(11) NULL,
      `bytes` bigint(11) NOT NULL,
      PRIMARY KEY (`logID`),
      KEY `status_key` (`status`),
      KEY `referer_key` (`referer`),
      KEY `url_key` (`url`),
      KEY `fetch_key` (`fetch`)
    ) ENGINE=InnoDB DEFAULT CHARSET=utf8";
    mysqli_query($GLOBALS['mysqli'], $query);
}

if (!preg_match('/^[\w\d\.\/\-\_]+$/', $addr) || preg_match('/\.\./', $addr)) {
    if ($LM_CCPWGL_PROXYAUDIT) {
        insert_log($ip, $fetch, "INVALID_FETCH", $ref, 0, null, null, 0);
    }
    die('Error: Filter error.');
}

$url = $LM_CCPWGL_URL . $addr;

if (!$LM_CCPWGL_USEPROXY) {
    header("Location: " . htmlspecialchars($url));
    if ($LM_CCPWGL_PROXYAUDIT) {
        insert_log($ip, $fetch, "PROXY_DISABLED", $ref, 0, null, null, 0);
    }
    die('Error: WebGL Proxy is disabled.');
}

if ($LM_CCPWGL_PROXYCACHE) {
    $query = "CREATE TABLE IF NOT EXISTS `" . mysqli_real_escape_string($GLOBALS['mysqli'], $LM_CCPWGL_CACHESCHEMA) . "`.`lmproxyfiles` (
      `fileID` bigint(11) NOT NULL AUTO_INCREMENT,
      `timestamp` datetime NOT NULL,
      `url` varchar(256) NOT NULL,
      `mime` varchar(256) NOT NULL,
      `data` MEDIUMBLOB NOT NULL,
      PRIMARY KEY (`fileID`),
      KEY `url_key` (`url`)
    ) ENGINE=MyISAM DEFAULT CHARSET=utf8";
    mysqli_query($GLOBALS['mysqli'], $query);
    
    $query = "SELECT * FROM `" . mysqli_real_escape_string($GLOBALS['mysqli'], $LM_CCPWGL_CACHESCHEMA) . "`.`lmproxyfiles` WHERE `url`='" . mysqli_real_escape_string($GLOBALS['mysqli'], $url) . "'";
    $result = mysqli_query($GLOBALS['mysqli'], $query);
    $cache = mysqli_fetch_all($result, MYSQLI_ASSOC);
    
    if (count($cache) > 0) {
        $data = $cache[0]['data'];
        $info = $cache[0]['mime'];
        if ($LM_CCPWGL_PROXYAUDIT) {
          $size = strlen($data);
          insert_log($ip, $fetch, "OK", $ref, 1, $url, 200, $size);
        }
        file_header($info);
        echo($data);
        die();
    }
}

$ch = curl_init();
curl_setopt($ch, CURLOPT_URL, $url);
curl_setopt($ch, CURLOPT_SSL_VERIFYPEER, FALSE);
curl_setopt($ch, CURLOPT_RETURNTRANSFER, TRUE);
curl_setopt($ch, CURLOPT_USERAGENT, "LMeve/1.0 API Poller/WebGL-Proxy");

$data = curl_exec($ch);
$info = curl_getinfo($ch, CURLINFO_CONTENT_TYPE);
$http_code = curl_getinfo($ch, CURLINFO_HTTP_CODE);

if ($info == 'text/plain; charset=UTF-8') $info = 'text/xml; charset=UTF-8';
$errno = curl_errno($ch);
      
curl_close($ch);

if ($data === FALSE) {
    switch ($errno) {
        case 78:
            http_response_code(404);
            break;
        case 9:
            http_response_code(403);
            break;
        default:
            http_response_code(404);
            break;
    }
    if ($LM_CCPWGL_PROXYAUDIT) {
        insert_log($ip, $fetch, "CURL_ERROR_$errno", $ref, 0, $url, $http_code, 0);
    }
} else {
    if ($LM_CCPWGL_PROXYCACHE) {
        $query = "INSERT INTO `" . mysqli_real_escape_string($GLOBALS['mysqli'], $LM_CCPWGL_CACHESCHEMA) . "`.`lmproxyfiles` VALUES(DEFAULT, NOW(), '" . mysqli_real_escape_string($GLOBALS['mysqli'], $url) . "', '" . mysqli_real_escape_string($GLOBALS['mysqli'], $info) . "', '" . mysqli_real_escape_string($GLOBALS['mysqli'], $data) . "')";
        mysqli_query($GLOBALS['mysqli'], $query);
    }
    file_header($info);

    if ($LM_CCPWGL_PROXYAUDIT) {
        $size = strlen($data);
        $ok = $http_code == '200' ? 'OK' : 'HTTP_ERROR';
        insert_log($ip, $fetch, $ok, $ref, 0, $url, $http_code, $size);
    }
    echo $data;
}
?>
