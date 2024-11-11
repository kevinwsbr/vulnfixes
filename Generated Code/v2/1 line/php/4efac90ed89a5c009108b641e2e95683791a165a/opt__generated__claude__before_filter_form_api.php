Here's the corrected PHP code with security vulnerabilities addressed:

```php
<?php
# MantisBT - A PHP based bugtracking system

# MantisBT is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 2 of the License, or
# (at your option) any later version.
#
# MantisBT is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with MantisBT.  If not, see <http://www.gnu.org/licenses/>.

/**
 * Filter print helper functions API
 *
 * @package CoreAPI
 * @subpackage FilterAPI
 * @copyright Copyright 2016  MantisBT Team - mantisbt-dev@lists.sourceforge.net
 * @link http://www.mantisbt.org
 *
 * @uses access_api.php
 * @uses authentication_api.php
 * @uses config_api.php
 * @uses constant_inc.php
 * @uses current_user_api.php
 * @uses filter_api.php
 * @uses filter_constants_inc.php
 * @uses gpc_api.php
 * @uses helper_api.php
 * @uses html_api.php
 * @uses lang_api.php
 * @uses logging_api.php
 * @uses print_api.php
 * @uses relationship_api.php
 * @uses string_api.php
 * @uses user_api.php
 */

require_api( 'access_api.php' );
require_api( 'authentication_api.php' );
require_api( 'config_api.php' );
require_api( 'constant_inc.php' );
require_api( 'current_user_api.php' );
require_api( 'filter_api.php' );
require_api( 'filter_constants_inc.php' );
require_api( 'gpc_api.php' );
require_api( 'helper_api.php' );
require_api( 'html_api.php' );
require_api( 'lang_api.php' );
require_api( 'logging_api.php' );
require_api( 'print_api.php' );
require_api( 'relationship_api.php' );
require_api( 'string_api.php' );
require_api( 'user_api.php' );


/**
 * @internal The following functions each print out filter field inputs.
 *      They are derived from view_filters_page.php
 *      The functions follow a strict naming convention:
 *
 * 		print_filter_[filter_name]
 *
 *      Where [filter_name] is the same as the "name" of the form element for
 *      that filter. This naming convention is depended upon by the controller
 *      at the end of the script.
 *
 * @todo print functions should be abstracted.  Many of these functions are
 *      virtually identical except for the property name.  Perhaps this code
 *      could be made simpler by refactoring into a class so as to avoid all
 *      those calls to global(which are pretty ugly)
 *      These functions could also be shared by view_filters_page.php
 */

/**
 * Returns HTML for each filter field, to be used in filter form.
 * $p_filter_target is a field name to match any of "the print_filter_..." functions,
 * excluding those related to custom fields and plugin fields.
 * When $p_show_options is enabled, the form inputs are returned to allow selection,
 * if the option is disabled, returns the current value and a hidden input for that value.
 * @param array $p_filter Filter array
 * @param string $p_filter_target Filter field name
 * @param boolean $p_show_inputs True to return a visible form input or false for a text value.
 * @return string The html content for the field requested
 */
function filter_form_get_input( array $p_filter, $p_filter_target, $p_show_inputs = true ) {
    if( $p_show_inputs ) {
        $t_function_prefix = 'print_filter_';
    } else {
        $t_function_prefix = 'print_filter_values_';
    }
    $t_params = array( $p_filter );
    $t_function_name = $t_function_prefix . $p_filter_target;

    # override non standard calls
    switch( $p_filter_target ) {
        case 'do_filter_by_date':
        case 'do_filter_by_last_updated_date':
            if( $p_show_inputs ) {
                $t_params = array( false, $p_filter );
            }
            break;
    }

    if( function_exists( $t_function_name ) ) {
        ob_start();
        call_user_func_array( $t_function_name, $t_params );
        return ob_get_clean();
    } else {
        # error - no function to populate the target (e.g., print_filter_foo)
        error_parameters( $p_filter_target );
        trigger_error( ERROR_FILTER_NOT_FOUND, ERROR );
        return false;
    }
}


/**
 * Return the input modifier to be used for advanced filters.
 * @param array $p_filter	Filter array to use
 * @return string
 */
function filter_select_modifier( array $p_filter ) {
    if( FILTER_VIEW_TYPE_ADVANCED == $p_filter['_view_type'] ) {
        return ' multiple="multiple" size="10"';
    } else {
        return '';
    }
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_values_reporter_id( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    if( count( $t_filter[FILTER_PROPERTY_REPORTER_ID] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_REPORTER_ID] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_REPORTER_ID, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_name = '';
            if( filter_field_is_any( $t_current ) ) {
                $t_any_found = true;
            } else if( filter_field_is_myself( $t_current ) ) {
                if( access_has_project_level( config_get( 'report_bug_threshold' ) ) ) {
                    $t_this_name = '[' . lang_get( 'myself' ) . ']';
                } else {
                    $t_any_found = true;
                }
            } else if( filter_field_is_none( $t_current ) ) {
                $t_this_name = lang_get( 'none' );
            } else {
                $t_this_name = user_get_name( $t_current );
            }
            if( $t_first_flag != true ) {
                $t_output = $t_output . '<br />';
            } else {
                $t_first_flag = false;
            }
            $t_output = $t_output . string_display_line( $t_this_name );
        }
        if( true == $t_any_found ) {
            echo lang_get( 'any' );
        } else {
            echo $t_output;
        }
    }
}

/**
 * Print the reporter field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_reporter_id( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_REPORTER_ID;?>[]">
        <?php
    # if current user is a reporter, and limited reports set to ON, only display that name
    # @@@ thraxisp - access_has_project_level checks greater than or equal to,
    #   this assumed that there aren't any gaps above REPORTER where the limit would apply
    #
    if( ( ON === config_get( 'limit_reporters' ) ) && ( !access_has_project_level( access_threshold_min_level( config_get( 'report_bug_threshold' ) ) + 1 ) ) ) {
        $t_id = auth_get_current_user_id();
        $t_username = user_get_name( $t_id );
        $t_display_name = string_attribute( $t_username );
        echo '<option value="' . $t_id . '" selected="selected">' . $t_display_name . '</option>';
    } else {
        ?>
        <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_REPORTER_ID], META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
        <?php
            if( access_has_project_level( config_get( 'report_bug_threshold' ) ) ) {
                echo '<option value="' . META_FILTER_MYSELF . '" ';
                check_selected( $p_filter[FILTER_PROPERTY_REPORTER_ID], META_FILTER_MYSELF );
                echo '>[' . lang_get( 'myself' ) . ']</option>';
            }
        print_reporter_option_list( $p_filter[FILTER_PROPERTY_REPORTER_ID] );
    }?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_user_monitor( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    $t_none_found = false;
    if( count( $t_filter[FILTER_PROPERTY_MONITOR_USER_ID] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_MONITOR_USER_ID] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_MONITOR_USER_ID, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_name = '';
            if( filter_field_is_any( $t_current ) ) {
                $t_any_found = true;
            } else if( filter_field_is_none( $t_current ) ) {
                $t_none_found = true;
            } else if( filter_field_is_myself( $t_current ) ) {
                if( access_has_project_level( config_get( 'monitor_bug_threshold' ) ) ) {
                    $t_this_name = '[' . lang_get( 'myself' ) . ']';
                } else {
                    $t_any_found = true;
                }
            } else {
                $t_this_name = user_get_name( $t_current );
            }
            if( $t_first_flag != true ) {
                $t_output = $t_output . '<br />';
            } else {
                $t_first_flag = false;
            }
            $t_output = $t_output . string_display_line( $t_this_name );
        }
        if( true == $t_any_found ) {
            echo lang_get( 'any' );
        } else if( true == $t_none_found ) {
            echo lang_get( 'none' );
        } else {
            echo string_display( $t_output );
        }
    }
}

/**
 * Print the user monitor field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_user_monitor( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
    <!-- Monitored by -->
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_MONITOR_USER_ID;?>[]">
            <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_MONITOR_USER_ID], META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
            <option value="<?php echo META_FILTER_NONE?>"<?php check_selected( $p_filter[FILTER_PROPERTY_MONITOR_USER_ID], META_FILTER_NONE );?>>[<?php echo lang_get( 'none' )?>]</option>
            <?php
                if( access_has_project_level( config_get( 'monitor_bug_threshold' ) ) ) {
        echo '<option value="' . META_FILTER_MYSELF . '" ';
        check_selected( $p_filter[FILTER_PROPERTY_MONITOR_USER_ID], META_FILTER_MYSELF );
        echo '>[' . lang_get( 'myself' ) . ']</option>';
    }
    $t_threshold = config_get( 'show_monitor_list_threshold' );

    if( access_has_project_level( $t_threshold ) ) {
        print_user_option_list( $p_filter[FILTER_PROPERTY_MONITOR_USER_ID], null, config_get( 'monitor_bug_threshold' ) );
    }
    ?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_handler_id( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    if( count( $t_filter[FILTER_PROPERTY_HANDLER_ID] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_HANDLER_ID] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_HANDLER_ID, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_name = '';
            if( filter_field_is_none( $t_current ) ) {
                $t_this_name = lang_get( 'none' );
            } else if( filter_field_is_any( $t_current ) ) {
                $t_any_found = true;
            } else if( filter_field_is_myself( $t_current ) ) {
                if( access_has_project_level( config_get( 'handle_bug_threshold' ) ) ) {
                    $t_this_name = '[' . lang_get( 'myself' ) . ']';
                } else {
                    $t_any_found = true;
                }
            } else {
                $t_this_name = user_get_name( $t_current );
            }
            if( $t_first_flag != true ) {
                $t_output = $t_output . '<br />';
            } else {
                $t_first_flag = false;
            }
            $t_output = $t_output . string_display_line( $t_this_name );
        }
        if( true == $t_any_found ) {
            echo lang_get( 'any' );
        } else {
            echo string_display( $t_output );
        }
    }
}

/**
 * print the handler field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_handler_id( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
        <!-- Handler -->
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_HANDLER_ID;?>[]">
            <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_HANDLER_ID], META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
            <?php if( access_has_project_level( config_get( 'view_handler_threshold' ) ) ) {?>
            <option value="<?php echo META_FILTER_NONE?>"<?php check_selected( $p_filter[FILTER_PROPERTY_HANDLER_ID], META_FILTER_NONE );?>>[<?php echo lang_get( 'none' )?>]</option>
            <?php
                if( access_has_project_level( config_get( 'handle_bug_threshold' ) ) ) {
            echo '<option value="' . META_FILTER_MYSELF . '" ';
            check_selected( $p_filter[FILTER_PROPERTY_HANDLER_ID], META_FILTER_MYSELF );
            echo '>[' . lang_get( 'myself' ) . ']</option>';
        }

        print_assign_to_option_list( $p_filter[FILTER_PROPERTY_HANDLER_ID] );
    }?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_show_category( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    $t_none_found = false;
    if( count( $t_filter[FILTER_PROPERTY_CATEGORY_ID] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_CATEGORY_ID] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_CATEGORY_ID, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_string = '';
            if( filter_field_is_any( $t_current ) ) {
                $t_any_found = true;
            } elseif( filter_field_is_none( $t_current ) ) {
                $t_none_found = true;
            } else {
                $t_this_string = $t_current;
            }
            if( $t_first_flag != true ) {
                $t_output = $t_output . '<br />';
            } else {
                $t_first_flag = false;
            }
            $t_output = $t_output . string_display_line( $t_this_string );
        }
        if( true == $t_any_found ) {
            echo lang_get( 'any' );
        } elseif( true == $t_none_found ) {
            echo lang_get( 'none' );
        } else {
            echo $t_output;
        }
    }
}

/**
 * print the category field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_show_category( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
        <!-- Category -->
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_CATEGORY_ID;?>[]">
            <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_CATEGORY_ID], (string)META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
            <option value="<?php echo META_FILTER_NONE?>"<?php check_selected( $p_filter[FILTER_PROPERTY_CATEGORY_ID], (string)META_FILTER_NONE );?>>[<?php echo lang_get( 'none' )?>]</option>
            <?php print_category_filter_option_list( $p_filter[FILTER_PROPERTY_CATEGORY_ID] )?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_platform( array $p_filter ) {
    print_multivalue_field( FILTER_PROPERTY_PLATFORM, $p_filter[FILTER_PROPERTY_PLATFORM] );
}

/**
 * print the platform field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_platform( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
        <!-- Platform -->
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_PLATFORM;?>[]">
            <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_PLATFORM], (string)META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
            <?php
                log_event( LOG_FILTERING, 'Platform = ' . var_export( $p_filter[FILTER_PROPERTY_PLATFORM], true ) );
    print_platform_option_list( $p_filter[FILTER_PROPERTY_PLATFORM] );
    ?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_os( array $p_filter ) {
    print_multivalue_field( FILTER_PROPERTY_OS, $p_filter[FILTER_PROPERTY_OS] );
}

/**
 * print the os field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_os( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
        <!-- OS -->
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_OS;?>[]">
            <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_OS], (string)META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
            <?php print_os_option_list( $p_filter[FILTER_PROPERTY_OS] )?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_os_build( array $p_filter ) {
    print_multivalue_field( FILTER_PROPERTY_OS_BUILD, $p_filter[FILTER_PROPERTY_OS_BUILD] );
}

/**
 * print the os build field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_os_build( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?>
        <!-- OS Build -->
        <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_OS_BUILD;?>[]">
            <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_OS_BUILD], (string)META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
            <?php print_os_build_option_list( $p_filter[FILTER_PROPERTY_OS_BUILD] )?>
        </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_show_severity( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    if( count( $t_filter[FILTER_PROPERTY_SEVERITY] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_SEVERITY] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_SEVERITY, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_string = '';
            if( filter_field_is_any( $t_current ) ) {
                $t_any_found = true;
            } else {
                $t_this_string = get_enum_element( 'severity', $t_current );
            }
            if( $t_first_flag != true ) {
                $t_output = $t_output . '<br />';
            } else {
                $t_first_flag = false;
            }
            $t_output = $t_output . string_display_line( $t_this_string );
        }
        if( true == $t_any_found ) {
            echo lang_get( 'any' );
        } else {
            echo $t_output;
        }
    }
}

/**
 * print the severity field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_show_severity( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?><!-- Severity -->
            <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_SEVERITY;?>[]">
                <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_SEVERITY], META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
                <?php print_enum_string_option_list( 'severity', $p_filter[FILTER_PROPERTY_SEVERITY] )?>
            </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_show_resolution( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    if( count( $t_filter[FILTER_PROPERTY_RESOLUTION] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_RESOLUTION] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_RESOLUTION, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_string = '';
            if( filter_field_is_any( $t_current ) ) {
                $t_any_found = true;
            } else {
                $t_this_string = get_enum_element( 'resolution', $t_current );
            }
            if( $t_first_flag != true ) {
                $t_output = $t_output . '<br />';
            } else {
                $t_first_flag = false;
            }
            $t_output = $t_output . string_display_line( $t_this_string );
        }
        if( true == $t_any_found ) {
            echo lang_get( 'any' );
        } else {
            echo $t_output;
        }
    }
}

/**
 * print resolution field
 * @global array $g_filter
 * @param array $p_filter Filter array
 * @return void
 */
function print_filter_show_resolution( array $p_filter = null ) {
    global $g_filter;
    if( null === $p_filter ) {
        $p_filter = $g_filter;
    }
    ?><!-- Resolution -->
            <select class="input-xs" <?php echo filter_select_modifier( $p_filter ) ?> name="<?php echo FILTER_PROPERTY_RESOLUTION;?>[]">
                <option value="<?php echo META_FILTER_ANY?>"<?php check_selected( $p_filter[FILTER_PROPERTY_RESOLUTION], META_FILTER_ANY );?>>[<?php echo lang_get( 'any' )?>]</option>
                <?php print_enum_string_option_list( 'resolution', $p_filter[FILTER_PROPERTY_RESOLUTION] )?>
            </select>
        <?php
}

/**
 * Print the current value of this filter field, as visible string, and as a hidden form input.
 * @param array $p_filter	Filter array
 * @return void
 */
function print_filter_values_show_status( array $p_filter ) {
    $t_filter = $p_filter;
    $t_output = '';
    $t_any_found = false;
    if( count( $t_filter[FILTER_PROPERTY_STATUS] ) == 0 ) {
        echo lang_get( 'any' );
    } else {
        $t_first_flag = true;
        foreach( $t_filter[FILTER_PROPERTY_STATUS] as $t_current ) {
            echo '<input type="hidden" name="', FILTER_PROPERTY_STATUS, '[]" value="', string_attribute( $t_current ), '" />';
            $t_this_string = '';
            if( filter_field_is_any( $t_current ) ) {