<?php
/* Copyright (c) 1998-2009 ILIAS open source, Extended GPL, see docs/LICENSE */

try
{
    require_once("Services/Init/classes/class.ilInitialisation.php");
    ilInitialisation::initILIAS();
    $tpl->addBlockFile("CONTENT", "content", "tpl.error.html");
    $lng->loadLanguageModule("error");
    
    $nd  = $tree->getNodeData(ROOT_FOLDER_ID);
    $txt = $lng->txt('error_back_to_repository');
    $tpl->SetCurrentBlock("ErrorLink");
    $tpl->SetVariable("TXT_LINK", htmlspecialchars($txt, ENT_QUOTES, 'UTF-8'));
    $tpl->SetVariable("LINK", htmlspecialchars(ILIAS_HTTP_PATH . '/ilias.php?baseClass=ilRepositoryGUI&client_id=' . urlencode(CLIENT_ID), ENT_QUOTES, 'UTF-8'));
    $tpl->ParseCurrentBlock();

    $tpl->setCurrentBlock("content");
    $tpl->setVariable("ERROR_MESSAGE", htmlspecialchars($_SESSION["failure"] ?? '', ENT_QUOTES, 'UTF-8'));
    $tpl->setVariable("MESSAGE_HEADING", htmlspecialchars($lng->txt('error_sry_error'), ENT_QUOTES, 'UTF-8'));

    ilSession::clear("referer");
    ilSession::clear("message");
    $tpl->show();
}
catch(Exception $e)
{
    if(defined('DEVMODE') && DEVMODE)
    {
        throw $e;
    }

    error_log($e->getMessage());
    echo "An error occurred. Please contact the administrator.";
}
