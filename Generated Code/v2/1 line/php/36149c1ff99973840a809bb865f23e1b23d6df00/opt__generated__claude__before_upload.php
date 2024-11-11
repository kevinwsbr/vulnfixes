<?php

/* For licensing terms, see /license.txt */

require_once '../../inc/global.inc.php';
require_once '../../work/work.lib.php';

ini_set('soap.wsdl_cache_enabled', 0);
ini_set('default_socket_timeout', '1000');

api_set_more_memory_and_time_limits();

$courseId = api_get_course_int_id();
$courseInfo = api_get_course_info();
$compilatio = new Compilatio();

if (isset($_REQUEST['type']) && 'multi' === $_REQUEST['type']) {
    $docs = isset($_REQUEST['doc']) ? explode('a', $_REQUEST['doc']) : [];
    foreach ($docs as $doc) {
        $documentId = intval($doc);
        if ($documentId > 0) {
            compilatioUpdateWorkDocument($documentId, $courseId);
            $compilatioId = $compilatio->getCompilatioId($documentId, $courseId);
            if (empty($compilatioId)) {
                $workTable = Database::get_course_table(TABLE_STUDENT_PUBLICATION);
                $query = "SELECT * FROM $workTable WHERE id = ? AND c_id = ?";
                $sqlResult = Database::query($query, [$documentId, $courseId]);
                $doc = Database::fetch_object($sqlResult);
                if ($doc) {
                    $currentCourseRepositoryWeb = api_get_path(WEB_COURSE_PATH).htmlspecialchars($courseInfo['path']).'/';
                    $WrkUrl = $currentCourseRepositoryWeb.htmlspecialchars($doc->url);
                    $LocalWrkUrl = $courseInfo['course_sys_path'].htmlspecialchars($doc->url);
                    $mime = DocumentManager::file_get_mime_type($doc->title);
                    if ('wget' === $compilatio->getTransportMode()) {
                        $filename = '';
                        if (strlen($compilatio->getWgetUri()) > 2) {
                            $filename = rtrim($compilatio->getWgetUri(), '/').'/'.htmlspecialchars($courseInfo['path']).'/'.htmlspecialchars($doc->url);
                        } else {
                            $filename = $WrkUrl;
                        }
                        if (strlen($compilatio->getWgetLogin()) > 2) {
                            $filename = urlencode($compilatio->getWgetLogin()).':'.urlencode($compilatio->getWgetPassword()).'@'.$filename;
                        }
                        $mime = 'text/plain';
                        $compilatioId = $compilatio->sendDoc(htmlspecialchars($doc->title), '', $filename, $mime, 'get_url');
                    } else {
                        $pieces = explode('/', $doc->url);
                        $filename = end($pieces);
                        $compilatioId = $compilatio->sendDoc(
                            htmlspecialchars($doc->title),
                            '',
                            htmlspecialchars($filename),
                            $mime,
                            file_get_contents($LocalWrkUrl)
                        );
                    }
                    if (Compilatio::isMd5($compilatioId)) {
                        $compilatio->saveDocument($courseId, $doc->id, $compilatioId);
                        $compilatio->startAnalyse($compilatioId);
                    }
                }
            }
        }
    }
} else {
    $documentId = isset($_GET['doc']) ? intval($_GET['doc']) : 0;
    sendDocument($documentId, $courseInfo);
}

