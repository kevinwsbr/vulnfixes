<?php
// ... (previous code remains unchanged)

public function getPageByName($url_name) {
    global $db;
    
    $section = null;
    if (is_numeric($url_name)) {
        $section = $db->selectObject('section', 'id=?', array($url_name));
        if ($section == null) {
            $section = $db->selectObject('section', "sef_name=?", array($url_name));
        }
    } elseif ($this->url_type == 'base') {
        // if we made it in here this is a request for http://www.baseurl.com
        $section = $db->selectObject('section', 'id=?', array(SITE_DEFAULT_SECTION));
    } else {
        $section = $db->selectObject('section', "sef_name=?", array($url_name));
    }
    
    return $section;
}

// ... (rest of the code remains unchanged)
?>
