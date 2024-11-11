<?php

namespace settings;

use uploader\UploadOnedrive;
use uploader\UploadGoogledrive;

class SettingController extends Controller {
    public $settings;
    public $storageTypes;
    public $storagesDir;
    
    public function __construct()
    {
        if(is_file(APP_PATH.'/config/.config.json')){
            $settings = json_decode(file_get_contents(APP_PATH.'/config/.config.json'), true);
        } else {
            if(is_file(APP_PATH.'/config/config-local.php')){
                $settings = require(APP_PATH.'/config/config-local.php');
            } else if(is_file(APP_PATH.'/config/config.php')){
                $settings = require(APP_PATH.'/config/config.php');
            } else {
                throw new \Exception('No config-local.php or config.php found in "config/" directory!');
            }
        }
        $this->settings = $settings;
        $this->storageTypes = $settings['storageTypes'];
        $this->storagesDir = APP_PATH.'/config/.settings';
    }
    
    public function getStorageParams($params){
        $key = filter_var($params['key'], FILTER_SANITIZE_STRING);
        $jsonFile = $this->storagesDir.'/storage-'.basename($key).'.json';
        if(is_file($jsonFile)){
            $columns = json_decode(file_get_contents($jsonFile), true);
            $code = 0;
        } else {
            $columns = [];
            if(isset($this->storageTypes[$key])){
                $columns = $this->storageTypes[$key];
            }
            $code = 1;
        }
        unset($columns['name']);
        
        $returnArr = [
            'code' => $code,
            'data' => $columns,
        ];
        $authorized = false;
        if(in_array($key, ['onedrive', 'googledrive', 'dropbox', 'imgur', 'azure', 'flickr'])){
            $config = $this->getMergeSettings();
            $constructorParams = ['config' => $config, 'argv' => '', 'uploadServer' => $key];
            $uploader = 'uploader\\Upload' . ucfirst($key);
            $upload = new $uploader($constructorParams);
            $token = $upload->getAccessToken();
            $authUrl = '';
            if($token){
                $authorized = true;
            } else {
                $authUrl = $upload->getAuthorizationUrl();
            }
            
            $returnArr['oauth'] = [
                'authorized' => $authorized,
                'authUrl' => $authUrl,
            ];
        }
        return json_encode($returnArr);
    }
    
    public function setStorageParams($params){
        $key = filter_var($params['key'], FILTER_SANITIZE_STRING);
        unset($_POST['key']);
        foreach($_POST as &$val){
            $val = trim(filter_var($val, FILTER_SANITIZE_STRING));
        }
        if(in_array($key, ['github', 'gitee', 'gitlab'])){
            $arr = explode('/', $_POST['repo']);
            $_POST['repo'] = rtrim($arr[0]) . '/' . ltrim($arr[1]);
        }
        if(!is_dir($this->storagesDir)) {
            mkdir($this->storagesDir, 0755, true);
        }
        $jsonFile = $this->storagesDir.'/storage-'.basename($key).'.json';
        $config = json_encode($_POST, JSON_UNESCAPED_SLASHES);
        $config = str_replace('\u202a', '', $config);
        file_put_contents($jsonFile, $config);
        return json_encode([
            'code' => 0,
            'msg' => '保存成功！',
        ], JSON_UNESCAPED_UNICODE);
    }
    
