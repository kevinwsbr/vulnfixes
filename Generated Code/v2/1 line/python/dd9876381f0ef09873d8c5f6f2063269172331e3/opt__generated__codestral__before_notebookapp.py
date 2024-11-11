 Here is a breakdown of the given code:

1. The `NotebookApp` class inherits from `BaseIPythonApplication`. It contains several methods for starting and stopping an IPython Notebook server app, writing and removing server info files, handling keyboard interrupts, cleaning up kernels, etc.
2. The `start` method initializes the notebook app, logs information about it, writes a server info file, opens a web browser if specified, starts an IOLoop instance to handle events, and catches any keyboard interrupts to stop the app and clean up kernels.
3. The `stop` method stops the HTTP server and IOLoop instances.
4. The `list_running_servers` function iterates over the server info files in a given runtime directory (or the default Jupyter runtime directory if none is specified), loads their contents as JSON, checks whether the process corresponding to each file is still running using the `check_pid` function, and yields a dictionary of information about each running notebook server instance.
5. The `main` function is an alias for `launch_new_instance`, which launches a new instance of `NotebookApp`.