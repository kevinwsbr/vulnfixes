<?php

require_once("../../../../exponent.php");
if (empty($user->id)) {
    exit();
}

if (DEVELOPMENT) {
    ini_set('max_execution_time', 0);
} 

ini_set('max_file_uploads', FM_SIMLIMIT);

include BASE . 'external/elFinder/php/elFinderConnector.class.php';
include BASE . 'external/elFinder/php/elFinder.class.php';
include BASE . 'external/elFinder/php/elFinderPlugin.php';
include BASE . 'framework/modules/file/connector/elFinderExponent.class.php';
include BASE . 'external/elFinder/php/elFinderVolumeDriver.class.php';
include BASE . 'external/elFinder/php/elFinderVolumeLocalFileSystem.class.php';
include BASE . 'framework/modules/file/connector/elFinderVolumeExponent.class.php';

define('ELFINDER_IMG_PARENT_URL', PATH_RELATIVE . 'external/elFinder/');

function access($attr, $path, $data, $volume, $isDir) {
    return strpos(basename($path), '.') === 0       
        ? !($attr == 'read' || $attr == 'write')    
        :  null;                                    
}

function validName($name) {
    return strpos($name, '.') !== 0;
}

$opts = array(
    'locale' => LOCALE . '.' . LANG_CHARSET,
    'bind'   => array(
        'mkdir mkfile rename duplicate upload rm paste' => 'logger',
        'upload.presave' => array(
            'Plugin.AutoResize.onUpLoadPreSave',
        ),
    ),
    'plugin' => array(
        'AutoResize' => array(
            'enable'     => UPLOAD_WIDTH,
            'maxWidth'   => UPLOAD_WIDTH,
            'maxHeight'  => UPLOAD_WIDTH,
            'quality'    => THUMB_QUALITY,
            'targetType' => IMG_GIF | IMG_JPG | IMG_PNG | IMG_WBMP,
        ),
    ),
    'debug'  => DEVELOPMENT,
    'callbackWindowURL' => makeLink(array('controller'=>'file','action'=>'picker','ajax_action'=>1)),

    'roots'  => array(
        array(
            'driver'          => 'Exponent',
            'path'            => BASE . 'files/',
            'URL'             => URL_FULL . 'files/',
            'dirMode'         => octdec(DIR_DEFAULT_MODE_STR + 0),
            'fileMode'        => octdec(FILE_DEFAULT_MODE_STR + 0),
            'detectDirIcon'   => '.foldericon.png',
            'keepTimestamp'   => array('copy', 'move'),
            'alias'           => 'files',
            'disabled'        => array('netmount'),
            'accessControl'   => 'access',
            'uploadAllow'     => array(
                // Allowed MIME types here
            ),
            'uploadDeny'      => array(
                'application/x-shockwave-flash'
            ),
            'uploadOrder'     => 'allow,deny',
            'uploadOverwrite' => true,
            'copyJoin'        => true,
            'tmbCrop'         => false,
            'tmbPath'         => BASE . 'tmp' . DIRECTORY_SEPARATOR . 'elfinder',
            'tmbURL'          => URL_FULL . 'tmp/elfinder/',
            'tmbPathMode'     => octdec(DIR_DEFAULT_MODE_STR + 0),
            'tmbBgColor'      => 'transparent',
            'tmbSize'         => FM_THUMB_SIZE,
            'quarantine'      => '..' . DIRECTORY_SEPARATOR . 'tmp' . DIRECTORY_SEPARATOR . 'elfinder' . DIRECTORY_SEPARATOR . '.quarantine',
            'acceptedName'    => '/^[^\.].*$/',
            'utf8fix'         => false,
            'attributes'      => array(
                array(
                    'pattern' => '/^\/\./',
                    'read'    => false,
                    'write'   => false,
                    'hidden'  => true,
                    'locked'  => true
                )
            )
        )
    )
);

$connector = new elFinderConnector(new elFinderExponent($opts), true);
$connector->run();
