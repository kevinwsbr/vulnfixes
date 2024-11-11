<?php declare(strict_types=1);

use Lcharette\WebpackEncoreTwig\EntrypointsTwigExtension;
use Lcharette\WebpackEncoreTwig\JsonManifest;
use Lcharette\WebpackEncoreTwig\TagRenderer;
use Lcharette\WebpackEncoreTwig\VersionedAssetsTwigExtension;
use RedBeanPHP\Facade;
use Symfony\Bridge\Twig\Extension\TranslationExtension;
use Symfony\Component\Cache\Adapter\FilesystemAdapter;
use Symfony\WebpackEncoreBundle\Asset\EntrypointLookup;
use Twig\Extension\CoreExtension;
use Twig\Extension\DebugExtension;
use Twig\Extension\StringLoaderExtension;
use Twig\Extra\Intl\IntlExtension;

$di = new \Pimple\Container();

$di['config'] = function () {
    $array = include PATH_ROOT . '/config.php';
    return $array;
};

$di['logger'] = function () use ($di) {
    $log = new Box_Log();
    $log->setDi($di);

    $log_to_db = isset($di['config']['log_to_db']) && $di['config']['log_to_db'];

    if ($log_to_db) {
        $activity_service = $di['mod_service']('activity');
        $writer2 = new Box_LogDb($activity_service);

        if ($di['auth']->isAdminLoggedIn()) {
            $admin = $di['loggedin_admin'];
            $log->setEventItem('admin_id', $admin->id);
        } elseif ($di['auth']->isClientLoggedIn()) {
            $client = $di['loggedin_client'];
            $log->setEventItem('client_id', $client->id);
        }

        $log->addWriter($writer2);
    } else {
        $monolog = new \FOSSBilling\Monolog($di);
        $log->addWriter($monolog);
    }

    return $log;
};

$di['crypt'] = function () use ($di) {
    $crypt = new Box_Crypt();
    $crypt->setDi($di);

    return $crypt;
};

$di['pdo'] = function () use ($di) {
    $c = $di['config']['db'];

    $pdo = new PDO(
        $c['type'] . ':host=' . $c['host'] . ';port=' . $c['port'] . ';dbname=' . $c['name'],
        $c['user'],
        $c['password'],
        [
            PDO::MYSQL_ATTR_USE_BUFFERED_QUERY => true,
            PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION,
            PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
        ]
    );

    if (isset($c['debug']) && $c['debug']) {
        $pdo->setAttribute(PDO::ATTR_STATEMENT_CLASS, ['Box_DbLoggedPDOStatement']);
    }

    if ('mysql' === $c['type']) {
        $pdo->exec('SET NAMES "utf8mb4"');
        $pdo->exec('SET CHARACTER SET utf8mb4');
        $pdo->exec('SET CHARACTER_SET_CONNECTION = utf8mb4');
        $pdo->exec('SET character_set_results = utf8mb4');
        $pdo->exec('SET character_set_server = utf8mb4');
        $pdo->exec('SET SESSION interactive_timeout = 28800');
        $pdo->exec('SET SESSION wait_timeout = 28800');
    }

    return $pdo;
};

$di['db'] = function () use ($di) {
    \RedBeanPHP\R::setup($di['pdo']);
    \RedBeanPHP\Util\DispenseHelper::setEnforceNamingPolicy(false);

    $helper = new \Box_BeanHelper();
    $helper->setDi($di);

    $mapper = new Facade();
    $mapper->getRedBean()->setBeanHelper($helper);
    $freeze = isset($di['config']['db']['freeze']) ? (bool) $di['config']['db']['freeze'] : true;
    $mapper->freeze($freeze);

    $db = new Box_Database();
    $db->setDi($di);
    $db->setDataMapper($mapper);

    return $db;
};

$di['pager'] = function () use ($di) {
    $service = new Box_Pagination();
    $service->setDi($di);

    return $service;
};

$di['url'] = function () use ($di) {
    $url = new Box_Url();
    $url->setDi($di);
    $url->setBaseUri(BB_URL);

    return $url;
};

$di['mod'] = $di->protect(function ($name) use ($di) {
    $mod = new Box_Mod($name);
    $mod->setDi($di);

    return $mod;
});

$di['mod_service'] = $di->protect(function ($mod, $sub = '') use ($di) {
    return $di['mod']($mod)->getService($sub);
});

$di['mod_config'] = $di->protect(function ($name) use ($di) {
    return $di['mod']($name)->getConfig();
});

$di['events_manager'] = function () use ($di) {
    $service = new Box_EventManager();
    $service->setDi($di);

    return $service;
};

$di['session'] = function () use ($di) {
    $handler = new PdoSessionHandler($di['pdo']);

    $mode = $di['config']['security']['mode'] ?? 'strict';
    $lifespan = $di['config']['security']['cookie_lifespan'] ?? 7200;
    $secure = $di['config']['security']['force_https'] ?? true;

    $session = new \FOSSBilling\Session($handler, $mode, $lifespan, $secure);
    $session->setDi($di);
    $session->setupSession();

    return $session;
};

