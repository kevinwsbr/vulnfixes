<?php

class admin_uploader extends AdminPanel {
    var $panelname = 'uploader';
    var $actions = array('default' => true);
}

class admin_uploader_default extends AdminPanelAction {
    var $events = array('upload');

    function main() {
        if ($f = sess_remove('admin_uploader_files')) {
            $this->smarty->assign('uploaded_files', $f);
        }
    }

    function onupload() {
        if (!user_loggedin()) {
            utils_redirect("login.php");
            exit();
        }

        if (!file_exists(IMAGES_DIR)) {
            if (!fs_mkdir(IMAGES_DIR, 0755, true)) {
                return -1;
            }
        }

        if (!file_exists(ATTACHS_DIR)) {
            if (!fs_mkdir(ATTACHS_DIR, 0755, true)) {
                return -1;
            }
        }

        $allowed_extensions = array('jpg', 'gif', 'png', 'jpeg');
        $max_file_size = 5 * 1024 * 1024; // 5MB

        $uploaded_files = array();
        $success = true;

        foreach ($_FILES["upload"]["error"] as $key => $error) {
            if ($error != UPLOAD_ERR_OK) {
                continue;
            }

            $tmp_name = $_FILES["upload"]["tmp_name"][$key];
            $name = $_FILES["upload"]["name"][$key];
            $size = $_FILES["upload"]["size"][$key];

            if ($size > $max_file_size) {
                $success = false;
                continue;
            }

            $ext = strtolower(pathinfo($name, PATHINFO_EXTENSION));
            if (!in_array($ext, $allowed_extensions)) {
                $success = false;
                continue;
            }

            $finfo = finfo_open(FILEINFO_MIME_TYPE);
            $mime = finfo_file($finfo, $tmp_name);
            finfo_close($finfo);

            $allowed_mimes = array('image/jpeg', 'image/gif', 'image/png');
            if (!in_array($mime, $allowed_mimes)) {
                $success = false;
                continue;
            }

            $name = sanitize_title(pathinfo($name, PATHINFO_FILENAME)) . '.' . $ext;
            $target = IMAGES_DIR . '/' . $name;

            if (move_uploaded_file($tmp_name, $target)) {
                chmod($target, 0644);
                $uploaded_files[] = $name;
            } else {
                $success = false;
            }
        }

        $this->smarty->assign('success', $success ? 1 : -1);
        $this->smarty->assign('uploaded_files', $uploaded_files);
        sess_add('admin_uploader_files', $uploaded_files);

        return 1;
    }
}
