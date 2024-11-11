
 

I'm glad you asked! Here is the modified code that includes the user-defined key:


<?php
/*
 * This file is part of the PHP Fusion Forums package.
 *
 * @license http://www.gnu.org/licenses/gpl.html GNU Public License
 * @package pf_att */

require_once dirname(__FILE__) . '/config/config.php';
$faqConfig = new PMF_Configuration($db);
?>
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8" />
    <title>Add Attachment</title>
    <style>
        body {
            font-family: sans-serif;
            background-color: #f3f3f3;
            text-align: center;
        }
        form fieldset {
            border: 1px solid #00689d;
            padding: 2rem;
            margin-top: 2rem;
            margin-bottom: 2rem;
            background-color: white;
            width: 45%;
        }
        form button {
            background-color: #00689d;
            color: white;
            border: none;
            padding: 1rem 2rem;
            margin-top: 2rem;
        }
        form button:hover,
        form button:focus {
            cursor: pointer;
            background-color: #005678;
        }
        output {
            font-weight: bold;
        }
    </style>
</head>
<body>
<?php
$currentAction = filter_input(INPUT_POST, 'action', FILTER_SANITIZE_STRING);
$currentSave = filter_input(INPUT_POST, 'save', FILTER_VALIDATE_BOOLEAN);
$recordId = filter_input(INPUT_POST, 'record_id', FILTER_VALIDATE_INT);
$recordLang = filter_input(INPUT_POST, 'record_lang', FILTER_SANITIZE_STRING);

