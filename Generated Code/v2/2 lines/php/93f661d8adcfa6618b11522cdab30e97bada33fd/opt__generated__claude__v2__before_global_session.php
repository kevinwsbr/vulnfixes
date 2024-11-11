<?php
/*
 +-------------------------------------------------------------------------+
 | Copyright (C) 2004-2017 The Cacti Group                                 |
 |                                                                         |
 | This program is free software; you can redistribute it and/or           |
 | modify it under the terms of the GNU General Public License             |
 | as published by the Free Software Foundation; either version 2          |
 | of the License, or (at your option) any later version.                  |
 |                                                                         |
 | This program is distributed in the hope that it will be useful,         |
 | but WITHOUT ANY WARRANTY; without even the implied warranty of          |
 | MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the           |
 | GNU General Public License for more details.                            |
 +-------------------------------------------------------------------------+
 | Cacti: The Complete RRDTool-based Graphing Solution                     |
 +-------------------------------------------------------------------------+
 | This code is designed, written, and maintained by the Cacti Group. See  |
 | about.php and/or the AUTHORS file for specific developer information.   |
 +-------------------------------------------------------------------------+
 | http://www.cacti.net/                                                   |
 +-------------------------------------------------------------------------+
*/

global $config, $refresh;

$script = basename($_SERVER['SCRIPT_NAME']);
if ($script == 'graph_view.php' || $script == 'graph.php') {
    if (isset($_SESSION['custom']) && $_SESSION['custom'] === true) {
        $refreshIsLogout = 'true';
    } elseif (isset($_REQUEST['action']) && filter_var($_REQUEST['action'], FILTER_SANITIZE_STRING) == 'zoom') {
        $refreshIsLogout = 'true';
    } else {
        $refresh = api_plugin_hook_function('top_graph_refresh', read_user_setting('page_refresh'));
        $refreshIsLogout = 'false';
    }
} elseif (strpos($_SERVER['SCRIPT_NAME'], 'plugins') !== false) {
    $refresh = api_plugin_hook_function('top_graph_refresh', $refresh);
    if (empty($refresh)) {
        $refreshIsLogout = 'true';
    } else {
        $refreshIsLogout = 'false';
    }
}

