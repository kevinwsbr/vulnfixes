// Create an instance of expPaginator with the desired columns
$paginator = new expPaginator($columns);

// Generate the sort dropdown options
$sortOptions = $paginator->sort_dropdown();

// Use the sort options in your view template to create a sort dropdown menu
