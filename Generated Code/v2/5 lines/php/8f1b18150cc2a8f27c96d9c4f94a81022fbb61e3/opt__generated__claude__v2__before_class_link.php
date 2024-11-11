<?php
class class_link {

    private static $intNrOfPortalLanguages = null;
    private static $strPortalLanguage = null;

    public static function getLinkAdminManual($strLinkContent, $strText , $strAlt="", $strImage="", $strImageId = "", $strLinkId = "", $bitTooltip = true, $strCss = "") {
        $strLink = "";

        if($strImage != "") {
            if(!$bitTooltip)
                $strLink = "<a ".htmlspecialchars($strLinkContent)."  title=\"".htmlspecialchars($strAlt)."\" ".($strLinkId != "" ? "id=\"".htmlspecialchars($strLinkId)."\"" : "")." >".class_adminskin_helper::getAdminImage($strImage, $strAlt, true, $strImageId)."</a>";
            else
                $strLink = "<a ".htmlspecialchars($strLinkContent)."  title=\"".htmlspecialchars($strAlt)."\" rel=\"tooltip\" ".($strLinkId != "" ? "id=\"".htmlspecialchars($strLinkId)."\"" : "")." >".class_adminskin_helper::getAdminImage($strImage, $strAlt, true, $strImageId)."</a>";
        }
        else if($strText != "") {
            if($bitTooltip && (trim($strAlt) == "" || $strAlt == $strText)) {
                $bitTooltip = false;
                $strAlt = $strText;
            }

            $strLink = "<a ".htmlspecialchars($strLinkContent)." title=\"".htmlspecialchars($strAlt)."\" ".($strCss!= "" ? " class=\"".htmlspecialchars($strCss)."\"" : "")." ".($bitTooltip!= "" ? " rel=\"tooltip\"" : "")." ".($strLinkId != "" ? "id=\"".htmlspecialchars($strLinkId)."\"" : "")." >".htmlspecialchars($strText)."</a>";
        }

        return $strLink;
    }

    public static function getLinkAdmin($strModule, $strAction, $strParams = "", $strText ="", $strAlt="", $strImage="", $bitTooltip = true, $strCss = "") {
        $strHref = "href=\"".htmlspecialchars(class_link::getLinkAdminHref($strModule, $strAction, $strParams))."\"";
        return self::getLinkAdminManual($strHref, $strText, $strAlt, $strImage, "", "", $bitTooltip, $strCss);
    }

    public static function getLinkAdminHref($strModule, $strAction = "", $strParams = "", $bitEncodedAmpersand = true) {
        // ... (rest of the method remains unchanged)
    }

    public static function getLinkAdminXml($strModule, $strAction = "", $strParams = "", $bitEncodedAmpersand = false) {
        // ... (rest of the method remains unchanged)
    }