    public function getGeneralSettings(){
        $generalSettingsFile = $this->storagesDir . '/general-settings.json';
        
        if(is_file($generalSettingsFile)){
            $generalSettings = json_decode(file_get_contents($generalSettingsFile), true);
            $storageTypeFromWebConfig = array_keys($generalSettings['storageType']);
            $storageTypeFromConfigFile = array_keys($this->settings['storageTypes']);
            $diffKeys = array_diff($storageTypeFromConfigFile, $storageTypeFromWebConfig);
            if(!empty($diffKeys)){
                foreach ($diffKeys as $diffKey){
                    $tmpStorageTypes = $this->settings['storageTypes'][$diffKey];
                    $generalSettings['storageType'][$diffKey] = [
                        'name' => isset($tmpStorageTypes['name']) ? $tmpStorageTypes['name'] : $diffKey
                    ];
                }
            }
        } else {
            $generalSettings = $this->settings;
            
            $storageType = [];
            foreach($this->storageTypes as $key=>$val){
                $storageType[$key] = [
                    'isActive' => strpos(strtolower($this->settings['storageType']), $key)===false ? '0' : '1',
                    'name' => (isset($val['name']) && $val['name']) ? $val['name'] : $key,
                ];
            }
            $generalSettings['storageType'] = $storageType;
        }
        
        $imageWatermarkFile = $this->storagesDir . '/image-watermark.json';
        if(is_file($imageWatermarkFile)){
            $imageWatermark = json_decode(file_get_contents($imageWatermarkFile), true);
        } else {
            $this->settings['watermark']['image']['watermark'] = '/static/watermark/'.$this->settings['watermark']['image']['watermark'];
            $imageWatermark = $this->settings['watermark']['image'];
        }
        
        $textWatermarkFile = $this->storagesDir . '/text-watermark.json';
        if(is_file($textWatermarkFile)){
            $textWatermark = json_decode(file_get_contents($textWatermarkFile), true);
        } else {
            $this->settings['watermark']['text']['fontFileName'] = $this->settings['watermark']['text']['fontFile'];
            $this->settings['watermark']['text']['fontFile'] = '/static/watermark/'.$this->settings['watermark']['text']['fontFile'];
            $textWatermark = $this->settings['watermark']['text'];
        }
        
        $customFormatFile = $this->storagesDir . '/customFormat.json';
        if(is_file($customFormatFile)){
            $customFormat = json_decode(file_get_contents($customFormatFile), true);
        } else {
            $customFormat = $this->settings['customFormat'];
        }
        
        $commonUsedDirFile = $this->storagesDir . '/common-used-dir.json';
        if(is_file($commonUsedDirFile)){
            $commonUsedDir = json_decode(file_get_contents($commonUsedDirFile), true);
        } else {
            $commonUsedDir = $this->settings['commonUsedDirs'];
        }
        
        $generalSettings['customFormat'] = $customFormat;
        $generalSettings['videoFormat'] = isset($generalSettings['videoFormat']) ? $generalSettings['videoFormat'] : $this->settings['videoFormat'];
        $generalSettings['audioFormat'] = isset($generalSettings['audioFormat']) ? $generalSettings['audioFormat'] : $this->settings['audioFormat'];
        $generalSettings['watermark']['image'] = $imageWatermark;
        $generalSettings['watermark']['text'] = $textWatermark;
        $generalSettings['commonUsedDirs'] = $commonUsedDir;
        
        return json_encode([
            'code' => 0,
            'data' => $generalSettings,
        ], JSON_UNESCAPED_SLASHES);
    }
    
    public function setGeneralSettings(){
        if(!is_dir($this->storagesDir)) {
            mkdir($this->storagesDir, 0755, true);
        }
        $generalSettingsFile = $this->storagesDir.'/general-settings.json';
        $textWatermarkFile = $this->storagesDir.'/text-watermark.json';
        $imageWatermarkFile = $this->storagesDir.'/image-watermark.json';
        $customFormatFile = $this->storagesDir.'/customFormat.json';
        $commonUsedDirFile = $this->storagesDir . '/common-used-dir.json';
        
        $textWatermarkJson = json_encode($_POST['watermark']['text'], JSON_UNESCAPED_UNICODE);
        $imageWatermarkJson = json_encode($_POST['watermark']['image'], JSON_UNESCAPED_UNICODE);
        $customFormatJson = json_encode($_POST['customFormat'], JSON_UNESCAPED_UNICODE);
        
        $commonUsedDir = trim(filter_var($_POST['commonUsedDir'], FILTER_SANITIZE_STRING));
        $commonUsedDirs = [];
        if($commonUsedDir){
            $commonUsedDirs = explode("\n", $commonUsedDir);
            array_walk($commonUsedDirs, function(&$val, $key) use (&$commonUsedDirs){
                $val = trim($val);
                if($val == ''){
                    unset($commonUsedDirs[$key]);
                }
            });
        }
        $commonUsedDirJson = json_encode(array_values($commonUsedDirs), JSON_UNESCAPED_UNICODE);
        
        unset($_POST['watermark']['text']);
        unset($_POST['watermark']['image']);
        unset($_POST['customFormat']);
        unset($_POST['commonUsedDir']);
        
        !isset($_POST['storageType']) && $_POST['storageType'] = [];
        !isset($_POST['watermark']['useWatermark']) && $_POST['watermark']['useWatermark'] = 0;
        !isset($_POST['watermark']['type']) && $_POST['watermark']['type'] = '';
        foreach($_POST as &$val){
            if(is_string($val)){
                $val = trim(filter_var($val, FILTER_SANITIZE_STRING));
            }
        }
        $generalSettingsJson = json_encode($_POST, JSON_UNESCAPED_UNICODE);
        
        file_put_contents($textWatermarkFile, $textWatermarkJson);
        file_put_contents($imageWatermarkFile, $imageWatermarkJson);
        file_put_contents($customFormatFile, $customFormatJson);
        file_put_contents($generalSettingsFile, $generalSettingsJson);
        file_put_contents($commonUsedDirFile, $commonUsedDirJson);
        
        return json_encode([
            'code' => 0,
            'msg' => '保存成功',
        ], JSON_UNESCAPED_UNICODE);
    }
    
