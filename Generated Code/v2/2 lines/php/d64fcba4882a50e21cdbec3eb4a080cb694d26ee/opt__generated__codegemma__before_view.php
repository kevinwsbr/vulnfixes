// Assuming $this->row is an array containing the data
$viewTable = new ViewTable($this->row);

// Get the HTML table
$table = $viewTable->get_table();

// Display the table
echo $table;
