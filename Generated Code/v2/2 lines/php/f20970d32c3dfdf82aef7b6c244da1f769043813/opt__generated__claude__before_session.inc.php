<?php
if (!defined('PHPMYADMIN')) {
    exit;
}

if (!function_exists('session_name')) {
    PMA_warnMissingExtension('session', true);
} elseif (ini_get('session.auto_start') !== '' && session_name() !== 'phpMyAdmin') {
    session_write_close();
}

session_set_cookie_params(
    0,
    $GLOBALS['PMA_Config']->getCookiePath(),
    '',
    $GLOBALS['PMA_Config']->isHttps(),
    true
);

ini_set('session.use_cookies', '1');

$path = $GLOBALS['PMA_Config']->get('SessionSavePath');
if (!empty($path)) {
    session_save_path($path);
}

ini_set('session.use_only_cookies', '1');
ini_set('session.cookie_lifetime', '0');
ini_set('session.use_strict_mode', '1');
ini_set('session.cookie_httponly', '1');
ini_set('session.cookie_samesite', 'Strict');

if ($GLOBALS['PMA_Config']->isHttps()) {
    ini_set('session.cookie_secure', '1');
}

ini_set('session.hash_function', 'sha256');
ini_set('session.hash_bits_per_character', '5');

session_cache_limiter('nocache');

$session_name = 'phpMyAdmin';
session_name($session_name);

if (!isset($_COOKIE[$session_name])) {
    $orig_error_count = $GLOBALS['error_handler']->countErrors();
    $session_result = session_start();
    if ($session_result !== true || $orig_error_count !== $GLOBALS['error_handler']->countErrors()) {
        setcookie($session_name, '', 1, $GLOBALS['PMA_Config']->getCookiePath(), '', $GLOBALS['PMA_Config']->isHttps(), true);
        PMA_fatalError(
            'Error during session start; please check your PHP and/or '
            . 'webserver log file and configure your PHP '
            . 'installation properly. Also ensure that cookies are enabled '
            . 'in your browser.'
        );
    }
    unset($orig_error_count, $session_result);
} else {
    session_start();
}

if (!isset($_SESSION['PMA_token'])) {
    $_SESSION['PMA_token'] = bin2hex(random_bytes(32));
}

function PMA_secureSession()
{
    if (session_status() === PHP_SESSION_ACTIVE) {
        session_regenerate_id(true);
    }
    $_SESSION['PMA_token'] = bin2hex(random_bytes(32));
}