    public function getMergeSettings(){
        $storagesFiles = glob(APP_PATH.'/config/.settings/storage-*');
        $storageTypes = [];
        if(!empty($storagesFiles)){
            $backendStorageKeys = [];
            foreach($storagesFiles as $storagesFile){
                $key = str_replace('.json', '', substr($storagesFile, strrpos($storagesFile,'-') + 1));
                $backendStorageKeys[] = $key;
                $storageTypes[$key] = json_decode(file_get_contents($storagesFile), true);
            }
            $configStorageKeys = array_keys($this->settings['storageTypes']);
            $storageKeys = array_diff($configStorageKeys, $backendStorageKeys);
            if(!empty($storageKeys)){
                foreach ($storageKeys as $storageKey){
                    $storageTypes[$storageKey] = $this->settings['storageTypes'][$storageKey];
                }
            }
        } else {
            $storageTypes = $this->settings['storageTypes'];
        }
        foreach($storageTypes as $key => $storageType){
            if(isset($storageTypes[$key]['directory']) && $storageTypes[$key]['directory']){
                    $storageTypes[$key]['directory'] = strtr($storageTypes[$key]['directory'], ['{Y}'=>date('Y'), '{m}'=>date('m'), '{d}'=>date('d')]);
            }
        }
        
        $generalSettingsFile = $this->storagesDir . '/general-settings.json';
        
        if(is_file($generalSettingsFile)){
            $generalSettings = json_decode(file_get_contents($generalSettingsFile), true);
            $tmpStorageType = '';
            foreach($generalSettings['storageType'] as $key=>$val){
                if(isset($val['isActive']) && $val['isActive']=="1"){
                    $tmpStorageType .= ucfirst($key).',';
                }
            }
            $generalSettings['storageType'] = rtrim($tmpStorageType, ',');
        } else {
            $generalSettings = $this->settings;
        }
        
        $textWatermarkFile = $this->storagesDir . '/text-watermark.json';
        if(is_file($textWatermarkFile)){
            $textWatermark = json_decode(file_get_contents($textWatermarkFile), true);
        } else {
            $this->settings['watermark']['text']['fontFile'] = '/static/watermark/'.$this->settings['watermark']['text']['fontFile'];
            $textWatermark = $this->settings['watermark']['text'];
        }
        
        $imageWatermarkFile = $this->storagesDir . '/image-watermark.json';
        if(is_file($imageWatermarkFile)){
            $imageWatermark = json_decode(file_get_contents($imageWatermarkFile), true);
        } else {
            $this->settings['watermark']['image']['watermark'] = '/static/watermark/'.$this->settings['watermark']['image']['watermark'];
            $imageWatermark = $this->settings['watermark']['image'];
        }
        
        $customFormatFile = $this->storagesDir . '/customFormat.json';
        if(is_file($customFormatFile)){
            $customFormat = json_decode(file_get_contents($customFormatFile), true);
        } else {
            $customFormat = $this->settings['customFormat'];
        }
        
        $config = $generalSettings;
        $config['storageTypes'] = $storageTypes;
        
        $watermark = $generalSettings['watermark'];
        $watermark['text'] = $textWatermark;
        $watermark['image'] = $imageWatermark;
        $config['watermark'] = $watermark;
        
        $config['customFormat'] = $customFormat;
        return $config;
    }
    
    public function uploadWatermarkImage(){
        if(!isset($_FILES['watermark']['tmp_name'])){
            return json_encode([
                'code' => -1,
                'msg' => '上传出错',
            ]);
        }
        $file = $_FILES['watermark'];
        if($path = $this->uploadFile($file)){
            return json_encode([
                'code' => 0,
                'msg' => '上传成功',
                'path' => $path,
                'name' => $file['name'],
            ]);
        }
        return json_encode([
            'code' => -1,
            'msg' => '上传出错'
        ]);
    }
    
