$ch = curl_init();

// Set some options
curl_setopt($ch, CURLOPT_URL, 'example.com');

// Reset the session handle
curl_reset($ch);
