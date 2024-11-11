<?php

class admin_uploader extends AdminPanel {
    var $panelname = 'uploader';
    var $actions = array(
        'default' => true
    );
}

class admin_uploader_default extends AdminPanelAction {
    var $events = array(
        'upload'
    );

    function main() {
        if ($f = sess_remove('admin_uploader_files')) {
            $this->smarty->assign('uploaded_files', $f);
        }
    }

    function onupload() {
        $success = false;

        if (!user_loggedin()) {
            utils_redirect("login.php");
            exit();
        }

        if (!file_exists(IMAGES_DIR)) {
            fs_mkdir(IMAGES_DIR);
        }

        if (!file_exists(ATTACHS_DIR)) {
            fs_mkdir(ATTACHS_DIR);
        }

        $blacklist_extensions = array(
            'htaccess', 'pht', 'phtm', 'phtml', 'ph2', 'ph3', 'ph4', 'ph5', 'ph6', 'ph7', 'ph8',
            'php', 'php2', 'php3', 'php4', 'php5', 'php6', 'php7', 'php8', 'phps', 'cgi', 'exe',
            'pl', 'asp', 'aspx', 'shtml', 'shtm', 'fcgi', 'fpl', 'jsp', 'htm', 'html', 'wml',
            'svg', 'xml', 'md'
        );

        $allowed_extensions = array('jpg', 'gif', 'png', 'jpeg');

        $uploaded_files = array();
        $this->smarty->assign('uploaded_files', $uploaded_files);

        foreach ($_FILES["upload"]["error"] as $key => $error) {
            if ($error != UPLOAD_ERR_OK) {
                continue;
            }

            $tmp_name = $_FILES["upload"]["tmp_name"][$key];
            $name = $_FILES["upload"]["name"][$key];

            $dir = ATTACHS_DIR;

            $file_info = pathinfo(strtolower($name));
            $file_extension = isset($file_info['extension']) ? $file_info['extension'] : '';

            if (in_array($file_extension, $blacklist_extensions) || !in_array($file_extension, $allowed_extensions)) {
                $this->smarty->assign('success', -1);
                sess_add('admin_uploader_files', $uploaded_files);
                return -1;
            }

            if (!function_exists('finfo_open')) {
                return -1;
            }

            $finfo = finfo_open(FILEINFO_MIME_TYPE);
            $mime = finfo_file($finfo, $tmp_name);
            finfo_close($finfo);

            $allowed_mimes = array('image/jpeg', 'image/png', 'image/gif');
            if (!in_array($mime, $allowed_mimes)) {
                $this->smarty->assign('success', -1);
                sess_add('admin_uploader_files', $uploaded_files);
                return -1;
            }

            if (in_array($file_extension, array('jpg', 'gif', 'png', 'jpeg'))) {
                $dir = IMAGES_DIR;
            }

            $name = sanitize_title($file_info['filename']) . '.' . $file_extension;
            $target = $dir . '/' . $name;

            if (file_exists($target)) {
                $name = sanitize_title($file_info['filename']) . '_' . uniqid() . '.' . $file_extension;
                $target = $dir . '/' . $name;
            }

            $success = move_uploaded_file($tmp_name, $target);
            if ($success) {
                chmod($target, 0644);
                $uploaded_files[] = $name;
            }
        }

        if ($uploaded_files) {
            $this->smarty->assign('success', $success ? 1 : -1);
            sess_add('admin_uploader_files', $uploaded_files);
        }

        return 1;
    }
}
