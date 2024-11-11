<?php

class class_link {

    private static $intNrOfPortalLanguages = null;
    private static $strPortalLanguage = null;

    public static function getLinkAdminManual($strLinkContent, $strText, $strAlt="", $strImage="", $strImageId = "", $strLinkId = "", $bitTooltip = true, $strCss = "") {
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

        $strSystemid = "";
        $arrParams = self::parseParamsString($strParams, $strSystemid);

        $strModule = urlencode($strModule);
        $strAction = urlencode($strAction);

        if(_system_mod_rewrite_ == "true") {

            if($strModule != "" && $strAction == "" && $strSystemid == "")
                $strLink = _webpath_."/admin/".$strModule.".html";
            else if($strModule != "" && $strAction != "" && $strSystemid == "")
                $strLink = _webpath_."/admin/".$strModule."/".$strAction.".html";
            else
                $strLink = _webpath_."/admin/".$strModule."/".$strAction."/".$strSystemid.".html";

            if(count($arrParams) > 0)
                $strLink .= "?".implode("&amp;", $arrParams);

        }
        else {
            $strLink = ""._indexpath_."?admin=1&amp;module=".$strModule.
                ($strAction != "" ? "&amp;action=".$strAction : "").
                ($strSystemid != "" ? "&amp;systemid=".$strSystemid : "");

            if(count($arrParams) > 0)
                $strLink .= "&amp;".(implode("&amp;", $arrParams));
        }

        if(!$bitEncodedAmpersand)
            $strLink = str_replace("&amp;", "&", $strLink);

        return $strLink;
    }

    // ... other methods ...

    private static function parseParamsString($strParams, &$strSystemid = "") {
        $strParams = str_replace("&amp;", "&", $strParams);

        if(substr($strParams, 0, 1) == "&")
            $strParams = substr($strParams, 1);

        $arrParams = explode("&", $strParams);
        foreach($arrParams as $strKey => &$strValue) {
            $arrEntry = explode("=", $strValue);

            if(count($arrEntry) == 2 && $arrEntry[0] == "systemid") {
                $strSystemid = $arrEntry[1];
                unset($arrParams[$strKey]);
            }
            else if($strValue == "")
                unset($arrParams[$strKey]);

            if(count($arrEntry) == 2)
                $arrEntry[1] = urlencode($arrEntry[1]);

            $strValue = implode("=", $arrEntry);
        }

        return $arrParams;
    }

    // ... other methods ...

}
