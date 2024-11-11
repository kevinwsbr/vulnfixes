**Summary:**

The code snippet you provided is the main entry point for running an IPython Notebook server. It defines a `NotebookApp` class that inherits from `IPythonApplication` and extends its functionality with additional features like logging, browser opening, and server information persistence.

**Key Features:**

- **Server Information:** The `server_info()` method gathers and returns information about the server, such as its PID, port, and authentication token.
- **Server Info File:** The `write_server_info_file()` method persists the server information to a JSON file named `nbserver-<pid>.json` in the runtime directory.
- **Browser Opening:** The code attempts to open the notebook server in a web browser based on the configured browser settings.
- **Kernel Management:** The `cleanup_kernels()` method ensures that all kernels associated with the server are properly stopped when the server shuts down.

**Usage:**

The `main()` function is the entry point for running the notebook server. It initializes the application, logs server information, and starts the server loop.

**Additional Features:**

- The `list_running_servers()` function provides a way to list information about running notebook servers based on the profile name.
- The code handles keyboard interrupts and ensures proper kernel cleanup and server information removal upon termination.

**Note:**

- The code requires the `ipython` and `tornado` libraries for its functionality.
- The `jupyter_runtime_dir()` function is assumed to be available for determining the runtime directory.
- The `check_pid()` function is not included in the code snippet and should be implemented separately.