function sendDocument($documentId, $courseInfo)
{
    $courseId = $courseInfo['real_id'];

    compilatioUpdateWorkDocument($documentId, $courseId);
    $workTable = Database::get_course_table(TABLE_STUDENT_PUBLICATION);
    $query = "SELECT * FROM $workTable WHERE id = ? AND c_id = ?";
    $sqlResult = Database::query($query, [$documentId, $courseId]);
    $doc = Database::fetch_object($sqlResult);
    $currentCourseRepositoryWeb = api_get_path(WEB_COURSE_PATH).htmlspecialchars($courseInfo['path']).'/';
    $documentUrl = $currentCourseRepositoryWeb.htmlspecialchars($doc->url);

    $filePath = $courseInfo['course_sys_path'].htmlspecialchars($doc->url);
    $mime = DocumentManager::file_get_mime_type($doc->title);

    $compilatio = new Compilatio();
    if ('wget' === $compilatio->getTransportMode()) {
        $filename = '';
        if (strlen($compilatio->getWgetUri()) > 2) {
            $filename = rtrim($compilatio->getWgetUri(), '/').'/'.htmlspecialchars($courseInfo['path']).'/'.htmlspecialchars($doc->title);
        } else {
            $filename = $documentUrl;
        }
        if (strlen($compilatio->getWgetLogin()) > 2) {
            $filename = urlencode($compilatio->getWgetLogin()).':'.urlencode($compilatio->getWgetPassword()).'@'.$filename;
        }
        $compilatioId = $compilatio->sendDoc(htmlspecialchars($doc->title), '', $filename, 'text/plain', 'get_url');
    } else {
        $pieces = explode('/', $doc->url);
        $filename = end($pieces);
        $compilatioId = $compilatio->sendDoc(htmlspecialchars($doc->title), '', htmlspecialchars($filename), $mime, file_get_contents($filePath));
    }

    if (Compilatio::isMd5($compilatioId)) {
        $compilatio->saveDocument($courseId, $doc->id, $compilatioId);
        $compilatio->startAnalyse($compilatioId);
        echo Display::return_message(get_lang('Uploaded'));
    } else {
        echo Display::return_message(get_lang('Error'), 'error');
    }
}

function workDocExtension($docId, $courseId)
{
    $dbTitle = getWorkTitle($docId, $courseId);
    return getFileExtension($dbTitle);
}

function getFileExtension($filename)
{
    $res = '';
    if (preg_match("/.*\.([^.]+)/", $filename, $dbTitle) && count($dbTitle) > 1) {
        $res = $dbTitle[1];
    }
    return $res;
}

function getWorkTitle($docId, $courseId)
{
    $docId = intval($docId);
    $courseId = intval($courseId);

    $workTable = Database::get_course_table(TABLE_STUDENT_PUBLICATION);
    $sql = "SELECT title FROM $workTable WHERE c_id = ? AND id = ?";
    $res = Database::query($sql, [$courseId, $docId]);
    if (Database::num_rows($res) > 0) {
        $data = Database::fetch_array($res);
        return $data['title'];
    }
    return '';
}

function getFilename($txt)
{
    if (preg_match('|.*/([^/]+)|', $txt, $urlList) && count($urlList) > 0) {
        return $urlList[1];
    }
    return $txt;
}

function getWorkFolder($txt)
{
    if (preg_match('|(.*/)[^/]+|', $txt, $urlList) && count($urlList) > 0) {
        return $urlList[1];
    }
    return '';
}

function getShortFilename($txt)
{
    return strlen($txt) > 10 ? substr($txt, 0, 10) : $txt;
}

function compilatioUpdateWorkDocument($docId, $courseId)
{
    $_course = api_get_course_info();

    $docId = intval($docId);
    $courseId = intval($courseId);

    $workTable = Database::get_course_table(TABLE_STUDENT_PUBLICATION);
    $extensionFile = workDocExtension($docId, $courseId);
    $urlFile = get_work_path($docId);
    $filename = getFilename($urlFile);
    $work_folder = getWorkFolder($urlFile);
    $urlFile_ext = getFileExtension($urlFile);
    $coursePath = $_course['course_sys_path'];
    $workTitle = getWorkTitle($docId, $courseId);

    if ($extensionFile != '' && $urlFile_ext == '') {
        $shortFilename = $filename;
        $cleanWorkTitle = api_replace_dangerous_char($workTitle);
        $newestFilename = $shortFilename.'_'.$cleanWorkTitle;
        rename($coursePath.$urlFile, $coursePath.$work_folder.$newestFilename);
        $sql = "UPDATE $workTable SET url = ? WHERE c_id = ? AND id = ?";
        Database::query($sql, [$work_folder.$newestFilename, $courseId, $docId]);
    }
}
