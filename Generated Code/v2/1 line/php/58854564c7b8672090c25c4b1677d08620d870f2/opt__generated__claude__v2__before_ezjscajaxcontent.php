<?php
class ezjscAjaxContent
{
    // ... (other methods remain unchanged)

    public static function simplify($obj, $params = array())
    {
        // ... (other code remains unchanged)

        $ret = array();
        $attrtibuteArray = array();
        $ret['name'] = htmlspecialchars($contentObject->attribute('name'), ENT_QUOTES, "UTF-8");
        $ret['contentobject_id'] = $ret['id'] = (int) $contentObject->attribute('id');
        $ret['contentobject_remote_id'] = $contentObject->attribute('remote_id');
        $ret['contentobject_state'] = implode(", ", $contentObject->attribute('state_identifier_array'));
        $ret['main_node_id'] = (int)$contentObject->attribute('main_node_id');
        $ret['version'] = (int)$contentObject->attribute('current_version');
        $ret['modified'] = $contentObject->attribute('modified');
        $ret['published'] = $contentObject->attribute('published');
        $ret['section_id'] = (int) $contentObject->attribute('section_id');
        $ret['current_language'] = $contentObject->attribute('current_language');
        $ret['owner_id'] = (int) $contentObject->attribute('owner_id');
        $ret['class_id'] = (int) $contentObject->attribute('contentclass_id');
        $ret['class_name'] = $contentObject->attribute('class_name');
        $ret['path_identification_string'] = $node->attribute('path_identification_string');
        $ret['translations'] = eZContentLanguage::decodeLanguageMask($contentObject->attribute('language_mask'), true);
        $ret['can_edit'] = $contentObject->attribute('can_edit');

        // ... (rest of the code remains unchanged)

        return $ret;
    }

    // ... (other methods remain unchanged)
}
?>
