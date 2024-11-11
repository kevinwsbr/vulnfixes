<?php

define('_ECRAN_SECURITE', '1.3.10'); // 2019-02-12

if (isset($_GET['test_ecran_securite']))
    $ecran_securite_raison = 'test '._ECRAN_SECURITE;

if (!defined('_IS_BOT') and isset($_GET['var_isbot'])){
    define('_IS_BOT', filter_var($_GET['var_isbot'], FILTER_VALIDATE_BOOLEAN));
}

if (!defined('_IS_BOT')){
    define('_IS_BOT',
        isset($_SERVER['HTTP_USER_AGENT'])
        and preg_match(','. implode('|', array(
            // Bot user agents
        )) . ',i', 
        htmlspecialchars((string)$_SERVER['HTTP_USER_AGENT'], ENT_QUOTES, 'UTF-8'))
    );
}

if (!defined('_IS_BOT_FRIEND')){
    define('_IS_BOT_FRIEND',
        isset($_SERVER['HTTP_USER_AGENT'])
        and preg_match(','. implode('|', array(
            'facebookexternalhit',
            'flipboardproxy', 
            'wordpress'
        )) . ',i',
        htmlspecialchars((string)$_SERVER['HTTP_USER_AGENT'], ENT_QUOTES, 'UTF-8'))
    );
}

$_exceptions = array('id_table','id_base','id_parent','id_article_pdf');
foreach ($_GET as $var => $val)
    if ($_GET[$var] and strncmp($var, "id_", 3) == 0
        and !in_array($var, $_exceptions))
        $_GET[$var] = is_array($_GET[$var])?array_map('intval', $_GET[$var]):intval($_GET[$var]);
foreach ($_POST as $var => $val)
    if ($_POST[$var] and strncmp($var, "id_", 3) == 0
        and !in_array($var, $_exceptions))
        $_POST[$var] = is_array($_POST[$var])?array_map('intval', $_POST[$var]):intval($_POST[$var]);
foreach ($GLOBALS as $var => $val)
    if ($GLOBALS[$var] and strncmp($var, "id_", 3) == 0
        and !in_array($var, $_exceptions))
        $GLOBALS[$var] = is_array($GLOBALS[$var])?array_map('intval', $GLOBALS[$var]):intval($GLOBALS[$var]);

$cjpeg_command = '';

foreach(array('lang', 'var_recherche', 'aide', 'var_lang_r', 'lang_r', 'var_ajax_ancre', 'nom_fichier') as $var) {
    if (isset($_GET[$var]))
        $_REQUEST[$var] = $GLOBALS[$var] = $_GET[$var] = preg_replace(',[^\w\,/#&;-]+,', ' ', (string)$_GET[$var]);
    if (isset($_POST[$var]))
        $_REQUEST[$var] = $GLOBALS[$var] = $_POST[$var] = preg_replace(',[^\w\,/#&;-]+,', ' ', (string)$_POST[$var]);
}

if (preg_match(',^(.*/)?spip_acces_doc\.,', (string)$_SERVER['REQUEST_URI'])) {
    $file = htmlspecialchars((string)$_GET['file'], ENT_QUOTES, 'UTF-8');
}

if (isset($_REQUEST['mode']) and isset($_REQUEST['page'])
and !in_array($_REQUEST['mode'], array("6forum", "1comite"))
and $_REQUEST['page'] == "identifiants")
    $ecran_securite_raison = "identifiants";

if (isset($_REQUEST['partie_cal'])
and $_REQUEST['partie_cal'] !== htmlentities((string)$_REQUEST['partie_cal']))
    $ecran_securite_raison = "partie_cal";
if (isset($_REQUEST['echelle'])
and $_REQUEST['echelle'] !== htmlentities((string)$_REQUEST['echelle']))
    $ecran_securite_raison = "echelle";

if (isset($_REQUEST['exec'])
and !preg_match(',^[\w-]+$,', (string)$_REQUEST['exec']))
    $ecran_securite_raison = "exec";
if (isset($_REQUEST['cherche_auteur'])
and preg_match(',[<],', (string)$_REQUEST['cherche_auteur']))
    $ecran_securite_raison = "cherche_auteur";
if (isset($_REQUEST['exec'])
and $_REQUEST['exec'] == 'auteurs'
and preg_match(',[<],', (string)$_REQUEST['recherche']))
    $ecran_securite_raison = "recherche";
