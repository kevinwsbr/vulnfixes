<?php
header('Content-Type: application/json');

// Validate user session and CSRF token
if (!mw()->user_manager->session_id() || !mw()->user_manager->csrf_validate($_GET)) {
    header("HTTP/1.1 401 Unauthorized");
    die(json_encode([
        'jsonrpc' => '2.0',
        'error' => [
            'code' => 98,
            'message' => 'Unauthorized'
        ]
    ]));
}

// Only allow admin uploads
if (!is_admin()) {
    header("HTTP/1.1 401 Unauthorized");
    die(json_encode([
        'jsonrpc' => '2.0',
        'error' => [
            'code' => 111,
            'message' => 'Only admin can upload.'
        ]
    ]));
}

$files_utils = new \MicroweberPackages\Utils\System\Files();

// Validate file extension
$fileName = isset($_REQUEST['name']) ? $_REQUEST['name'] : '';
$fileExt = strtolower(get_file_extension($fileName));

if ($files_utils->is_dangerous_file($fileName)) {
    header("HTTP/1.1 401 Unauthorized");
    die(json_encode([
        'jsonrpc' => '2.0',
        'error' => [
            'code' => 100,
            'message' => 'You cannot upload scripts or executable files'
        ]
    ]));
}

// Set upload path
$targetPath = media_uploads_path();
$targetPath = normalize_path($targetPath, 0);

if (isset($_REQUEST['path']) && trim($_REQUEST['path']) != '' && trim($_REQUEST['path']) != 'false') {
    $path = urldecode($_REQUEST['path']);
    $path = html_entity_decode($path);
    $path = htmlspecialchars_decode($path, ENT_NOQUOTES);
    $path = str_replace('%2F', '/', $path);
    $path = normalize_path($path, 0);
    $path = str_replace('..', '', $path);
    $path = str_replace(userfiles_path(), '', $path);
    $targetPath = media_uploads_path() . DS . $path;
    $targetPath = normalize_path($targetPath, 1);
}

$targetDir = $targetPath;
if (!is_dir($targetDir)) {
    mkdir_recursive($targetDir);
}

// Handle file upload
$chunk = isset($_REQUEST['chunk']) ? intval($_REQUEST['chunk']) : 0;
$chunks = isset($_REQUEST['chunks']) ? intval($_REQUEST['chunks']) : 0;

$fileName = isset($_REQUEST['name']) ? $_REQUEST['name'] : '';
$fileName = \MicroweberPackages\Helper\URLify::filter($fileName);
$fileName = preg_replace('/[^\w\._]+/', '_', $fileName);
$fileName = str_replace(['(', ')', "'", "!", "`", "*", "#"], '_', $fileName);
$fileName = str_replace(' ', '_', $fileName);
$fileName = str_replace('..', '.', $fileName);
$fileName = strtolower($fileName);
$fileName = mw()->url_manager->clean_url_wrappers($fileName);

$filePath = $targetDir . DIRECTORY_SEPARATOR . $fileName;

if ($chunk == 0) {
    $filePath .= '.part';
}

// Open temp file
$out = fopen($filePath, $chunk == 0 ? 'wb' : 'ab');
if (!$out) {
    header("HTTP/1.1 500 Internal Server Error");
    die(json_encode([
        'jsonrpc' => '2.0',
        'error' => [
            'code' => 102,
            'message' => 'Failed to open output stream.'
        ]
    ]));
}

// Read binary input stream and append it to temp file
$in = fopen('php://input', 'rb');
if (!$in) {
    header("HTTP/1.1 500 Internal Server Error");
    die(json_encode([
        'jsonrpc' => '2.0',
        'error' => [
            'code' => 101,
            'message' => 'Failed to open input stream.'
        ]
    ]));
}

while ($buff = fread($in, 4096)) {
    fwrite($out, $buff);
}

fclose($in);
fclose($out);

// Check if file has been uploaded
if (!$chunks || $chunk == $chunks - 1) {
    // Strip the temp .part suffix off 
    rename($filePath, str_replace('.part', '', $filePath));
    
    // Validate uploaded file
    $filePath = str_replace('.part', '', $filePath);
    
    if (!is_file($filePath)) {
        header("HTTP/1.1 500 Internal Server Error");
        die(json_encode([
            'jsonrpc' => '2.0',
            'error' => [
                'code' => 103,
                'message' => 'Failed to move uploaded file.'
            ]
        ]));
    }
    
    // Return file info
    $fileSize = filesize($filePath);
    $fileName = basename($filePath);
    $fileUrl = mw()->url_manager->link_to_file($filePath);
    
    echo json_encode([
        'jsonrpc' => '2.0',
        'result' => [
            'src' => $fileUrl,
            'name' => $fileName,
            'size' => $fileSize
        ]
    ]);
}
else {
    // Return chunked upload status
    echo json_encode([
        'jsonrpc' => '2.0',
        'result' => null
    ]);
}

exit;