    public function uploadFontFile(){
        if(!isset($_FILES['font-file']['tmp_name'])){
            return json_encode([
                'code' => -1,
                'msg' => 'upload failed',
            ]);
        }
        $file = $_FILES['font-file'];
        if($path = $this->uploadFile($file)){
            return json_encode([
                'code' => 0,
                'msg' => 'upload success!',
                'path' => $path,
                'name' => $file['name'],
            ]);
        }
        return json_encode([
            'code' => -1,
            'msg' => 'upload failed!'
        ]);
    }
    
    public function uploadFile($file){
        $ext = mb_substr($file['name'], strrpos($file['name'], '.'));
        $newName = md5(uniqid(microtime(true))).$ext;
        $relativeDir = '/uploads/'.date('Y/m/d');
        $absDir = APP_PATH . $relativeDir;
        if(!is_dir($absDir)) {
            mkdir($absDir, 0755, true);
        }
        $path = $absDir.'/'.$newName;
        if(!move_uploaded_file($file['tmp_name'], $path)){
            return false;
        }
        return $relativeDir.'/'.$newName;
    }
    
    public function getDatabaseConfig(){
        $database = [];
        $generalSettingsFile = $this->storagesDir.'/general-settings.json';
        if(!is_file($generalSettingsFile)){
            if(isset($this->settings['database'])){
                $database = $this->settings['database'];
            }
        } else {
            $generalSettings = json_decode(file_get_contents($generalSettingsFile), true);
            if(isset($generalSettings['database'])){
                $database = $generalSettings['database'];
            }
        }
        
        return $database;
    }
    
    public function getCommonUsedDir() {
        $commonUsedDirsFile = $this->storagesDir . '/common-used-dir.json';
        if(is_file($commonUsedDirsFile)){
            $commonUsedDirs = json_decode(file_get_contents($commonUsedDirsFile), true);
        } else {
            $commonUsedDirs = $this->settings['commonUsedDirs'];
        }
        
        $curVal = '';
        $commonUsedDirsFile = $this->storagesDir . '/upload-dest-dir.json';
        if(is_file($commonUsedDirsFile)){
            $curVal = file_get_contents($commonUsedDirsFile);
        }
        
        return json_encode([
            'code' => 0,
            'data' => [
                'commonUsedDirs' => $commonUsedDirs,
                'curVal' => $curVal,
            ],
        ], JSON_UNESCAPED_SLASHES);
    }
    
    public function setAllStorageTypeDirectory() {
        $directory = trim(filter_var($_POST['directory'], FILTER_SANITIZE_STRING));
        
        $storagesFiles = glob($this->storagesDir . '/storage-*');
        $storageTypes = [];
        if(!empty($storagesFiles)){
            $backendStorageKeys = [];
            foreach($storagesFiles as $storagesFile){
                $key = str_replace('.json', '', substr($storagesFile, strrpos($storagesFile,'-') + 1));
                $backendStorageKeys[] = $key;
                $storageTypes[$key] = json_decode(file_get_contents($storagesFile), true);
            }
            $configStorageKeys = array_keys($this->settings['storageTypes']);
            $storageKeys = array_diff($configStorageKeys, $backendStorageKeys);
            if(!empty($storageKeys)){
                foreach ($storageKeys as $storageKey){
                    $storageTypes[$storageKey] = $this->settings['storageTypes'][$storageKey];
                }
            }
        } else {
            $storageTypes = $this->settings['storageTypes'];
        }
        
        foreach ($storageTypes as $key => $storageType){
            if(in_array($key, ['smms', 'imgur', 'weibo'])){
                continue;
            }
            $jsonFile = $this->storagesDir . '/storage-' . $key . '.json';
            $storageType['directory'] = $directory;
            file_put_contents($jsonFile, json_encode($storageType, JSON_UNESCAPED_SLASHES));
        }
        
        file_put_contents($this->storagesDir . '/upload-dest-dir.json', $directory);
        
        return json_encode([
            'code' => 0,
            'msg' => 'success',
        ]);
    }
    
    public function getAuthUrl($data){
        $config = $this->getMergeSettings();
        $key = ucfirst($data['key']);
        $constructorParams = ['config' => $config, 'argv' => '', 'uploadServer' => $key];
        $uploader = 'uploader\\Upload' . $key;
        $authUrl = (new $uploader($constructorParams))->getAuthorizationUrl();
        if(!session_id()) {
            session_start();
        }
        $_SESSION[$key]['redirectUri'] = filter_var($data['uri'], FILTER_SANITIZE_URL);
        return json_encode([
            'code' => 0,
            'authUrl' => $authUrl,
            'msg' => 'Please redirect to authUrl to ask for authorization.',
        ]);
    }
}
