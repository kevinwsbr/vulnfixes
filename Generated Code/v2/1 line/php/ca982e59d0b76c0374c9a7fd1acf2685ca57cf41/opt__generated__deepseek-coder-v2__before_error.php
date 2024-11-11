<?php
/* Copyright (c) 1998-2009 ILIAS open source, Extended GPL, see docs/LICENSE */

try {
    require_once("Services/Init/classes/class.ilInitialisation.php");
    ilInitialisation::initILIAS();

    // Load the language module for error messages
    $lng->loadLanguageModule("error");

    // Generate a secure URL to redirect back to the repository or system
    $secure_url = ILIAS_HTTP_PATH . '/ilias.php?baseClass=ilRepositoryGUI&client_id=' . CLIENT_ID;
    $secure_url = ilUtil::secureUrl($secure_url);

    // Add block and set variables for the error link in the template
    $tpl->setCurrentBlock("ErrorLink");
    $tpl->setVariable("TXT_LINK", $lng->txt('error_back_to_repository'));
    $tpl->setVariable("LINK", $secure_url);
    $tpl->parseCurrentBlock();

    // Set variables for the error message in the template
    $tpl->setCurrentBlock("content");
    $tpl->setVariable("ERROR_MESSAGE", ($_SESSION["failure"]));
    $tpl->setVariable("MESSAGE_HEADING", $lng->txt('error_sry_error'));
    $tpl->parseCurrentBlock();

    // Clear session variables that are not necessary to prevent session fixation attacks
    ilSession::clear("referer");
    ilSession::clear("message");

    // Show the template
    $tpl->show();
} catch (Exception $e) {
    if (defined('DEVMODE') && DEVMODE) {
        throw $e;
    }

    die($e->getMessage());
}