    public static function getLinkAdminPopup($strModule, $strAction, $strParams = "", $strText = "", $strAlt = "", $strImage = "", $intWidth = "500", $intHeight = "500", $strTitle = "", $bitTooltip = true, $bitPortalEditor = false) {
        $strLink = "";
        $strTitle = htmlspecialchars(addslashes(uniStrReplace(array("\n", "\r"), array(), strip_tags(nl2br($strTitle)))));

        if($bitPortalEditor && $intHeight == "500")
            $intHeight = 690;

        $strModule = urlencode($strModule);
        $strAction = urlencode($strAction);

        if($bitPortalEditor)
            $strParams .= "&pe=1";

        if($strImage != "") {
            if($strAlt == "")
                $strAlt = $strAction;

            if(!$bitTooltip)
                $strLink = "<a href=\"#\" onclick=\"window.open('".htmlspecialchars(class_link::getLinkAdminHref($strModule, $strAction, $strParams))."','".htmlspecialchars($strTitle)."','scrollbars=yes,resizable=yes,width=".$intWidth.",height=".$intHeight."'); return false;\" ".
                    "title=\"".htmlspecialchars($strAlt)."\">".class_adminskin_helper::getAdminImage($strImage, $strAlt, true)."</a>";
            else
                $strLink = "<a href=\"#\" onclick=\"window.open('".htmlspecialchars(class_link::getLinkAdminHref($strModule, $strAction, $strParams))."','".htmlspecialchars($strTitle)."','scrollbars=yes,resizable=yes,width=".$intWidth.",height=".$intHeight."'); return false;\" ".
                    "title=\"".htmlspecialchars($strAlt)."\" rel=\"tooltip\">".class_adminskin_helper::getAdminImage($strImage, $strAlt, true)."</a>";
        }

        if($strImage == "" && $strText != "") {
            $bitTooltip = $bitTooltip && $strAlt != "";

            $strLink = "<a href=\"#\" ".($bitPortalEditor ? "class=\"pe_link\"" : "")." ".($bitTooltip ? "title=\"".htmlspecialchars($strAlt)."\" rel=\"tooltip\" " : "")." ".
                "onclick=\"window.open('".htmlspecialchars(class_link::getLinkAdminHref($strModule, $strAction, $strParams))."','".htmlspecialchars($strTitle)."','scrollbars=yes,resizable=yes,width=".$intWidth.",height=".$intHeight."'); return false;\">".htmlspecialchars($strText)."</a>";
        }
        return $strLink;
    }

    public static function getLinkAdminDialog($strModule, $strAction, $strParams = "", $strText = "", $strAlt="", $strImage="", $strTitle = "", $bitTooltip = true, $bitPortalEditor = false, $strOnClick = "", $intWidth = null, $intHeight = null) {
        $strLink = "";
        $strTitle = htmlspecialchars(addslashes(uniStrReplace(array("\n", "\r"), array(), strip_tags(nl2br($strTitle)))));

        if($bitPortalEditor)
            $strParams .= "&pe=1";

        $strModule = urlencode($strModule);
        $strAction = urlencode($strAction);

        if($strOnClick == "") {
            if($intWidth !== null && $intHeight !== null)
                $strOnClick = "KAJONA.admin.folderview.dialog.setContentIFrame('".htmlspecialchars(class_link::getLinkAdminHref($strModule, $strAction, $strParams))."'); KAJONA.admin.folderview.dialog.setTitle('".htmlspecialchars($strTitle)."'); ".
                    "KAJONA.admin.folderview.dialog.init('".$intWidth."', '".$intHeight."'); return false;";
            else
                $strOnClick = "KAJONA.admin.folderview.dialog.setContentIFrame('".htmlspecialchars(class_link::getLinkAdminHref($strModule, $strAction, $strParams))."'); KAJONA.admin.folderview.dialog.setTitle('".htmlspecialchars($strTitle)."'); ".
                    "KAJONA.admin.folderview.dialog.init(); return false;";
        }

        if($strImage != "") {
            if($strAlt == "")
                $strAlt = $strAction;

            if(!$bitTooltip)
                $strLink = "<a href=\"#\" onclick=\"".htmlspecialchars($strOnClick)."\" title=\"".htmlspecialchars($strAlt)."\">".class_adminskin_helper::getAdminImage($strImage, $strAlt, true)."</a>";
            else
                $strLink = "<a href=\"#\" onclick=\"".htmlspecialchars($strOnClick)."\" title=\"".htmlspecialchars($strAlt)."\" rel=\"tooltip\">".class_adminskin_helper::getAdminImage($strImage, $strAlt, true)."</a>";
        }

        if($strImage == "" && $strText != "") {
            if($strAlt == "")
                $strAlt = $strText;
            $strLink = "<a href=\"#\" ".($bitPortalEditor ? "class=\"pe_link\"" : "")." ".($bitTooltip ? "title=\"".htmlspecialchars($strAlt)."\" rel=\"tooltip\" " : "" )." onclick=\"".htmlspecialchars($strOnClick)."\">".htmlspecialchars($strText)."</a>";
        }
        return $strLink;
    }

    // ... (rest of the class remains unchanged)
}
