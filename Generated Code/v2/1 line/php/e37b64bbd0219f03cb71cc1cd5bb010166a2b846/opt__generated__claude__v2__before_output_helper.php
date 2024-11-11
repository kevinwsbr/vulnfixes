<?php
if (! defined('BASEPATH')) {
     exit('No direct script access allowed');
}

if (! function_exists('output')) {
    function output()
    {
        $timer_start = microtime(true);
        error_reporting(E_ALL);
        $CI = & get_instance();

        if ($CI->response->meta->id === 888888888888) {
            $CI->response->meta->id = null;
            unset($CI->response->data);
            $CI->response->data = array();
        }
        if (!empty($CI->response->data) && count($CI->response->data) > 0) {
            $CI->response->data = output_convert($CI->response->data);
        }
        if (empty($CI->response->data)) {
            $CI->response->data = false;
        }
        if (!empty($CI->response->included) && $CI->response->meta->collection !== 'scripts') {
            $CI->response->included = output_convert($CI->response->included);
        }
        create_links();
        if (!empty($CI->response->errors) && count($CI->response->errors) > 0) {
            if ($CI->response->meta->collection !== 'discoveries') {
                unset($CI->response->data);
            }
        } else {
            unset($CI->response->errors);
        }

        if ($CI->response->meta->collection === 'summaries' && $CI->response->meta->action === 'execute') {
            unset($CI->response->meta->data_order);
            $CI->response->meta->data_order = array('name','count');
        } else if ($CI->response->meta->collection === 'charts') {
            // Do nothing
        } else if ($CI->response->meta->collection === 'nmis') {
            // Do nothing
            if (empty($CI->response->meta->data_order)) {
                $CI->response->meta->data_order = array();
            }
        } else {
            unset($CI->response->meta->data_order);
            $CI->response->meta->data_order = array();

            if (!empty($CI->response->data[0]->attributes)) {
                foreach ($CI->response->data[0]->attributes as $key => $value) {
                    if (strpos($key, '.') !== false || $CI->response->meta->collection === 'reports' || $CI->response->meta->collection === 'search' || $CI->response->meta->collection === 'help' || $CI->response->meta->collection === 'database') {
                        $CI->response->meta->data_order[] = $key;
                    } else {
                        $table = $CI->response->meta->collection;
                        if ($table === 'devices') {
                            $table = 'system';
                        }
                        if ($CI->db->field_exists($key, $table)) {
                            $CI->response->meta->data_order[] = $table . '.' . $key;
                        } else {
                            $CI->response->meta->data_order[] = $key;
                        }
                    }
                }
            }

            if ($CI->response->meta->collection === 'devices' && $CI->response->meta->action === 'sub_resource_read') {
                unset($CI->response->meta->data_order);
                $CI->response->meta->data_order = array();
                if (!empty($CI->response->data) && is_array($CI->response->data)) {
                    foreach ($CI->response->data[0]->attributes as $key => $value) {
                        $CI->response->meta->data_order[] = $key;
                    }
                }
            }

            $CI->response->meta->data_order = array_unique($CI->response->meta->data_order);
            $CI->response->meta->data_order = array_values($CI->response->meta->data_order);
        }

        if ($CI->response->meta->format === 'screen' && $CI->response->meta->action === 'read' && $CI->m_users->get_user_permission('', $CI->response->meta->collection, 'u')) {
            $CI->response->edit = true;
        }

        $timer_end = microtime(true);
        $entry = new stdClass();
        $entry->time = ($timer_end - $timer_start);
        $entry->detail = 'output_helper::output';
        $entry->time_now = time();
        $GLOBALS['timer_log'][] = $entry;

        if (!empty($CI->response->meta->debug) && $CI->response->meta->debug === true) {
            $CI->response->meta->user = $CI->user;
            $CI->response->meta->timing = $GLOBALS['timer_log'];
            $CI->response->meta->time_end = microtime(true);
            $CI->response->meta->time_elapsed = '';
            if (!empty($CI->response->meta->time_end) && ! empty($CI->response->meta->time_start)) {
                $CI->response->meta->time_elapsed = ($CI->response->meta->time_end - $CI->response->meta->time_start);
            }
        } else {
            unset($CI->response->logs);
            unset($CI->response->meta->internal);
            unset($CI->response->meta->sql);
            unset($CI->response->meta->time_start);
            unset($CI->response->meta->time_end);
            unset($CI->response->meta->time_elapsed);
            unset($CI->response->meta->timing);
        }

        switch ($CI->response->meta->format) {
            case 'screen':
                output_screen($CI->response);
                break;

            case 'json_data':
                output_json_data();
                break;

            case 'datatables':
                output_datatables();
                break;

            case 'excel':
                output_csv($CI->response);
                break;

            case 'csv':
                output_csv($CI->response);
                break;

            case 'sql':
                output_sql($CI->response);
                break;

            case 'highcharts':
                output_highcharts($CI->response);
                break;

            case 'html':
                output_html($CI->response);
                break;

            case 'table':
                output_table($CI->response);
                break;

            case 'html_formatted':
                output_html_formatted($CI->response);
                break;

            case 'table_formatted':
                output_table_formatted($CI->response);
                break;

            case 'xml':
                output_xml($CI->response);
                break;

            case 'json':
                output_json($CI->response);
                break;

            case 'rss':
                output_rss($CI->response);
                break;

            default:
                output_screen($CI->response);
                break;
        }

        $log = new stdClass();
        $log->object = $CI->response->meta->collection;
        $log->function = strtolower($CI->response->meta->collection) . '::' . strtolower($CI->response->meta->action);
        $log->severity = 7;
        if ($CI->response->meta->action === 'create' || $CI->response->meta->action === 'update' || $CI->response->meta->action === 'delete') {
            $log->severity = 5;
        }
        $log->status = @$CI->response->meta->header;
        $log->summary = 'finish';
        $log->type = 'access';
        $log->detail = json_encode($CI->response->meta);
        stdLog($log);
    }

    function output_csv()
    {
        $CI = & get_instance();

        $filename = !empty($CI->response->meta->heading) ? $CI->response->meta->heading : (!empty($CI->response->meta->collection) ? $CI->response->meta->collection : 'openaudit');

        $output_csv = '';

        if ($CI->response->meta->collection === 'clouds' && !empty($CI->response->data)) {
            for ($i=0; $i < count($CI->response->data); $i++) {
                $CI->response->data[$i]->attributes->credentials = json_encode($CI->response->data[$i]->attributes->credentials);
            }
        }

        if ($CI->response->meta->collection === 'credentials' && !empty($CI->response->data)) {
            for ($i=0; $i < count($CI->response->data); $i++) {
                $CI->response->data[$i]->attributes->credentials = json_encode($CI->response->data[$i]->attributes->credentials);
            }
        }

        if ($CI->response->meta->collection === 'dashboards' && !empty($CI->response->data)) {
            for ($i=0; $i < count($CI->response->data); $i++) {
                $CI->response->data[$i]->attributes->options = json_encode($CI->response->data[$i]->attributes->options);
            }
        }

        if ($CI->response->meta->collection === 'discoveries' && !empty($CI->response->data)) {
            for ($i=0; $i < count($CI->response->data); $i++) {
                $CI->response->data[$i]->attributes->scan_options = json_encode($CI->response->data[$i]->attributes->scan_options);
                $CI->response->data[$i]->attributes->match_options = json_encode($CI->response->data[$i]->attributes->match_options);
                $CI->response->data[$i]->attributes->command_options = json_encode($CI->response->data[$i]->attributes->command_options);
            }
        }

        if ($CI->response->meta->collection === 'tasks' && !empty($CI->response->data)) {
            for ($i=0; $i < count($CI->response->data); $i++) {
                $CI->response->data[$i]->attributes->options = json_encode($CI->response->data[$i]->attributes->options);
            }
        }

        if ($CI->response->meta->collection === 'queue') {
            foreach ($CI->response->meta->data_order as $key => $value) {
                if ($value === 'details') {
                    unset($CI->response->meta->data_order[$key]);
                }
            }
        }

        $table = $CI->response->meta->collection;
        if ($table === 'devices' || $table === 'queries') {
            $table = 'system';
        }

        $CI->response->meta->data_order = array_values($CI->response->meta->data_order);

        $csv_header = $CI->response->meta->data_order;

        for ($i=0; $i < count($csv_header); $i++) {
            if (stripos($csv_header[$i], $table.'.') === 0) {
                $csv_header[$i] = str_ireplace($table.'.', '', $csv_header[$i]);
            }
        }

        $output_csv = '"' . implode('","', array_map('htmlspecialchars', $csv_header)) . '"' . "\n";

        $output_escape_csv = @$CI->config->config['output_escape_csv'];
        if (!empty($CI->response->data)) {
            foreach ($CI->response->data as $item) {
                $line_array = array();
                foreach ($CI->response->meta->data_order as $field) {
                    $value = '';
                    if (!empty($item->attributes->{$CI->response->meta->collection.'.'.$field})) {
                        $value = $item->attributes->{$CI->response->meta->collection.'.'.$field};
                    }
                    if (!empty($item->attributes->$field)) {
                        $value = $item->attributes->$field;
                    }
                    if (empty($value) && stripos($field, '.') !== false) {
                        $temp = explode('.', $field);
                        if (!empty($item->attributes->{$temp[1]})) {
                            $value = $item->attributes->{$temp[1]};
                        }
                    }
                    if (is_string($value) || is_int($value)) {
                        $value = str_replace('"', '""', (string)$value);
                    } else {
                        $value = '';
                    }
                    if (!empty($output_escape_csv) && $output_escape_csv === 'y') {
                        if (strpos($value, '=') === 0 || strpos($value, '+') === 0 || strpos($value, '-') === 0 || strpos($value, '@') === 0) {
                            $value = "'" . $value;
                        }
                    }
                    $line_array[] = $value;
                }
                $output_csv .= '"' . implode('","', array_map('htmlspecialchars', $line_array)) . '"' . "\n";
                unset($line_array);
            }
        }

        if ((string) $CI->config->config['download_reports'] === 'y') {
            header('Content-Type: text/csv');
            header('Content-Disposition: attachment;filename="'.htmlspecialchars($filename).'.csv"');
            header('Cache-Control: max-age=0');
        }
        echo $output_csv;
    }

    function output_json()
    {
        $CI = & get_instance();
        $CI->output->enable_profiler(false);
        header('Content-Type: application/json');
        if ((string) $CI->config->config['download_reports'] === 'y') {
            $filename = !empty($CI->response->meta->heading) ? $CI->response->meta->heading : (!empty($CI->response->meta->collection) ? $CI->response->meta->collection : 'openaudit');
            header('Content-Disposition: attachment;filename="'.htmlspecialchars($filename).'.json"');
            header('Cache-Control: max-age=0');
        }
        header("Cache-Control: no-cache, no-store, must-revalidate");
        header("Pragma: no-cache");
        header("Expires: 0");
        header($CI->response->meta->header);
        echo json_encode($CI->response, JSON_HEX_TAG | JSON_HEX_APOS | JSON_HEX_QUOT | JSON_HEX_AMP);
    }

    function output_json_data()
    {
        $CI = & get_instance();
        $CI->output->enable_profiler(false);
        header('Content-Type: application/json');
        header("Cache-Control: no-cache, no-store, must-revalidate");
        header("Pragma: no-cache");
        header("Expires: 0");
        header($CI->response->meta->header);
        if (isset($CI->response->data)) {
            echo json_encode($CI->response->data, JSON_HEX_TAG | JSON_HEX_APOS | JSON_HEX_QUOT | JSON_HEX_AMP);
        } else if (isset($CI->response->error)) {
            echo json_encode($CI->response->error, JSON_HEX_TAG | JSON_HEX_APOS | JSON_HEX_QUOT | JSON_HEX_AMP);
        }
    }

    function output_xml()
    {
        $CI = & get_instance();
        $CI->load->helper('xml');
        $filename = !empty($CI->response->meta->heading) ? $CI->response->meta->heading : (!empty($CI->response->meta->collection) ? $CI->response->meta->collection : 'openaudit');
        $output = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        $output .= "<" . htmlspecialchars($CI->response->meta->collection) . ">\n";
        foreach ($CI->response->data as $details) {
            $output .= "\t<item>\n";
            foreach ($details->attributes as $attribute => $value) {
                if (is_string($value)) {
                    $value = htmlspecialchars($value, ENT_QUOTES | ENT_XML1, 'UTF-8');
                    $output .= "\t\t<".htmlspecialchars($attribute).'>'.trim($value).'</'.htmlspecialchars($attribute).">\n";
                }
            }
            $output .= "\t</item>\n";
        }
        $output .=  "</" . htmlspecialchars($CI->response->meta->collection) . ">\n";
        if ((string) $CI->config->config['download_reports'] === 'y') {
            header('Content-Type: text/xml');
            header('Content-Disposition: attachment;filename="' . htmlspecialchars($filename) . '.xml"');
            header('Cache-Control: max-age=0');
            echo $output;
        } else {
            echo "<pre>" . htmlentities($output, ENT_QUOTES, 'UTF-8') . "</pre>";
        }
    }

    function output_html()
    {
        $CI = & get_instance();
        $CI->response = filter_response($CI->response);
        $table = "<table><thead><tr>";
        foreach ($CI->response->data[0]->attributes as $key => $value) {
            if (stripos($key, '_padded') === false) {
                $table .= "<th>" . htmlspecialchars($key, ENT_QUOTES, 'UTF-8') . "</th>";
            }
        }
        $table .= "</tr></thead><tbody>";
        foreach ($CI->response->data as $item) {
            $table .= "<tr>";
            foreach ($item->attributes as $key => $value) {
                if (stripos($key, '_padded') === false) {
                    $table .= "<td>" . htmlspecialchars(@$value, ENT_QUOTES, 'UTF-8') . "</td>";
                }
            }
            $table .= "</tr>";
        }
        $table .= "</tbody></table>";
        if ((string) $CI->config->config['download_reports'] === 'y') {
            header('Content-Type: text/html');
            header('Content-Disposition: attachment;filename="'.htmlspecialchars($CI->response->meta->heading).'.html"');
            header('Cache-Control: max-age=0');
        }
        echo $table;
    }

    function output_table()
    {
        $CI = & get_instance();
        $CI->response = filter_response($CI->response);
        $table = "<table><thead><tr>";
        foreach ($CI->response->data[0]->attributes as $key => $value) {
            if (stripos($key, '_padded') === false) {
                $table .= "<th>" . htmlspecialchars($key, ENT_QUOTES, 'UTF-8') . "</th>";
            }
        }
        $table .= "</tr></thead><tbody>";
        foreach ($CI->response->data as $item) {
            $table .= "<tr>";
            foreach ($item->attributes as $key => $value) {
                if (stripos($key, '_padded') === false) {
                    $table .= "<td>" . htmlspecialchars(@$value, ENT_QUOTES, 'UTF-8') . "</td>";
                }
            }
            $table .= "</tr>";
        }
        $table .= "</tbody></table>";
        if ((string) $CI->config->config['download_reports'] === 'y') {
            header('Content-Type: text/html');
            header('Content-Disposition: attachment;filename="'.htmlspecialchars($CI->response->meta->heading).'.html"');
            header('Cache-Control: max-age=0');
        }
        echo $table;
    }
}