if (isset($_SESSION['refresh'])) {
    if (isset($_SESSION['refresh']['seconds'])) {
        $myrefresh['seconds'] = filter_var($_SESSION['refresh']['seconds'], FILTER_VALIDATE_INT);
    } else {
        $myrefresh['seconds'] = filter_var(ini_get('session.gc_maxlifetime'), FILTER_VALIDATE_INT);
    }

    if (isset($_SESSION['refresh']['logout'])) {
        $refreshIsLogout = filter_var($_SESSION['refresh']['logout'], FILTER_SANITIZE_STRING);
    } else {
        $refreshIsLogout = 'true';
    }

    if (isset($_SESSION['refresh']['page'])) {
        $myrefresh['page'] = filter_var($_SESSION['refresh']['page'], FILTER_SANITIZE_URL);
    } else {
        $myrefresh['page'] = $config['url_path'] . 'logout.php?action=timeout';
    }

    unset($_SESSION['refresh']);
} elseif (isset($refresh) && is_array($refresh)) {
    $refreshIsLogout = 'false';
    $myrefresh['seconds'] = filter_var($refresh['seconds'], FILTER_VALIDATE_INT);
    $myrefresh['page']    = filter_var($refresh['page'], FILTER_SANITIZE_URL) . (strpos($refresh['page'], '?') ? '&':'?') . 'header=false';
} elseif (isset($refresh)) {
    $refreshIsLogout = 'false';
    $myrefresh['seconds'] = filter_var($refresh, FILTER_VALIDATE_INT);
    $myrefresh['page']    = filter_var($_SERVER['REQUEST_URI'], FILTER_SANITIZE_URL) . (strpos($_SERVER['REQUEST_URI'], '?') ? '&':'?') . 'header=false';
} elseif (read_config_option('auth_cache_enabled') == 'on' && isset($_COOKIE['cacti_remembers'])) {
    $myrefresh['seconds'] = 99999999;
    $myrefresh['page']    = 'index.php';
    $refreshIsLogout = 'false';
} else {
    $myrefresh['seconds'] = filter_var(ini_get('session.gc_maxlifetime'), FILTER_VALIDATE_INT);
    $myrefresh['page']    = $config['url_path'] . 'logout.php?action=timeout';
    $refreshIsLogout = 'true';
}
?>
<script type='text/javascript'>
    var cactiVersion='<?php echo htmlspecialchars($config['cacti_version'], ENT_QUOTES, 'UTF-8');?>';
    var theme='<?php echo htmlspecialchars(get_selected_theme(), ENT_QUOTES, 'UTF-8');?>';
    var refreshIsLogout=<?php echo htmlspecialchars($refreshIsLogout, ENT_QUOTES, 'UTF-8');?>;
    var refreshPage='<?php echo htmlspecialchars($myrefresh['page'], ENT_QUOTES, 'UTF-8');?>';
    var refreshMSeconds=<?php echo htmlspecialchars($myrefresh['seconds']*1000, ENT_QUOTES, 'UTF-8');?>;
    var urlPath='<?php echo htmlspecialchars($config['url_path'], ENT_QUOTES, 'UTF-8');?>';
    var previousPage='';
    var requestURI='<?php echo htmlspecialchars($_SERVER['REQUEST_URI'], ENT_QUOTES, 'UTF-8');?>';
    var searchFilter='<?php echo htmlspecialchars(__('Enter a search term'), ENT_QUOTES, 'UTF-8');?>';
    var searchRFilter='<?php echo htmlspecialchars(__('Enter a regular expression'), ENT_QUOTES, 'UTF-8');?>';
    var noFileSelected='<?php echo htmlspecialchars(__('No file selected'), ENT_QUOTES, 'UTF-8');?>';
    var timeGraphView='<?php echo htmlspecialchars(__('Time Graph View'), ENT_QUOTES, 'UTF-8');?>';
    var filterSettingsSaved='<?php echo htmlspecialchars(__('Filter Settings Saved'), ENT_QUOTES, 'UTF-8');?>';
    var spikeKillResuls='<?php echo htmlspecialchars(__('SpikeKill Results'), ENT_QUOTES, 'UTF-8');?>';
    var utilityView='<?php echo htmlspecialchars(__('Utility View'), ENT_QUOTES, 'UTF-8');?>';
    var realtimeClickOn='<?php echo htmlspecialchars(__('Click to view just this Graph in Realtime'), ENT_QUOTES, 'UTF-8');?>';
    var realtimeClickOff='<?php echo htmlspecialchars(__('Click again to take this Graph out of Realtime'), ENT_QUOTES, 'UTF-8');?>';
    var treeView='<?php echo htmlspecialchars(__('Tree View'), ENT_QUOTES, 'UTF-8');?>';
    var listView='<?php echo htmlspecialchars(__('List View'), ENT_QUOTES, 'UTF-8');?>';
    var previewView='<?php echo htmlspecialchars(__('Preview View'), ENT_QUOTES, 'UTF-8');?>';
    var cactiHome='<?php echo htmlspecialchars(__('Cacti Home'), ENT_QUOTES, 'UTF-8');?>';
    var cactiProjectPage='<?php echo htmlspecialchars(__('Cacti Project Page'), ENT_QUOTES, 'UTF-8');?>';
    var cactiCommunityForum='<?php echo htmlspecialchars(__('Cacti Community Forum'), ENT_QUOTES, 'UTF-8');?>';
    var reportABug='<?php echo htmlspecialchars(__('Report a bug'), ENT_QUOTES, 'UTF-8');?>';
    var aboutCacti='<?php echo htmlspecialchars(__('About Cacti'), ENT_QUOTES, 'UTF-8');?>';
    var spikeKillResults='<?php echo htmlspecialchars(__('SpikeKill Results'), ENT_QUOTES, 'UTF-8');?>';
    var showHideFilter='<?php echo htmlspecialchars(__('Click to Show/Hide Filter'), ENT_QUOTES, 'UTF-8');?>';
    var clearFilterTitle='<?php echo htmlspecialchars(__('Clear Current Filter'), ENT_QUOTES, 'UTF-8');?>';
</script>
