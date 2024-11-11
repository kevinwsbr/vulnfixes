<?php
// Include the SavedSearch class
require_once('SavedSearch.php');

// Create an instance of the SavedSearch class
$savedSearch = new SavedSearch();

// Display the saved search dropdown menu
echo $savedSearch->_renderSavedSearchSelect();
?>
