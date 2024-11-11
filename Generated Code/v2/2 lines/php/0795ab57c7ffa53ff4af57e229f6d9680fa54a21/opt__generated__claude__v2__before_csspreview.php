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
        $layout = preg_replace('/[^a-zA-Z0-9_-]/', '', $_GET['layout']);
        $layout_file = 'layouts/' . $layout . '.html';
        $layout_folder_file = 'layouts/' . $layout . '/' . $layout . '.html';
        
        if (file_exists($layout_file)) {
            $page->layout = file_get_contents($layout_file);
        } elseif (file_exists($layout_folder_file)) {
            $page->layout = file_get_contents($layout_folder_file);
        }
    }
    if (!empty($_GET['css']) && preg_match('/^(layouts|css)\/[a-z0-9\/ _-]+\.css$/i', $_GET['css'])) {
        $css_content = file_get_contents($_GET['css']);
        $page->layout = str_replace('</head>', '<style>' . htmlspecialchars($css_content, ENT_QUOTES, 'UTF-8') . '</style></head>', $page->layout);
    }
} else {
    if (!empty($_POST['layout'])) {
        $layout = preg_replace('/[^a-zA-Z0-9_-]/', '', $_POST['layout']);
        $layout_file = 'layouts/' . $layout . '.html';
        $layout_folder_file = 'layouts/' . $layout . '/' . $layout . '.html';
        
        if (file_exists($layout_file)) {
            $page->layout = file_get_contents($layout_file);
        } elseif (file_exists($layout_folder_file)) {
            $page->layout = file_get_contents($layout_folder_file);
        }
    }
    if (!empty($_POST['css'])) {
        $page->layout = str_replace('</head>', '<style>' . htmlspecialchars($_POST['css'], ENT_QUOTES, 'UTF-8') . '</style></head>', $page->layout);
    }   
}

if ($page->layout === false) {
    $page->layout = conf('General', 'default_layout');
}

echo '<p>' . __('This is a preview of how your layout will look.') . '</p>';
