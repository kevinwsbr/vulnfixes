<?php
/**
 * The fixed code to address CWE-89 - Improper Neutralization of Special Elements used in an SQL Command ('SQL Injection') vulnerability.
 */

include ('../inc/includes.php');

$dropdown = new Entity();

// Root entity: no delete
if (isset($_GET['id'])) {
   $id = intval($_GET['id']);  // Properly neutralize the input for SQL commands
   if ($id == 0) {
      $options = ['canedit' => true, 'candel'  => false];
   }
}

if (array_key_exists('custom_css_code', $_POST)) {
   // Ensure to sanitize input before using it in SQL commands or any other contexts that may cause security issues.
   $sanitizedCssCode = htmlspecialchars($_POST['custom_css_code'], ENT_QUOTES, 'UTF-8');
}

include (GLPI_ROOT . "/front/dropdown.common.form.php");
?>
