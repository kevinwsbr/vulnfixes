Here's the fixed version of the code with security vulnerabilities addressed:

```php
<?php

if (!class_exists('wsBrokenLinkChecker')) {

class wsBrokenLinkChecker {
    var $conf;
    
    var $loader;
    var $my_basename = '';    
    
    var $db_version; 
    
    var $execution_start_time;

    private $is_textdomain_loaded = false;
    
    function wsBrokenLinkChecker($loader, $conf) {
        $this->db_version = BLC_DATABASE_VERSION;
        
        $this->conf = $conf;
        $this->loader = $loader;
        $this->my_basename = plugin_basename($this->loader);

        $this->load_language();
        
        register_deactivation_hook($loader, array($this, 'deactivation'));
        
        add_action('admin_menu', array($this,'admin_menu'));

        add_action('admin_print_scripts', array($this,'admin_print_scripts'));
        
        add_action('wp_dashboard_setup', array($this, 'hook_wp_dashboard_setup'));
        
        add_action('wp_ajax_blc_full_status', array($this,'ajax_full_status'));
        add_action('wp_ajax_blc_dashboard_status', array($this,'ajax_dashboard_status'));
        add_action('wp_ajax_blc_work', array($this,'ajax_work'));
        add_action('wp_ajax_blc_discard', array($this,'ajax_discard'));
        add_action('wp_ajax_blc_edit', array($this,'ajax_edit'));
        add_action('wp_ajax_blc_link_details', array($this,'ajax_link_details'));
        add_action('wp_ajax_blc_unlink', array($this,'ajax_unlink'));
        add_action('wp_ajax_blc_recheck', array($this,'ajax_recheck'));
        add_action('wp_ajax_blc_deredirect', array($this,'ajax_deredirect'));
        add_action('wp_ajax_blc_current_load', array($this,'ajax_current_load'));

        add_action('wp_ajax_blc_dismiss', array($this, 'ajax_dismiss'));
        add_action('wp_ajax_blc_undismiss', array($this, 'ajax_undismiss'));
        
        $this->setup_cron_events();
        
        add_action('blc_cron_email_notifications', array($this, 'maybe_send_email_notifications'));
        add_action('blc_cron_check_links', array($this, 'cron_check_links'));
        add_action('blc_cron_database_maintenance', array($this, 'database_maintenance'));
        add_action('blc_cron_check_news', array($this, 'check_news'));
        
        add_action('admin_footer', array($this,'admin_footer'));
        
        add_screen_options_panel(
            'blc-screen-options',
            '',
            array($this, 'screen_options_html'),
            'tools_page_view-broken-links',
            array($this, 'ajax_save_screen_options'),
            true
        );

        add_action('admin_notices', array($this, 'show_warnings_section_notice'));
    }

    function admin_footer(){
        if (!$this->conf->options['run_in_dashboard']) {
            return;
        }
        ?>
        <!-- wsblc admin footer -->
        <script type='text/javascript'>
        (function($){
                
            function blcDoWork(){
                $.post(
                    "<?php echo esc_js(admin_url('admin-ajax.php')); ?>",
                    {
                        'action' : 'blc_work'
                    }
                );
            }
            blcDoWork();
            
            setInterval(blcDoWork, <?php echo intval($this->conf->options['max_execution_time'] + 1) * 1000; ?>);
            
        })(jQuery);
        </script>
        <!-- /wsblc admin footer -->
        <?php
    }
    
    function is_excluded($url){
        if (!is_array($this->conf->options['exclusion_list'])) return false;
        foreach($this->conf->options['exclusion_list'] as $excluded_word){
            if (stripos($url, $excluded_word) !== false){
                return true;
            }
        }
        return false;
    }

    function dashboard_widget(){
        ?>
        <p id='wsblc_activity_box'><?php _e('Loading...', 'broken-link-checker');  ?></p>
        <script type='text/javascript'>
            jQuery(function($){
                var blc_was_autoexpanded = false;
                
                function blcDashboardStatus(){
                    $.getJSON(
                        "<?php echo esc_js(admin_url('admin-ajax.php')); ?>",
                        {
                            'action' : 'blc_dashboard_status',
                            'random' : Math.random()
                        },
                        function (data){
                            if (data && (typeof(data.text) != 'undefined')) {
                                $('#wsblc_activity_box').html(data.text); 
                                <?php if ($this->conf->options['autoexpand_widget']) { ?>
                                if (!blc_was_autoexpanded && (data.status.broken_links > 0)){
                                    $('#blc_dashboard_widget.postbox').removeClass('closed');
                                    blc_was_autoexpanded = true;
                                }
                                <?php } ?>
                            } else {
                                $('#wsblc_activity_box').html('<?php _e('[ Network error ]', 'broken-link-checker'); ?>');
                            }
                            
                            setTimeout(blcDashboardStatus, 120*1000);
                        }
                    );
                }
                
                blcDashboardStatus();
            
            });
        </script>
        <?php
    }

    function dashboard_widget_control($widget_id, $form_inputs = array()){
        if ('POST' == $_SERVER['REQUEST_METHOD'] && 'blc_dashboard_widget' == $_POST['widget_id']) {
            $this->conf->options['autoexpand_widget'] = !empty($_POST['blc-autoexpand']);
            $this->conf->save_options();
        }
    
        ?>
        <p><label for="blc-autoexpand">
            <input id="blc-autoexpand" name="blc-autoexpand" type="checkbox" value="1" <?php checked($this->conf->options['autoexpand_widget']); ?> />
            <?php _e('Automatically expand the widget if broken links have been detected', 'broken-link-checker'); ?>
        </label></p>
        <?php
    }

    function admin_print_scripts(){
        wp_enqueue_script('jquery');
    }
    
    function enqueue_settings_scripts(){
        wp_enqueue_script('jquery-ui-core');
        wp_enqueue_script('jquery-ui-dialog');
        wp_enqueue_script('jquery-ui-tabs');
        wp_enqueue_script('jquery-cookie', plugins_url('js/jquery.cookie.js', BLC_PLUGIN_FILE));
    }
    
    function enqueue_link_page_scripts(){
        wp_enqueue_script('jquery-ui-core');
        wp_enqueue_script('jquery-ui-dialog');
        wp_enqueue_script('jquery-color');
        wp_enqueue_script('sprintf', plugins_url('js/sprintf.js', BLC_PLUGIN_FILE));
    }
    
    function initiate_recheck(){
        global $wpdb;

        $wpdb->query("TRUNCATE {$wpdb->prefix}blc_instances");
        
        $wpdb->query("TRUNCATE {$wpdb->prefix}blc_links");
        
        blc_resynch(true);
    }

    function deactivation(){
        wp_clear_scheduled_hook('blc_cron_check_links');
        wp_clear_scheduled_hook('blc_cron_email_notifications');
        wp_clear_scheduled_hook('blc_cron_database_maintenance');
        wp_clear_scheduled_hook('blc_cron_check_news');
        $moduleManager = blcModuleManager::getInstance();
        $the_time = current_time('timestamp');
        foreach($moduleManager->get_active_modules() as $module_id => $module){
            $this->conf->options['module_deactivated_when'][$module_id] = $the_time;
        }
        $this->conf->save_options();
    }
    
    function database_maintenance(){
        blcContainerHelper::cleanup_containers();
        blc_cleanup_instances();
        blc_cleanup_links();
        
        blcUtility::optimize_database();
    }

    function admin_menu(){
        if (current_user_can('manage_options'))
          add_filter('plugin_action_links', array($this, 'plugin_action_links'), 10, 2);
        
        $options_page_hook = add_options_page( 
            __('Link Checker Settings', 'broken-link-checker'), 
            __('Link Checker', 'broken-link-checker'), 
            'manage_options',
            'link-checker-settings',array($this, 'options_page')
        );
        
        $menu_title = __('Broken Links', 'broken-link-checker');
        if ($this->conf->options['show_link_count_bubble']){
            $blc_link_query = blcLinkQuery::getInstance();
            $broken_links = $blc_link_query->get_filter_links('broken', array('count_only' => true));
            if ($broken_links > 0){
                $menu_title .= sprintf(
                    ' <span class="update-plugins"><span class="update-count blc-menu-bubble">%d</span></span>', 
                    $broken_links
                );
            }
        }        
        $links_page_hook = add_management_page(
            __('View Broken Links', 'broken-link-checker'), 
            $menu_title, 
            'edit_others_posts',
            'view-broken-links',array($this, 'links_page')
        );
         
        add_action('admin_print_styles-' . $options_page_hook, array($this, 'options_page_css'));
        add_action('admin_print_styles-' . $links_page_hook, array($this, 'links_page_css'));
        add_action('admin_print_scripts-' . $options_page_hook, array($this, 'enqueue_settings_scripts'));
        add_action('admin_print_scripts-' . $links_page_hook, array($this, 'enqueue_link_page_scripts'));
        
        add_screen_meta_link(
            'blc-feedback-widget',
            __('Feedback', 'broken-link-checker'),
            'http://whiteshadow.uservoice.com/forums/58400-broken-link-checker',
            array($options_page_hook, $links_page_hook)
        );

        add_screen_meta_link(
            'blc-links-page-link',
            __('Go to Broken Links', 'broken-link-checker'),
            admin_url('tools.php?page=view-broken-links'),
            $options_page_hook,
            array('style' => 'font-weight: bold;')
        );
        
        if (!$this->conf->get('user_has_donated') && isset($this->conf->options['plugin_news']) && !empty($this->conf->options['plugin_news'])){
            $news = $this->conf->options['plugin_news'];
            add_screen_meta_link(
                'blc-plugin-news-link',
                $news[0],
                $news[1],
                array($options_page_hook, $links_page_hook)
            );
        }
    }
    
    function plugin_action_links($links, $file) {
        if ($file == $this->my_basename)
            $links[] = "<a href='options-general.php?page=link-checker-settings'>" . __('Settings') . "</a>";
        return $links;
    }

    function options_page(){
        $moduleManager = blcModuleManager::getInstance();

        $reset_donation_flag =
            ($this->conf->get('first_installation_timestamp', 0) < strtotime('2012-05-27 00:00')) &&
            !$this->conf->get('donation_flag_fixed', false);

        if ($reset_donation_flag) {
            $this->conf->set('user_has_donated', false);
            $this->conf->set('donation_flag_fixed', true);
            $this->conf->save_options();
        }

        if (isset($_POST['recheck']) && !empty($_POST['recheck'])){
            $this->initiate_recheck();
            
            $base_url = remove_query_arg(array('_wpnonce', 'noheader', 'updated', 'error', 'action', 'message'));
            wp_redirect(add_query_arg(array('recheck-initiated' => true), $base_url));
            die();
        }

        $available_link_actions = array(
            'edit'               => __('Edit URL' , 'broken-link-checker'),
            'delete'             => __('Unlink', 'broken-link-checker'),
            'blc-discard-action' => __('Not broken', 'broken-link-checker'),
            'blc-dismiss-action' => __('Dismiss', 'broken-link-checker'),
            'blc-recheck-action' => __('Recheck', 'broken-link-checker'),
            'blc-deredirect-action' => _x('Fix redirect', 'link action; replace one redirect with a direct link', 'broken-link-checker')
        );
        
        if(isset($_POST['submit'])) {
            check_admin_referer('link-checker-options');

            $cleanPost = $_POST;
            if (function_exists('wp_magic_quotes')){
                $cleanPost = stripslashes_deep($cleanPost);
            }
            
            //Activate/deactivate modules
            if (!empty($_POST['module'])){
                $active = array_keys($_POST['module']);
                $moduleManager->set_active_modules($active);
            }
            
            //Only post statuses that actually exist can be selected
            if (isset($_POST['enabled_post_statuses']) && is_array($_POST['enabled_post_statuses'])){
                $available_statuses = get_post_stati();
                $enabled_post_statuses = array_intersect($_POST['enabled_post_statuses'], $available_statuses); 
            } else {
                $enabled_post_statuses = array();
            }
            //At least one status must be enabled; defaults to "Published".
            if (empty($enabled_post_statuses)){
                $enabled_post_statuses = array('publish');
            }

            //Did the user add/remove any post statuses?
            $same_statuses = array_intersect($enabled_post_statuses, $this->conf->options['enabled_post_statuses']);
            $post_statuses_changed = (count($same_statuses) != count($enabled_post_statuses))
                || (count($same_statuses) !== count($this->conf->options['enabled_post_statuses']));

            $this->conf->options['enabled_post_statuses'] = $enabled_post_statuses;

            //The execution time limit must be above zero
            $new_execution_time = intval($_POST['max_execution_time']);
            if ($new_execution_time > 0){
                $this->conf->options['max_execution_time'] = $new_execution_time;
            }

            //The check threshold also must be > 0
            $new_check_threshold = intval($_POST['check_threshold']);
            if ($new_check_threshold > 0){
                $this->conf->options['check_threshold'] = $new_check_threshold;
            }
            
            $this->conf->options['mark_broken_links'] = !empty($_POST['mark_broken_links']);
            $new_broken_link_css = trim($cleanPost['broken_link_css']);
            $this->conf->options['broken_link_css'] = $new_broken_link_css;
            
            $this->conf->options['mark_removed_links'] = !empty($_POST['mark_removed_links']);
            $new_removed_link_css = trim($cleanPost['removed_link_css']);
            $this->conf->options['removed_link_css'] = $new_removed_link_css;
            
            $this->conf->options['nofollow_broken_links'] = !empty($_POST['nofollow_broken_links']);
            
            $this->conf->options['suggestions_enabled'] = !empty($_POST['suggestions_enabled']);

            $this->conf->options['exclusion_list'] = array_filter( 
                preg_split( 
                    '/[\s\r\n]+/',                
                    $cleanPost['exclusion_list'], 
                    -1,
                    PREG_SPLIT_NO_EMPTY
                ) 
            );
                
            //Parse the custom field list
            $new_custom_fields = array_filter( 
                preg_split('/[\r\n]+/', $cleanPost['blc_custom_fields'], -1, PREG_SPLIT_NO_EMPTY)
            );
            
            //Calculate the difference between the old custom field list and the new one (used later)
            $diff1 = array_diff($new_custom_fields, $this->conf->options['custom_fields']);
            $diff2 = array_diff($this->conf->options['custom_fields'], $new_custom_fields);
            $this->conf->options['custom_fields'] = $new_custom_fields;

            //Turning off warnings turns existing warnings into "broken" links.
            $warnings_enabled = !empty($_POST['warnings_enabled']);
            if ($this->conf->get('warnings_enabled') && !$warnings_enabled) {
                $this->promote_warnings_to_broken();
            }
            $this->conf->options['warnings_enabled'] = $warnings_enabled;

            //HTTP timeout
            $new_timeout = intval($_POST['timeout']);
            if ($new_timeout > 0){
                $this->conf->options['timeout'] = $new_timeout ;
            }
            
            //Server load limit 
            if (isset($_POST['server_load_limit'])){
                $this->conf->options['server_load_limit'] = floatval($_POST['server_load_limit']);
                if ($this->conf->options['server_load_limit'] < 0){
                    $this->conf->options['server_load_limit'] = 0;
                }
                
                $this->conf->options['enable_load_limit'] = $this->conf->options['server_load_limit'] > 0;
            }

            //Target resource usage (1% to 100%)
            if (isset($_POST['target_resource_usage'])) {
                $usage = floatval($_POST['target_resource_usage']);
                $usage = max(min($usage / 100, 1), 0.01);
                $this->conf->options['target_resource_usage'] = $usage;
            }
            
            //When to run the checker
            $this->conf->options['run_in_dashboard'] = !empty($_POST['run_in_dashboard']);
            $this->conf->options['run_via_cron'] = !empty($_POST['run_via_cron']);
            
            //Email notifications on/off
            $email_notifications = !empty($_POST['send_email_notifications']);
            $send_authors_email_notifications = !empty($_POST['send_authors_email_notifications']);

            if (
                  ($email_notifications && !$this->conf->options['send_email_notifications'])
               || ($send_authors_email_notifications && !$this->conf->options['send_authors_email_notifications'])
            ){
                $this->conf->options['last_notification_sent'] = time();
            }
            $this->conf->options['send_email_notifications'] = $email_notifications;
            $this->conf->options['send_authors_email_notifications'] = $send_authors_email_notifications;

            $this->conf->options['notification_email_address'] = strval($_POST['notification_email_address']);
            if (!filter_var($this->conf->options['notification_email_address'], FILTER_VALIDATE_EMAIL)) {
                $this->conf->options['notification_email_address'] = '';
            }

            $widget_cap = strval($_POST['dashboard_widget_capability']);
            if (!empty($widget_cap)) {
                $this->conf->options['dashboard_widget_capability'] = $widget_cap;
            }

            //Link actions. The user can hide some of them to reduce UI clutter.
            $show_link_actions = array();
            foreach(array_keys($available_link_actions) as $action) {
                $show_link_actions[$action] = isset($_POST['show_link_actions']) &&
                    !empty($_POST['show_link_actions'][$action]);
            }
            $this->conf->set('show_link_actions', $show_link_actions);

            //Logging. The plugin can log various events and results for debugging purposes.
            $this->conf->options['logging_enabled'] = !empty($_POST['logging_enabled']);
            $this->conf->options['custom_log_file_enabled'] = !empty($_POST['custom_log_file_enabled']);

            if ($this->conf->options['logging_enabled']) {
                if ($this->conf->options['custom_log_file_enabled']) {
                    $log_file = strval($cleanPost['log_file']);
                } else {
                    //Default log file is /wp-content/uploads/broken-link-checker/blc-log.txt
                    $log_directory = self::get_default_log_directory();
                    $log_file = $log_directory . '/' . self::get_default_log_basename();

                    //Attempt to create the log directory.
                    if (!is_dir($log_directory)) {
                        if (mkdir($log_directory, 0750)) {
                            //Add a .htaccess to hide the log file from site visitors.
                            file_put_contents($log_directory . '/.htaccess', 'Deny from all');
                        }
                    }
                }

                $this->conf->options['log_file'] = $log_file;

                //Attempt to create the log file if not already there.
                if (!is_file($log_file)) {
                    file_put_contents($log_file, '');
                }

                //The log file must be writable.
                if (!is_writable($log_file) || !is_file($log_file)) {
                    $this->conf->options['logging_enabled'] = false;
                }
            }

            //Make settings that affect our Cron events take effect immediately
            $this->setup_cron_events();
            
            $this->conf->save_options();
            
            /*
             If the list of custom fields was modified then we MUST resynchronize or
             custom fields linked with existing posts may not be detected. This is somewhat
             inefficient.  
             */
            if ((count($diff1) > 0) || (count($diff2) > 0)){
                $manager = blcContainerHelper::get_manager('custom_field');
                if (!is_null($manager)){
                    $manager->resynch();
                    blc_got_unsynched_items();
                }
            }

            //Resynchronize posts when the user enables or disables post statuses.
            if ($post_statuses_changed) {
                $overlord = blcPostTypeOverlord::getInstance();
                $overlord->enabled_post_statuses = $this->conf->get('enabled_post_statuses', array());
                $overlord->resynch('wsh_status_resynch_trigger');

                blc_got_unsynched_items();
                blc_cleanup_instances();
                blc_cleanup_links();
            }
            
            //Redirect back to the settings page
            $base_url = remove_query_arg(array('_wpnonce', 'noheader', 'updated', 'error', 'action', 'message'));
            wp_redirect(add_query_arg(array('settings-updated' => true), $base_url));
        }
        
        //Show a confirmation message when settings are saved. 
        if (!empty($_GET['settings-updated'])){
            echo '<div id="message" class="updated fade"><p><strong>', __('Settings saved.', 'broken-link-checker'), '</strong></p></div>';
            
        }
        
        //Show a thank-you message when a donation is made.
        if (!empty($_GET['donated'])){
            echo '<div id="message" class="updated fade"><p><strong>', __('Thank you for your donation!', 'broken-link-checker'), '</strong></p></div>';
            $this->conf->set('user_has_donated', true);
            $this->conf->save_options();
        }
        
        //Show one when recheck is started, too. 
        if (!empty($_GET['recheck-initiated'])){
            echo '<div id="message" class="updated fade"><p><strong>',
                 __('Complete site recheck started.', 'broken-link-checker'), // -- Yoda 
                 '</strong></p></div>';
        }
        
        //Cull invalid and missing modules
        $moduleManager->validate_active_modules();
        
        $debug = $this->get_debug_info();
        
        add_filter('blc-module-settings-custom_field', array($this, 'make_custom_field_input'), 10, 2);
        
        //Translate and markup-ify module headers for display
        $modules = $moduleManager->get_modules_by_category('', true, true);
        
        //Output the custom broken link/removed link styles for example links
        printf(
            '<style type="text/css">%s %s</style>', 
            $this->conf->options['broken_link_css'],
            $this->conf->options['removed_link_css']
        );
        
        $section_names = array(
            'general' =>  __('General', 'broken-link-checker'),
            'where' =>    __('Look For Links In', 'broken-link-checker'),
            'which' =>    __('Which Links To Check', 'broken-link-checker'),
            'how' =>      __('Protocols & APIs', 'broken-link-checker'),
            'advanced' => __('Advanced', 'broken-link-checker'),
        );
        ?>
        
        <!--[if lte IE 7]>
        <style type="text/css">
        /* Simulate inline-block in IE7 */
        ul.ui-tabs-nav li {
            display: inline; 
            zoom: 1;
        }
        </style>
        <![endif]-->
        
        <div class="wrap" id="blc-settings-wrap">
        <h2><?php _e('Broken Link Checker Options', 'broken-link-checker'); ?></h2>
        
        
        <div id="blc-sidebar">
            <div class="metabox-holder">
                <?php include BLC_DIRECTORY . '/includes/admin/sidebar.php'; ?>
            </div>
        </div>
        
        
        <div id="blc-admin-content">
        
        <form name="link_checker_options" id="link_checker_options" method="post" action="<?php 
            echo admin_url('options-general.php?page=link-checker-settings&noheader=1'); 
        ?>">
        <?php 
            wp_nonce_field('link-checker-options');
        ?>
        
        <div id="blc-tabs">
        
        <ul class="hide-if-no-js">
            <?php
                foreach($section_names as $section_id => $section_name){
                    printf(
                        '<li id="tab-button-%s"><a href="#section-%s" title="%s">%s</a></li>',
                        esc_attr($section_id), 
                        esc_attr($section_id),
                        esc_attr($section_name), 
                        $section_name
                    );                    
                }
            ?>
        </ul>

        <div id="section-general" class="blc-section">
        <h3 class="hide-if-js"><?php echo $section_names['general']; ?></h3>
        
        <table class="form-table">

        <tr valign="top">
        <th scope="row">
            <?php _e('Status','broken-link-checker'); ?>
            <br>
            <a href="javascript:void(0)" id="blc-debug-info-toggle"><?php _e('Show debug info', 'broken-link-checker'); ?></a>
        </th>
        <td>

        <div id='wsblc_full_status'>
            <br/><br/><br/>
        </div>
        
        <table id="blc-debug-info">
        <?php
        
        //Output the debug info in a table
        foreach($debug as $key => $value){
            printf (
                '<tr valign="top" class="blc-debug-item-%s"><th scope="row">%s</th><td>%s<div class="blc-debug-message">%s</div></td></tr>',
                esc_attr($value['state']),
                esc_html($key),
                esc_html($value['value']), 
                (array_key_exists('message', $value) ? esc_html($value['message']) : '')
            );
        }
        ?>
        </table>
        
        </td>
        </tr>

        <tr valign="top">
        <th scope="row"><?php _e('Check each link','broken-link-checker'); ?></th>
        <td>

        <?php
            printf( 
                __('Every %s hours','broken-link-checker'),
                sprintf(
                    '<input type="text" name="check_threshold" id="check_threshold" value="%d" size="5" maxlength="5" />',
                    $this->conf->options['check_threshold']
                )
             ); 
        ?>
        <br/>
        <span class="description">
        <?php _e('Existing links will be checked this often. New links will usually be checked ASAP.', 'broken-link-checker'); ?>
        </span>

        </td>
        </tr>
        
        <tr valign="top">
        <th scope="row"><?php _e('E-mail notifications', 'broken-link-checker'); ?></th>
        <td>
            <p style="margin-top: 0;">
            <label for='send_email_notifications'>
                <input type="checkbox" name="send_email_notifications" id="send_email_notifications"
                <?php checked($this->conf->options['send_email_notifications']); ?>/>
                <?php _e('Send me e-mail notifications about newly detected broken links', 'broken-link-checker'); ?>
            </label><br />
            </p>

            <p>
            <label for='send_authors_email_notifications'>
                <input type="checkbox" name="send_authors_email_notifications" id="send_authors_email_notifications"
                <?php checked($this->conf->options['send_authors_email_notifications']); ?>/>
                <?php _e('Send authors e-mail notifications about broken links in their posts', 'broken-link-checker'); ?>
            </label><br />
            </p>
        </td>
        </tr>

        <tr valign="top">
            <th scope="row"><?php echo __('Notification e-mail address', 'broken-link-checker'); ?></th>
            <td>
                <p>
                <label>
                    <input
                        type="text"
                        name="notification_email_address"
                        id="notification_email_address"
                        value="<?php echo esc_attr($this->conf->get('notification_email_address',