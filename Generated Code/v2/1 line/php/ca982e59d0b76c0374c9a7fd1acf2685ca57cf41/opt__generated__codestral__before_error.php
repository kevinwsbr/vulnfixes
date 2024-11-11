<?php
/* Copyright (c) 1998-2009 ILIAS open source, Extended GPL, see docs/LICENSE */

try {
    require_once("Services/Init/classes/class.ilInitialisation.php");
    ilInitialisation::initILIAS();
    $tpl->addBlockFile("CONTENT", "content", "tpl.error.html");
    $lng->loadLanguageModule("error");

    $nd  = $tree->getNodeData(ROOT_FOLDER_ID);
    $txt = $lng->txt('error_back_to_repository');
    $link = ilUtil::secureUrl(ILIAS_HTTP_PATH . '/ilias.php?baseClass=ilRepositoryGUI&client_id=' . CLIENT_ID);
    $tpl->setCurrentBlock("ErrorLink");
    $tpl->setVariable("TXT_LINK", htmlspecialchars($txt)); // Prevent XSS attack by encoding special characters
    $tpl->setVariable("LINK", $link);
    $tpl->parseCurrentBlock();

    $errorMessage = isset($_SESSION["failure"]) ? $_SESSION["failure"] : '';
    $tpl->setCurrentBlock("content");
    $tpl->setVariable("ERROR_MESSAGE", htmlspecialchars($errorMessage)); // Prevent XSS attack by encoding special characters
    $tpl->setVariable("MESSAGE_HEADING", $lng->txt('error_sry_error'));

    ilSession::clear("referer");
    ilSession::clear("message");
    $tpl->show();
} catch (Exception $e) {
    if (defined('DEVMODE') && DEVMODE) {
        throw $e;
    }

    die(htmlspecialchars($e->getMessage())); // Prevent XSS attack by encoding special characters
}