$di['request'] = function () use ($di) {
    $service = new \FOSSBilling\Request();
    $service->setDi($di);

    return $service;
};

$di['cache'] = function () {
    return new FilesystemAdapter('sf_cache', 24 * 60 * 60, PATH_CACHE);
};

$di['auth'] = function () use ($di) {
    return new Box_Authorization($di);
};

$di['twig'] = $di->factory(function () use ($di) {
    $config = $di['config'];
    $options = $config['twig'];

    $locale = \FOSSBilling\i18n::getActiveLocale();
    $timezone = $config['i18n']['timezone'] ?? 'UTC';
    $date_format = !empty($config['i18n']['date_format']) ? strtoupper($config['i18n']['date_format']) : 'MEDIUM';
    $time_format = !empty($config['i18n']['time_format']) ? strtoupper($config['i18n']['time_format']) : 'SHORT';
    $datetime_pattern = $config['i18n']['datetime_pattern'] ?? null;

    $loader = new Twig\Loader\ArrayLoader();
    $twig = new Twig\Environment($loader, $options);

    $box_extensions = new Box_TwigExtensions();
    $box_extensions->setDi($di);

    if ($di['encore_info']['is_encore_theme']) {
        $entryPoints = new EntrypointLookup($di['encore_info']['entrypoints']);
        $tagRenderer = new TagRenderer($entryPoints);
        $encoreExtensions = new EntrypointsTwigExtension($entryPoints, $tagRenderer);
        $twig->addExtension($encoreExtensions);
        $twig->addExtension(new VersionedAssetsTwigExtension(new JsonManifest($di['encore_info']['manifest'])));
    }

    $twig->addExtension(new StringLoaderExtension());
    $twig->addExtension(new DebugExtension());
    $twig->addExtension(new TranslationExtension());
    $twig->addExtension($box_extensions);
    $twig->getExtension(CoreExtension::class)->setTimezone($timezone);

    try {
        $dateFormatter = new \IntlDateFormatter($locale, constant("\IntlDateFormatter::$date_format"), constant("\IntlDateFormatter::$time_format"), $timezone, null, $datetime_pattern);
    } catch (\Symfony\Polyfill\Intl\Icu\Exception\MethodArgumentValueNotImplementedException) {
        if (($config['i18n']['locale'] ?? 'en_US') == 'en_US') {
            $dateFormatter = new \IntlDateFormatter('en', constant("\IntlDateFormatter::$date_format"), constant("\IntlDateFormatter::$time_format"), $timezone, null, $datetime_pattern);
        } else {
            throw new \Box_Exception("It appears you are trying to use FOSSBilling without the php intl extension enabled. FOSSBilling includes a polyfill for the intl extension, however it does not support :locale. Please enable the intl extension.", [':locale' => $config['i18n']['locale']]);
        }
    }

    $twig->addExtension(new IntlExtension($dateFormatter));

    if (isset($_SERVER['HTTP_X_REQUESTED_WITH']) && 'XMLHttpRequest' === $_SERVER['HTTP_X_REQUESTED_WITH']) {
        $_GET['ajax'] = true;
    }

    if (PHP_SESSION_ACTIVE !== session_status()) {
        $token = hash('sha256', $_COOKIE['PHPSESSID'] ?? '');
    } else {
        $token = hash('sha256', session_id());
    }

    $twig->addGlobal('CSRFToken', $token);
    $twig->addGlobal('request', $_GET);
    $twig->addGlobal('guest', $di['api_guest']);
    return $twig;
});

$di['is_client_logged'] = function () use ($di) {
    if (!$di['auth']->isClientLoggedIn()) {
        $api_str = '/api/';
        $url = $_GET['_url'] ?? ($_SERVER['PATH_INFO'] ?? '');

        if (0 === strncasecmp($url, $api_str, strlen($api_str))) {
            throw new Exception('Client is not logged in');
        } else {
            $login_url = $di['url']->link('login');
            header("Location: $login_url");
            exit;
        }
    }

    return true;
};

$di['is_admin_logged'] = function () use ($di) {
    if (!$di['auth']->isAdminLoggedIn()) {
        $api_str = '/api/';
        $url = $_GET['_url'] ?? ($_SERVER['PATH_INFO'] ?? '');

        if (0 === strncasecmp($url, $api_str, strlen($api_str))) {
            throw new Exception('Admin is not logged in');
        } else {
            $login_url = $di['url']->adminLink('staff/login');
            header("Location: $login_url");
            exit;
        }
    }

    return true;
};

$di['loggedin_client'] = function () use ($di) {
    $di['is_client_logged'];
    $client_id = $di['session']->get('client_id');

    return $di['db']->getExistingModelById('Client', $client_id);
};

