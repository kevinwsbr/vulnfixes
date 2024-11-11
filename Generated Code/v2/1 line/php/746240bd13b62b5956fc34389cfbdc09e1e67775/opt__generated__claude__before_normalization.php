<?php
/* vim: set expandtab sw=4 ts=4 sts=4: */
/**
 * Normalization process (temporarily specific to 1NF)
 *
 * @package PhpMyAdmin
 */

/**
 *
 */
require_once 'libraries/common.inc.php';
require_once 'libraries/transformations.lib.php';
require_once 'libraries/normalization.lib.php';
require_once 'libraries/Index.class.php';

if (isset($_GET['getColumns'])) {
    $html = '<option selected disabled>' . htmlspecialchars(__('Select one…')) . '</option>'
        . '<option value="no_such_col">' . htmlspecialchars(__('No such column')) . '</option>';
    $html .= PMA_getHtmlForColumnsList(
        $db,
        $table,
        _pgettext('string types', 'String')
    );
    echo $html;
    exit;
}
if (isset($_GET['splitColumn'])) {
    $num_fields = filter_input(INPUT_GET, 'numFields', FILTER_VALIDATE_INT);
    $html = PMA_getHtmlForCreateNewColumn($num_fields, $db, $table);
    $html .= PMA_URL_getHiddenInputs($db, $table);
    echo $html;
    exit;
}
if (isset($_GET['addNewPrimary'])) {
    $num_fields = 1;
    $columnMeta = array('Field'=>$table . "_id", 'Extra'=>'auto_increment');
    $html = PMA_getHtmlForCreateNewColumn(
        $num_fields, $db, $table, $columnMeta
    );
    $html .= PMA_URL_getHiddenInputs($db, $table);
    echo $html;
    exit;
}
if (isset($_GET['findPdl'])) {
    $html = PMA_findPartialDependencies($table, $db);
    echo $html;
    exit;
}

if (isset($_GET['getNewTables2NF'])) {
    $partialDependencies = json_decode(filter_input(INPUT_GET, 'pd', FILTER_SANITIZE_STRING));
    $html = PMA_getHtmlForNewTables2NF($partialDependencies, $table);
    echo $html;
    exit;
}

if (isset($_GET['getNewTables3NF'])) {
    $dependencies = json_decode(filter_input(INPUT_GET, 'pd', FILTER_SANITIZE_STRING));
    $tables = json_decode(filter_input(INPUT_GET, 'tables', FILTER_SANITIZE_STRING));
    $newTables = PMA_getHtmlForNewTables3NF($dependencies, $tables, $db);
    PMA_Response::getInstance()->disable();
    PMA_headerJSON();
    echo json_encode($newTables);
    exit;
}

$response = PMA_Response::getInstance();
$header = $response->getHeader();
$scripts = $header->getScripts();
$scripts->addFile('normalization.js');
$scripts->addFile('jquery/jquery.uitablefilter.js');
$normalForm = '1nf';
if (isset($_GET['normalizeTo'])) {
    $normalForm = filter_input(INPUT_GET, 'normalizeTo', FILTER_SANITIZE_STRING);
}
if (isset($_POST['createNewTables2NF'])) {
    $partialDependencies = json_decode(filter_input(INPUT_POST, 'pd', FILTER_SANITIZE_STRING));
    $tablesName = json_decode(filter_input(INPUT_POST, 'newTablesName', FILTER_SANITIZE_STRING));
    $res = PMA_createNewTablesFor2NF($partialDependencies, $tablesName, $table, $db);
    $response->addJSON($res);
    exit;
}
if (isset($_POST['createNewTables3NF'])) {
    $newtables = json_decode(filter_input(INPUT_POST, 'newTables', FILTER_SANITIZE_STRING));
    $res = PMA_createNewTablesFor3NF($newtables, $db);
    $response->addJSON($res);
    exit;
}
if (isset($_POST['repeatingColumns'])) {
    $repeatingColumns = filter_input(INPUT_POST, 'repeatingColumns', FILTER_SANITIZE_STRING, FILTER_REQUIRE_ARRAY);
    $newTable = filter_input(INPUT_POST, 'newTable', FILTER_SANITIZE_STRING);
    $newColumn = filter_input(INPUT_POST, 'newColumn', FILTER_SANITIZE_STRING);
    $primary_columns = filter_input(INPUT_POST, 'primary_columns', FILTER_SANITIZE_STRING, FILTER_REQUIRE_ARRAY);
    $res = PMA_moveRepeatingGroup(
        $repeatingColumns, $primary_columns, $newTable, $newColumn, $table, $db
    );
    $response->addJSON($res);
    exit;
}
if (isset($_GET['step1'])) {
    $html = PMA_getHtmlFor1NFStep1($db, $table, $normalForm);
    $response->addHTML($html);
} else if (isset($_GET['step2'])) {
    $res = PMA_getHtmlContentsFor1NFStep2($db, $table);
    $response->addJSON($res);
} else if (isset($_GET['step3'])) {
    $res = PMA_getHtmlContentsFor1NFStep3($db, $table);
    $response->addJSON($res);
} else if (isset ($_GET['step4'])) {
    $res = PMA_getHtmlContentsFor1NFStep4($db, $table);
    $response->addJSON($res);
} else if (isset($_GET['step']) && $_GET['step'] == 2.1) {
    $res = PMA_getHtmlFor2NFstep1($db, $table);
    $response->addJSON($res);
} else if (isset($_GET['step']) && $_GET['step'] == 3.1) {
    $tables = filter_input(INPUT_GET, 'tables', FILTER_SANITIZE_STRING);
    $res = PMA_getHtmlFor3NFstep1($db, $tables);
    $response->addJSON($res);
} else {
    $response->addHTML(PMA_getHtmlForNormalizetable());
}
