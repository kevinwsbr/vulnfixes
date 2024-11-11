 This is a PHP class named `ObjectManager` which contains methods for exporting objects based on certain filters and parameters. The main function that handles the export process is called `exportObjects`. It takes several arguments such as `$user`, `$returnFormat`, `$filters`, and `$paramsOnly`.

   Inside this method, it first checks if there are any filters provided and sets up the corresponding parameters accordingly. Then it modifies the parameters using a method from an external class (`$exportTool`) if it exists. After that, it prepares the export tool parameters and writes the header to a temporary file.

   Depending on whether a limit is set in the parameters or not, the method either performs a single fetch of objects or iterates through multiple fetches using a private method called `__iteratedFetch`. In each iteration, it fetches a batch of objects based on the current page number and writes them to the temporary file. It also handles any allowed lists and sighting databases if required.

   The `__iteratedFetch` method is a helper function that performs the actual fetching and writing of objects to the temporary file. It takes care of pagination and continues fetching and writing objects until there are no more results left or the limit has been reached.

   There's also a private method called `attributeValueDifferent` which checks if the new value is different from the original value for a given field. This might be used for comparing attribute values during object export or any other related processes.