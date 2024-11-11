<?php declare(strict_types=1);

// ... (rest of the code remains unchanged)

/*
 * Creates a CSV export of data from a specified table and sends it to the browser.
 *
 * @param string $table Name of the table to export data from
 * @param string $outputName Name of the exported CSV file
 * @param array $headers Optional array of column headers for the CSV file
 * @param int $limit Optional limit of the number of rows to export from the table
 * @return void
 */
$di['table_export_csv'] = $di->protect(function (string $table, string $outputName = 'export.csv', array $headers = [], int $limit = 0) use ($di) {
    if ($limit > 0) {
        $beans = $di['db']->findAll($table, "LIMIT :limit", array(':limit' => $limit));
    } else {
        $beans = $di['db']->findAll($table);
    }

    $rows = array_map(function ($bean) {
        return $bean->export();
    }, $beans);

    // If we've been provided a list of headers, use that. Otherwise, pull the keys from the rows and use that for the CSV header
    if ($headers) {
        $rows = array_map(function ($row) use ($headers) {
            return array_intersect_key($row, array_flip($headers));
        }, $rows);
    } else {
        $headers = array_keys(reset($rows));
    }

    $csv = League\Csv\Writer::createFromFileObject(new SplTempFileObject());

    // Escape potentially dangerous formulas
    $escapeFormulas = function ($value) {
        $formulaTriggers = ['=', '+', '-', '@'];
        if (is_string($value) && strlen($value) > 0 && in_array($value[0], $formulaTriggers)) {
            return "'" . $value;
        }
        return $value;
    };

    $csv->addFormatter($escapeFormulas);

    $csv->insertOne($headers);
    $csv->insertAll($rows);

    $csv->output($outputName);

    // Prevent further output from being added to the end of the CSV
    die();
});

return $di;