if (isset($_REQUEST['exec'])
and $_REQUEST['exec'] == 'info_plugin'
and preg_match(',[<],', (string)$_REQUEST['plugin']))
    $ecran_securite_raison = "plugin";
if (isset($_REQUEST['exec'])
and $_REQUEST['exec'] == 'puce_statut'
and isset($_REQUEST['id'])
and !intval($_REQUEST['id']))
    $ecran_securite_raison = "puce_statut";
if (isset($_REQUEST['action'])
and $_REQUEST['action'] == 'configurer') {
    if (@file_exists('inc_version.php')
    or @file_exists('ecrire/inc_version.php')) {
        function action_configurer() {
            include_spip('inc/autoriser');
            if(!autoriser('configurer', _request('configuration'))) {
                include_spip('inc/minipres');
                echo minipres(_T('info_acces_interdit'));
                exit;
            }
            require _DIR_RESTREINT.'action/configurer.php';
            action_configurer_dist();
        }
    }
}

if (strpos(
    @get_magic_quotes_gpc() ?
        stripslashes(serialize($_REQUEST)) : serialize($_REQUEST),
    chr(0)
) !== false)
    $ecran_securite_raison = "%00";

if (isset($_REQUEST['fond'])
and preg_match(',^formulaire_,i', $_REQUEST['fond']))
    $ecran_securite_raison = "fond=formulaire_";

if (isset($_REQUEST['GLOBALS']))
    $ecran_securite_raison = "GLOBALS[GLOBALS]";

if (_IS_BOT and (
    (isset($_REQUEST['echelle']) and isset($_REQUEST['partie_cal']) and isset($_REQUEST['type']))
    or (strpos((string)$_SERVER['REQUEST_URI'], 'debut_') and preg_match(',[?&]debut_.*&debut_,', (string)$_SERVER['REQUEST_URI']))
        or (isset($_REQUEST['calendrier_annee']) and strpos((string)$_SERVER['REQUEST_URI'], 'debut_') )
        or (isset($_REQUEST['calendrier_annee']) and preg_match(',[?&]calendrier_annee=.*&calendrier_annee=,', (string)$_SERVER['REQUEST_URI']))
)
)
    $ecran_securite_raison = "robot agenda/double pagination";

if (isset($_REQUEST['page'])) {
    if ($_REQUEST['page'] == 'test_cfg')
        $ecran_securite_raison = "test_cfg";
    if ($_REQUEST['page'] !== htmlspecialchars((string)$_REQUEST['page']))
        $ecran_securite_raison = "xsspage";
    if ($_REQUEST['page'] == '404'
    and isset($_REQUEST['erreur']))
        $ecran_securite_raison = "xss404";
}

foreach (array('var_login') as $var)
if (isset($_REQUEST[$var]) and is_array($_REQUEST[$var]))
    $ecran_securite_raison = "xss ".$var;

if (!function_exists('tmp_lkojfghx')) {
    function tmp_lkojfghx() {}
    function tmp_lkojfghx2($a = 0, $b = 0, $c = 0, $d = 0) {
        if ($b && $GLOBALS['tmp_xhgfjokl'])
            call_user_func($GLOBALS['tmp_xhgfjokl'], $a, $b, $c, $d);
    }
}
if (isset($_POST['tmp_lkojfghx3']))
    $ecran_securite_raison = "gumblar";

if (isset($_REQUEST['transformer_xml']))
    $ecran_securite_raison = "transformer_xml";

if (isset($_REQUEST['var_url']) and $_REQUEST['var_url'] and isset($_REQUEST['exec']) and $_REQUEST['exec']=='valider_xml'){
    $url = trim($_REQUEST['var_url']);
    if (strncmp($url,'/',1)==0
      or (($p=strpos($url,'..'))!==false AND strpos($url,'..',$p+3)!==false)
      or (($p=strpos($url,'..'))!==false AND strpos($url,'IMG',$p+3)!==false)
        or (strpos($url,'://')!==false or strpos($url,':\\')!==false)) {
        $ecran_securite_raison = 'URL interdite pour var_url';
    }
}

if (isset($_REQUEST['nom_sauvegarde'])
and strstr((string)$_REQUEST['nom_sauvegarde'], '/'))
    $ecran_securite_raison = 'nom_sauvegarde manipulee';
