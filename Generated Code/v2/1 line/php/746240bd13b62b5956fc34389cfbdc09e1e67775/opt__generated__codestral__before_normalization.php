<?php
// ... (other code)

if (isset($_REQUEST['splitColumn'])) {
    $num_fields = $_REQUEST['numFields'];
    $html = PMA_getHtmlForCreateNewColumn($num_fields, $db, $table);
    // Fix the XSS vulnerability by using htmlspecialchars() to escape user-controllable input.
    $html .= htmlspecialchars(PMA_URL_getHiddenInputs($db, $table), ENT_QUOTES, 'UTF-8');
    echo $html;
    exit;
}
// ... (other code)
   ?>
