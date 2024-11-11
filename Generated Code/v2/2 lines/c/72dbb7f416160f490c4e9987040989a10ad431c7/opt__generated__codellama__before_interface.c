// Initialize a cURL session
$ch = curl_init();

// Set URL options
curl_setopt($ch, CURLOPT_URL, "http://www.example.com/");
curl_setopt($ch, CURLOPT_RETURNTRANSFER, true);

// Execute the request and return the response data
$response = curl_exec($ch);

// Close the cURL session
curl_close($ch);
