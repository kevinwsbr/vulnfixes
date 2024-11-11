$output_helper = new OutputHelper();

// Filter the response
$filtered_response = $output_helper->filter_response($CI->response);

// Output the response as HTML
$output_helper->output_html($filtered_response);

// Output the response as plain text
$output_helper->output_table($filtered_response);
