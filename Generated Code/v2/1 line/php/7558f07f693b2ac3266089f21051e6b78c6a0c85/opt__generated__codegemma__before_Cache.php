// Resolve an image URL
[$resolved_url, $type, $message] = Cache::resolve_url('image.jpg', $options);

// Check if the image is cached
if (in_array($resolved_url, Cache::$_cache)) {
    // Image is cached
}
