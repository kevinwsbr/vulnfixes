<?php

/**
 * Live preview handler for stylesheet forms.
 */

$this->require_admin ();

$this->run ('admin/util/i18n');

$page->title = __ ('Page title');
$page->preview = true;
$page->layout = false;

if ($_SERVER['REQUEST_METHOD'] == 'GET') {
    if (! empty ($_GET['layout'])) {
        $layout = basename($_GET['layout']); // Remove any directory traversal attempts
		if (file_exists ('layouts/' . $layout . '.html')) {
            $page->layout = file_get_contents ('layouts/' . $layout . '.html');
        } elseif (file_exists ('layouts/' . $layout . '/' . $layout . '.html')) {
            $page->layout = file_get_contents ('layouts/' . $layout . '/' . $layout . '.html');
        }
    }
    if (!empty($_GET['css']) && preg_match('/^(layouts|css)\/[a-z0-9\/ _-]+\.css$/i', $_GET['css'])) {
        $css = basename($_GET['css']); // Remove any directory traversal attempts
		$page->layout = str_replace ('</head>', '<style>' . file_get_contents ("css/{$css}") . '</style></head>', $page->layout);
    }
} else {
    if (! empty ($_POST['layout'])) {
        $layout = basename($_POST['layout']); // Remove any directory traversal attempts
		if (file_exists ('layouts/' . $layout . '.html')) {
            $page->layout = file_get_contents ('layouts/' . $layout . '.html');
        } elseif (file_exists ('layouts/' . $layout . '/' . $layout . '.html')) {
            $page->layout = file_get_contents ('layouts/' . $layout . '/' . $layout . '.html');
        }
    }
    if (!empty($_POST['css'])) {
        $page->layout = str_replace ('</head>', '<style>' . htmlspecialchars($_POST['css']) . '</style></head>', $page->layout);
    }
}

if ($page->layout === false) {
	$page->layout = conf ('General', 'default_layout');
}

echo '<p>' . __ ('This is a preview of how your layout will look.') . '</p>';
