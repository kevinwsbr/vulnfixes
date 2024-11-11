<?php

/**
 * Live preview handler for stylesheet forms.
 */

$this->require_admin();

$this->run('admin/util/i18n');

$page->title = __('Page title');
$page->preview = true;
$page->layout = false;

if ($_SERVER['REQUEST_METHOD'] === 'GET') {
    if (!empty($_GET['layout'])) {
        $layout = basename($_GET['layout']);
        $layoutPath = 'layouts/' . $layout . '.html';
        $nestedLayoutPath = 'layouts/' . $layout . '/' . $layout . '.html';
        
        if (file_exists($layoutPath)) {
            $page->layout = file_get_contents($layoutPath);
        } elseif (file_exists($nestedLayoutPath)) {
            $page->layout = file_get_contents($nestedLayoutPath);
        }
    }
    
    if (!empty($_GET['css']) && preg_match('/^(layouts|css)\/[a-z0-9\/ _-]+\.css$/i', $_GET['css'])) {
        $cssContent = file_get_contents($_GET['css']);
        $page->layout = str_replace('</head>', '<style>' . htmlspecialchars($cssContent, ENT_QUOTES, 'UTF-8') . '</style></head>', $page->layout);
    }
} elseif ($_SERVER['REQUEST_METHOD'] === 'POST') {
    if (!empty($_POST['layout'])) {
        $layout = basename($_POST['layout']);
        $layoutPath = 'layouts/' . $layout . '.html';
        $nestedLayoutPath = 'layouts/' . $layout . '/' . $layout . '.html';
        
        if (file_exists($layoutPath)) {
            $page->layout = file_get_contents($layoutPath);
        } elseif (file_exists($nestedLayoutPath)) {
            $page->layout = file_get_contents($nestedLayoutPath);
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
