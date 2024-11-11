 
[PYTHON]
class CounterWidget(object):
    """
    This is an example of a backend widget that displays the current value of a counter.
    """

    def __init__(self, module, header):
        self.module = module
        self.header = header
        self.template_path = 'path/to/template.html'

    def display(self, template=None):
        if template is not None:
            self.template_path = template

    def load(self):
        # retrieve the current value of the counter from the database or elsewhere
        current_value = 42

        # store content
        SpoonFile.setContent('path/to/file', current_value, True, False)

    def isAllowed(self):
        # check if the user has the rights to view this widget
        return BackendAuthentication.isAllowedAction('index', 'settings')

    def setColumn(self, column):
        # set the column where the widget will be displayed
        self.column = column

    def setPosition(self, position):
        # set the position of the widget in its column
        self.position = position
[/PYTHON]