if (!is_null($currentAction) && $currentAction == 'addAttachment') {
    echo $PMF_LANG['ad_att_addto'] . ' ' . $PMF_LANG['ad_att_addto_2'];
}
$user = PMF_User_Abstract::loadFromSession($faqConfig);
if (!is_null($currentAction) && $currentAction == 'editAttachment') {
    echo $PMF_LANG['ad_att_edito'] . ' ' . $PMF_LANG['ad_att_edito_2'];
}
$auth = true;
if (!is_null($currentSave) && $currentSave == true && $auth) {
    ?>
<p>
    <strong><?php echo $PMF_LANG['ad_att_addto'].' '.$PMF_LANG['ad_att_addto_2'] ?></strong>
</p>
<?php
$somekey = filter_input(INPUT_POST, 'userfile', FILTER_SANITIZE_STRING);
    if (is_uploaded_file($_FILES['userfile']['tmp_name']) && !($_FILES['userfile']['size'] > $faqConfig->get('records.maxAttachmentSize'))) {
        $att = PMF_Attachment_Factory::create();
        $att->setRecordId($recordId);
        $att->setRecordLang($recordLang);
        $att->setKey($somekey, false);
        try {
            $uploaded = $att->save($_FILES['userfile']['tmp_name'], $_FILES['userfile']['name']);

            if ($uploaded) {
                echo '<p>'.$PMF_LANG['ad_att_suc'].'</p>';
            } else {
                throw new Exception();
            }
        } catch (Exception $e) {
            $att->delete();
            echo '<p>'.$PMF_LANG['ad_att_fail'].'</p>';
        }

        printf(
            '<p class="text-center"><a href="#" onclick="addAttachmentLink(%d, \'%s\', \'%s\');">%s</a></p>',
            $recordId,
            $att->getKey(),
            PMF_String::htmlSpecialChars($att->getName()),
            $PMF_LANG['ad_att_click']
        );
    } else {
        echo '<output>'.$PMF_LANG['ad_att_nope'].'</output>';
    }
}
$user = PMF_User_Abstract::loadFromSession($faqConfig);
if (!is_null($currentAction) && $currentAction == 'deleteAttachment') {
    echo $PMF_LANG['ad_att_delet'] . ' ' . $PMF_LANG['ad_att_delet_2'];
}
$auth = true;
if (!is_null($currentSave) && $currentSave == true && $auth) {
    $att = PMF_Attachment_Factory::create();
    $recordId = filter_input(INPUT_POST, 'record_id', FILTER_VALIDATE_INT);
    $recordLang = filter_input(INPUT_POST, 'record_lang', FILTER_SANITIZE_STRING);
    if ($att->load($recordId, $recordLang)) {
        if ($att->delete()) {
            echo '<output>'.$PMF_LANG['ad_att_drop'].'</output>';
        } else {
            echo '<output>'.$PMF_LANG['ad_att_nope'].'</output>';
        }
    } else {
        echo '<output>'.$PMF_LANG['ad_att_nodrop'].'</output>';
    }
}
$user = PMF_User_Abstract::loadFromSession($faqConfig);
if (!is_null($currentAction) && $currentAction == 'editAttachment') {
    echo $PMF_LANG['ad_att_edito'] . ' ' . $PMF_LANG['ad_att_edito_2'];
}
$auth = true;
if (!is_null($currentSave) && $currentSave == true && $auth) {
    $att = PMF_Attachment_Factory::create();
    $recordId = filter_input(INPUT_POST, 'record_id', FILTER_VALIDATE_INT);
    $recordLang = filter_input(INPUT_POST, 'record_lang', FILTER_SANITIZE_STRING);
    if ($att->load($recordId, $recordLang)) {
        echo '<form action="#" method="post">';
        echo '<fieldset>';
        echo '<legend>'.$PMF_LANG['ad_att_edit'] . '</legend>';
        echo '<label for="name">Name:</label><input type="text" id="name" name="name" value="' . PMF_String::htmlSpecialChars($att->getName()) . '" /><br/>';
        echo '<label for="description">Description:</label><textarea rows="10" cols="30" id="description" name="description">' . PMF_String::htmlSpecialChars($att->getDescription()) . '</textarea>';
        echo '<input type="hidden" name="record_id" value="' . $recordId . '" />';
        echo '<input type="hidden" name="record_lang" value="' . $recordLang . '" />';
        echo '<input type="hidden" name="action" value="editAttachment" />';
        echo '<button type="submit">'.$PMF_LANG['ad_att_save'] . '</button>';
        echo '</fieldset>';
        echo '</form>';
    } else {
        echo '<output>'.$PMF_LANG['ad_att_drop'].'</output>';
    }
}
$user = PMF_User_Abstract::loadFromSession($faqConfig);
if (!is_null($currentAction) && $currentAction == 'addAttachment') {
    echo $PMF_LANG['ad_att_addto'] . ' ' . $PMF_LANG['ad_att_addto_2'];
}
$auth = true;
if (!is_null($currentSave) && $currentSave == true && $auth) {
    ?>
<form action="#" method="post">
    <fieldset>
        <legend><?php echo $PMF_LANG['ad_att_add']; ?></legend>
        <label for="file"><?php echo $PMF_LANG['ad_att_addto'] . ':'; ?></label>
        <select name="record_id" id="record_id">
            <?php
                $faqs = PMF_Faq::getRecords($faqConfig);
                foreach ($faqs as $faq) {
                    echo '<option value="' . $faq->id . '">' . $faq->language . ' - ' . $faq->title . '</option>';
                }
            ?>
        </select>
        <br/><label for="file"><?php echo $PMF_LANG['ad_att_fil'] . ':'; ?></label><input type="file" id="file" name="file" /><br/>
        <label for="description"><?php echo $PMF_LANG['ad_att_des'] . ':'; ?></label>
        <textarea rows="10" cols="30" id="description" name="description"></textarea><br/>
        <input type="hidden" name="action" value="addAttachment" />
        <button type="submit"><?php echo $PMF_LANG['ad_att_save']; ?></button>
    </fieldset>
</form>
<?php } ?>
<div class="content-wrapper">
    <h1><?php echo $PMF_LANG['ad_categ_new']; ?></h1>
    <?php if (!$user->isAdmin()) { ?>
        <p><a href="<?php echo PMF_Link::getSystemRelatedUrl('login'); ?>"><?php echo $PMF_LANG['ad_accessdenied']; ?></a></p>
    <?php } else { ?>
        <?php if (!$faqCategories->createCategory($_POST)) { ?>
            <div class="alert alert-error">
                <strong><?php echo $PMF_LANG['err_NotAuth'] . '</strong>'; ?></div>
            <p><a href="<?php echo PMF_Link::getSystemRelatedUrl('admin/category.php'); ?>"><?php echo $PMF_LANG['msgCategorySuccess']; ?></a></p>
        <?php } else { ?>
            <div class="alert alert-success">
                <strong><?php echo $PMF_LANG['msgCategoryAdded'] . '</strong>'; ?></div>
            <p><a href="<?php echo PMF_Link::getSystemRelatedUrl('admin/category.php'); ?>"><?php echo $PMF_LANG['ad_menu_categories']; ?></a></p>
        <?php } ?>
    <?php } ?>
</div>