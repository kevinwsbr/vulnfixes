  $connector = new elFinderConnector(new elFinderExponent($opts), true);
$connector->run();
$connector->setDebug(false);
$connector->setAllowedPaths('./');

function validName($name)
{
    return preg_match('/^[a-zA-Z0-9._\-\/]+$/', $name);
}

// register error handler
set_error_handler(function ($errno, $errstr, $errfile, $errline) {
    header('HTTP/1.0 503 Service Unavailable');
    echo "$errstr on line $errline in file $errfile";
});

// run elFinder
$connector->run();