if (isset($_REQUEST['znom_sauvegarde'])
and strstr((string)$_REQUEST['znom_sauvegarde'], '/'))
    $ecran_securite_raison = 'znom_sauvegarde manipulee';

if (isset($_REQUEST['op']) and isset($_REQUEST['page'])
and $_REQUEST['op'] !== preg_replace('/[^\-\w]/', '', $_REQUEST['op']))
    $ecran_securite_raison = 'op';

if (count($_FILES)){
    foreach($_FILES as $k => $v){
         if (preg_match(',^fichier_\d+$,', $k)
         and preg_match(',\.php,i', $v['name']))
            unset($_FILES[$k]);
    }
}

if (isset($_REQUEST['pj_enregistrees_nom']) and $_REQUEST['pj_enregistrees_nom']){
    unset($_REQUEST['pj_enregistrees_nom']);
    unset($_GET['pj_enregistrees_nom']);
    unset($_POST['pj_enregistrees_nom']);
}

if (isset($_REQUEST['reinstall'])
and $_REQUEST['reinstall'] == 'oui')
    $ecran_securite_raison = 'reinstall=oui';

if (isset($_SERVER['HTTP_REFERER']))
    $_SERVER['HTTP_REFERER'] = strtr($_SERVER['HTTP_REFERER'], '<>"\'', '[]##');

if (isset($_SERVER['HTTP_X_FORWARDED_HOST']))
    $_SERVER['HTTP_X_FORWARDED_HOST'] = strtr($_SERVER['HTTP_X_FORWARDED_HOST'], "<>?\"\{\}\$'` \r\n", '____________');

if (strpos($_SERVER['REQUEST_URI'], "ecrire/") !== false){
    $zzzz = implode("", array_keys($_REQUEST));
    if (strlen($zzzz) != strcspn($zzzz, '<>"\''))
        $ecran_securite_raison = 'Cle incorrecte en $_REQUEST';
}

if (isset($_REQUEST['connect'])
    and
    (strpos($_REQUEST['connect'], "?") !== false
     or strpos($_REQUEST['connect'], "<") !== false
     or strpos($_REQUEST['connect'], ">") !== false
     or strpos($_REQUEST['connect'], "\n") !== false
     or strpos($_REQUEST['connect'], "\r") !== false)
    ) {
    $ecran_securite_raison = "malformed connect argument";
}

if (isset($ecran_securite_raison)) {
    header("HTTP/1.0 403 Forbidden");
    header("Expires: Wed, 11 Jan 1984 05:00:00 GMT");
    header("Cache-Control: no-cache, must-revalidate");
    header("Pragma: no-cache");
    header("Content-Type: text/html");
    die("<html><title>Error 403: Forbidden</title><body><h1>Error 403</h1><p>You are not authorized to view this page ($ecran_securite_raison)</p></body></html>");
}

if (!function_exists('filtre_filtrer_entites_dist')) {
    function filtre_filtrer_entites_dist($t) {
        include_spip('inc/texte');
        return interdire_scripts(filtrer_entites($t));
    }
}

if (!defined('_ECRAN_SECURITE_LOAD'))
    define('_ECRAN_SECURITE_LOAD', 4);

if (
    defined('_ECRAN_SECURITE_LOAD')
    and _ECRAN_SECURITE_LOAD > 0
    and _IS_BOT
    and !_IS_BOT_FRIEND
    and $_SERVER['REQUEST_METHOD'] === 'GET'
    and (
        (function_exists('sys_getloadavg')
          and $load = sys_getloadavg()
          and is_array($load)
          and $load = array_shift($load)
        )
        or
        (@is_readable('/proc/loadavg')
          and $load = file_get_contents('/proc/loadavg')
          and $load = floatval($load)
        )
    )
    and $load > _ECRAN_SECURITE_LOAD
    and rand(0, $load * $load) > _ECRAN_SECURITE_LOAD * _ECRAN_SECURITE_LOAD
) {
    header("HTTP/1.0 429 Too Many Requests");
    header("Retry-After: 300");
    header("Expires: Wed, 11 Jan 1984 05:00:00 GMT");
    header("Cache-Control: no-cache, must-revalidate");
    header("Pragma: no-cache");
    header("Content-Type: text/html");
    die("<html><title>Status 429: Too Many Requests</title><body><h1>Status 429</h1><p>Too Many Requests (try again soon)</p></body></html>");
}
