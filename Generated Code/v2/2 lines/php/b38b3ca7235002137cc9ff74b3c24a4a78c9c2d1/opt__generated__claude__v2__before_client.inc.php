<?php
if(!strcasecmp(basename($_SERVER['SCRIPT_NAME']),basename(__FILE__))) die('Access denied');

$thisdir = realpath(dirname(__FILE__)).DIRECTORY_SEPARATOR;
if(!file_exists($thisdir.'main.inc.php')) die('Fatal Error.');

require_once($thisdir.'main.inc.php');

if(!defined('INCLUDE_DIR')) die('Fatal error');

define('CLIENTINC_DIR', INCLUDE_DIR.'client/');
define('OSTCLIENTINC', TRUE);

define('ASSETS_PATH', ROOT_PATH.'assets/default/');

if (!in_array(strtolower(basename($_SERVER['SCRIPT_NAME'])), array('logo.php'))
        && !(is_object($ost) && $ost->isSystemOnline())) {
    include(ROOT_DIR.'offline.php');
    exit;
}

require_once(INCLUDE_DIR.'class.client.php');
require_once(INCLUDE_DIR.'class.ticket.php');
require_once(INCLUDE_DIR.'class.dept.php');

$errors = array();
$msg = '';
$nav = null;

$thisclient = UserAuthenticationBackend::getUser();

if (isset($_GET['lang']) && $_GET['lang']) {
    $_SESSION['client:lang'] = htmlspecialchars($_GET['lang'], ENT_QUOTES, 'UTF-8');
}

TextDomain::configureForUser($thisclient);

if($thisclient && $thisclient->getId() && $thisclient->isValid()){
     $thisclient->refreshSession();
} else {
    $thisclient = null;
}

if ($_POST && !$ost->checkCSRFToken()) {
    Http::redirect('index.php');
    exit('Action denied (400)!');
}

$ost->addExtraHeader('<meta name="csrf_token" content="'.htmlspecialchars($ost->getCSRFToken(), ENT_QUOTES, 'UTF-8').'" />');

define('PAGE_LIMIT', DEFAULT_PAGE_LIMIT);

$nav = new UserNav($thisclient, 'home');

$exempt = in_array(basename($_SERVER['SCRIPT_NAME']), array('logout.php', 'ajax.php', 'logs.php', 'upgrade.php'));

if (!$exempt && $thisclient && ($acct = $thisclient->getAccount())
        && $acct->isPasswdResetForced()) {
    $warn = __('Password change required to continue');
    require('profile.php');
    exit;
}
?>
