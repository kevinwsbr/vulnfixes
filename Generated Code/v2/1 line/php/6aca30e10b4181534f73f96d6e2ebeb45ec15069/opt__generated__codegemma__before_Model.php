// Create a new blog post
$newPost = [
    // post data
];
$postId = BlogModel::createPost($newPost);

// Update a category
$updatedCategory = [
    // category data
];
BlogModel::updateCategory($updatedCategory);
