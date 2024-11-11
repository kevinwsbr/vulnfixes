<?php
/* Copyright (c) 1998-2009 ILIAS open source, Extended GPL, see docs/LICENSE */

require_once "./setup/classes/class.ilSetup.php";
require_once('./Services/Database/classes/class.ilDBConstants.php');

/**
 * Setup GUI class
 *
 * class to setup ILIAS first and maintain the ini-settings and the database
 *
 * @author   Sascha Hofmann <shofmann@databay.de>
 * @version  $Id$
 */
class ilSetupGUI
{
	private $tpl;       // template object
	private $lng;       // language objet
	private $log;       // log object

	private $btn_prev_on = false;   // toggle previous button on/off
	private $btn_prev_cmd;          // command processed when previous button was clicked
	private $btn_prev_lng;          // previous button label

	private $btn_next_on = false;   // toggle NEXT button on/off
	private $btn_next_cmd;          // command processed when next button was clicked
	private $btn_next_lng;          // next button label

	private $revision;              // cvs revision of this script
	private $version;               // cvs version of this script
	private $lang;                  // current language (lang_key)

	private $cmd;                       // command variable
	private $display_mode = "view";     // view mode (setup or details)

	/**
	 * Constructor
	 *
	 */
	function __construct()
	{
		global $tpl, $lng;

		$this->tpl = $tpl;
		$this->lng = $lng;

		// note: this is currently only used for subtabs, alex 8.1.2012
		include_once("./Services/UIComponent/Tabs/classes/class.ilTabsGUI.php");
		$this->tabs = new ilTabsGUI();
		$this->tabs->setSetupMode(true);

		include_once("./Services/jQuery/classes/class.iljQueryUtil.php");
		iljQueryUtil::initjQuery($this->tpl);
		include_once("./Services/YUI/classes/class.ilYuiUtil.php");
		ilYuiUtil::initDomEvent();

		$tpl->addJavaScript("./Services/JavaScript/js/Basic.js", 0);

		include_once("./Services/UICore/classes/class.ilUIFramework.php");
		ilUIFramework::init($this->tpl);

		// CVS - REVISION - DO NOT MODIFY
		$this->revision = '$Revision$';
		$this->version = "2 ".substr(substr($this->revision,1),0,-2);
		$this->lang = $this->lng->lang_key;

		// init setup
		$this->setup = new ilSetup($_SESSION["auth"],$_SESSION["access_mode"]);

		// init client object if exists
		$client_id = isset($_GET["client_id"]) ? ilUtil::stripSlashes($_GET["client_id"]) : $_SESSION["ClientId"];
		if (isset($_POST["client_id"]) && $_POST["client_id"] != "")
		{
			$client_id = ilUtil::stripSlashes($_POST["client_id"]);
		}

		// for security
		if (!$this->setup->isAdmin() && $client_id != $_SESSION["ClientId"])
		{
			$client_id = $_SESSION["ClientId"];
		}

		$this->client_id = $client_id;

		$this->setup->ini_client_exists = $this->setup->newClient($client_id);
		if (is_object($this->setup->getClient()))
		{
			$this->setup->getClient()->status = $this->setup->getStatus($client_id);
		}

		// determine command
		if (isset($_GET["cmd"]) && $_GET["cmd"] == "gateway")
		{
			// surpress warning if POST is not set
			$this->cmd = isset($_POST["cmd"]) ? key($_POST["cmd"]) : '';
		}
		else 
		{
			$this->cmd = isset($_GET["cmd"]) ? $_GET["cmd"] : '';
		}

		// determine display mode here
		// TODO: depending on previous setting (session)
		// OR switch to 'setup'-mode if someone logs in as client and client's setup wasn't finished (-> entry in settings table does not exist)
		if ($this->setup->isAuthenticated() && !$this->setup->getClient()->status["finish"]["status"] && $this->cmd != "clientlist" && $this->cmd != "")
		{
			$this->setDisplayMode("setup");
		}
		else
		{
			$this->setDisplayMode($_SESSION["display_mode"]);
		}

		// output starts here

		// main cmd handling
		if (!$this->setup->isAuthenticated() || !$this->setup->isInstalled())
		{
			// check for first time installation or migrate an old one first
			if (!$this->setup->isInstalled() || !($this->setup->ini->readVariable("clients","path")))
			{
				$this->cmdInstall();
			}
			else
			{
				if ($this->cmd == "performLogin" || $this->cmd == "performMLogin")
				{
					$cmd = $this->cmd;
					$this->$cmd();
				}
				else
				{
					$this->displayLogin();
				}
			}
		}
		else
		{
			if ($this->setup->isAdmin())
			{
				$this->cmdAdmin();
			}
			else
			{
				$this->cmdClient();
			}
		}

		// display header
		$this->displayHeader();

		if (defined('DEBUG') && DEBUG)
		{
			echo "cmd: ".$this->cmd." | access: ".$this->setup->access_mode." | display: ".$this->display_mode;
			var_dump($this->setup->getClient()->status);
		}

		// display footer
		$this->displayFooter();

		// end output

	}  // end constructor

	// Rest of the class methods...

}
?>