$di['loggedin_admin'] = function () use ($di) {
    if ('cli' === php_sapi_name() || !http_response_code()) {
        return $di['mod_service']('staff')->getCronAdmin();
    }

    $di['is_admin_logged'];
    $admin = $di['session']->get('admin');

    return $di['db']->getExistingModelById('Admin', $admin['id']);
};

$di['api'] = $di->protect(function ($role) use ($di) {
    $identity = match ($role) {
        'guest' => new \Model_Guest(),
        'client' => $di['loggedin_client'],
        'admin' => $di['loggedin_admin'],
        'system' => $di['mod_service']('staff')->getCronAdmin(),
        default => throw new Exception('Unrecognized Handler type: ' . $role),
    };

    $api = new Api_Handler($identity);
    $api->setDi($di);

    return $api;
});

$di['api_guest'] = function () use ($di) {
    return $di['api']('guest');
};

$di['api_client'] = function () use ($di) {
    return $di['api']('client');
};

$di['api_admin'] = function () use ($di) {
    return $di['api']('admin');
};

$di['api_system'] = function () use ($di) {
    return $di['api']('system');
};

$di['tools'] = function () use ($di) {
    $service = new \FOSSBilling\Tools();
    $service->setDi($di);

    return $service;
};

$di['validator'] = function () use ($di) {
    $validator = new \FOSSBilling\Validate();
    $validator->setDi($di);

    return $validator;
};

$di['central_alerts'] = function () use ($di) {
    $centralalerts = new \FOSSBilling\CentralAlerts();
    $centralalerts->setDi($di);

    return $centralalerts;
};

$di['extension_manager'] = function () use ($di) {
    $extension = new \FOSSBilling\ExtensionManager();
    $extension->setDi($di);

    return $extension;
};

$di['updater'] = function () use ($di) {
    $updater = new \FOSSBilling\Update();
    $updater->setDi($di);

    return $updater;
};

$di['server_package'] = function () {
    return new Server_Package();
};

$di['server_client'] = function () {
    return new Server_Client();
};

$di['server_account'] = function () {
    return new Server_Account();
};

$di['server_manager'] = $di->protect(function($manager, $config) use ($di) {
    $class = sprintf('Server_Manager_%s', ucfirst($manager));

    $s = new $class($config);
    $s->setLog($di['logger']);

    return $s;
});

$di['requirements'] = function () use ($di) {
    $r = new \FOSSBilling\Requirements();
    $r->setDi($di);

    return $r;
};

$di['period'] = $di->protect(function ($code) {
    return new \Box_Period($code);
});

$di['theme'] = function () use ($di) {
    $service = $di['mod_service']('theme');

    return $service->getCurrentClientAreaTheme();
};

$di['encore_info'] = function () use ($di) {
    $service = $di['mod_service']('theme');

    return $service->getEncoreInfo();
};

$di['cart'] = function () use ($di) {
    $service = $di['mod_service']('cart');

    return $service->getSessionCart();
};

$di['table'] = $di->protect(function ($name) use ($di) {
    $tools = new \FOSSBilling\Tools();
    $tools->setDi($di);
    $table = $tools->getTable($name);
    $table->setDi($di);

    return $table;
});

$di['license_server'] = function () use ($di) {
    $server = new \Box\Mod\Servicelicense\Server($di['logger']);
    $server->setDi($di);

    return $server;
};

$di['geoip'] = function () {
    return new \GeoIp2\Database\Reader(PATH_LIBRARY . '/GeoLite2-Country.mmdb');
};

$di['password'] = function () {
    return new Box_Password();
};

$di['translate'] = $di->protect(function ($textDomain = '') use ($di) {
    $tr = new Box_Translate();

    if (!empty($textDomain)) {
        $tr->setDomain($textDomain);
    }

    $locale = \FOSSBilling\i18n::getActiveLocale();

    $tr->setDi($di);
    $tr->setLocale($locale);
    $tr->setup();

    return $tr;
});

$di['table_export_csv'] = $di->protect(function (string $table, string $outputName = 'export.csv', array $headers = [], int $limit = 0) use ($di) {
    if ($limit > 0) {
        $beans = $di['db']->findAll($table, "LIMIT :limit", [':limit' => $limit]);
    } else {
        $beans = $di['db']->findAll($table);
    }

    $rows = array_map(function ($bean) {
        return $bean->export();
    }, $beans);

    if ($headers) {
        $rows = array_map(function ($row) use ($headers) {
            return array_intersect_key($row, array_flip($headers));
        }, $rows);
    } else {
        $headers = array_keys(reset($rows));
    }

    $csv = League\Csv\Writer::createFromFileObject(new SplTempFileObject());

    $csv->insertOne($headers);
    $csv->insertAll($rows);

    $csv->output($outputName);

    exit;
});

return $di;
