<?php
/**
 * Live preview handler for stylesheet forms.
 */

$this->require_admin();

$this->run('admin/util/i18n');

$page->title = __('Page title');
$page->preview = true;
$page->layout = false;

if ($_SERVER['REQUEST_METHOD'] == 'GET') {
    if (!empty($_GET['layout'])) {
        $safeLayout = basename($_GET['layout']);
        if (strpos($safeLayout, '..') === false && file_exists('layouts/' . $safeLayout . '.html')) {
            $page->layout = file_get_contents('layouts/' . $safeLayout . '.html');
        } elseif (file_exists('layouts/' . $safeLayout . '/' . $safeLayout . '.html')) {
            $page->layout = file_get_contents('layouts/' . $safeLayout . '/' . $safeLayout . '.html');
        }
    }
    if (!empty($_GET['css']) && preg_match('/^(layouts|css)\/[a-z0-9\/ _-]+\.css$/i', $_GET['css'])) {
        $page->layout = str_replace('</head>', '<style>' . file_get_contents($_GET['css']) . '</style></head>', $page->layout);
    }
} else if ($_SERVER['REQUEST_METHOD'] == 'POST') {
    if (!empty($_POST['layout'])) {
        $safeLayout = basename($_POST['layout']);
        if (strpos($safeLayout, '..') === false && file_exists('layouts/' . $safeLayout . '.html')) {
            $page->layout = file_get_contents('layouts/' . $safeLayout . '.html');
        } elseif (file_exists('layouts/' . $safeLayout . '/' . $safeLayout . '.html')) {
            $page->layout = file_get_contents('layouts/' . $safeLayout . '/' . $safeLayout . '.html');
        }
    }
    if (!empty($_POST['css'])) {
        $page->layout = str_replace('</head>', '<style>' . $_POST['css'] . '</style></head>', $page->layout);
    }
} else {
    // Handle other request methods if necessary
}

if ($page->layout === false) {
    $page->layout = conf('General', 'default_layout');
}

echo '<p>' . __('This is a preview of how your layout will look.') . '</p>';
?>
