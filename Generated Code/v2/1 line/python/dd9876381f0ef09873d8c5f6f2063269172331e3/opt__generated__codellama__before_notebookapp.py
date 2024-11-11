[PYTHON]
from typing import List, Optional
import json

class NotebookApp:
    def __init__(self, config: dict):
        self.config = config
    
    @staticmethod
    def list_running_servers(runtime_dir=None) -> List[dict]:
        if runtime_dir is None:
            runtime_dir = jupyter_runtime_dir()

        # The runtime dir might not exist
        if not os.path.isdir(runtime_dir):
            return []

        running_servers = []
        for file in os.listdir(runtime_dir):
            if file.startswith('nbserver-'):
                with io.open(os.path.join(runtime_dir, file), encoding='utf-8') as f:
                    info = json.load(f)

                # Simple check whether that process is really still running
                # Also remove leftover files from IPython 2.x without a pid field
                if ('pid' in info) and check_pid(info['pid']):
                    running_servers.append(info)
        return running_servers

    def start(self) -> None:
        # Read the config file
        cfg = self.read_config()
        
        if cfg is None:
            print("Error reading config")
            sys.exit(1)
        
        # Initialize the tornado app
        app = tornado.web.Application(self.get_handlers(), **cfg)
        
        # Start the HTTP server
        http_server = tornado.httpserver.HTTPServer(app)
        http_server.listen(port=int(self.config["NotebookApp"]["ip"]) + 12345, xheaders=True)
        
        print("Starting notebook server")
        ioloop = tornado.ioloop.IOLoop.current()
        try:
            ioloop.start()
        except KeyboardInterrupt:
            ioloop.stop()
        finally:
            ioloop.close(all_fds=True)
    
    def read_config(self):
        config_file = self.config["NotebookApp"]["config_file"]
        try:
            with io.open(config_file, encoding='utf-8') as f:
                cfg = json.load(f)
        except Exception as e:
            print("Error loading config from %s: %s" % (config_file, e))
            return None
        
        # Make sure we have all the required settings
        for setting in ("notebook_dir", "ip", "port"):
            if not cfg["NotebookApp"][setting]:
                print("Error loading config from %s: missing '%s' value" % (config_file, setting))
                return None
        
        return cfg
    
    def get_handlers(self):
        handlers = [
            (r"/api/(?P<path>.*)", tornado.web.FallbackHandler, dict(fallback=tornado.wsgi.WSGIContainer(self.get_flask_app()))),
            (r"/(favicon\.ico|robots\.txt|static/.*|login.*|files.*|tree\?*|auth\?*|welcome\??*|_images\/?.*|.*\.(css|html|js|png))", tornado.web.StaticFileHandler, dict(path=os.path.join(os.path.dirname(__file__), "static"), default_filename="index.html")),
            (r".*", tornado.web.FallbackHandler, dict(fallback=tornado.wsgi.WSGIContainer(self.get_flask_app()))),
        ]
        
        return handlers
    
    def get_flask_app(self):
        app = flask.Flask(__name__)
        app.config["JSONIFY_PRETTYPRINT_REGULAR"] = True
        app.config["JSON_SORT_KEYS"] = False
        app.config["SECRET_KEY"] = 'secret'
        
        @app.route("/api/notebooks", methods=['GET'])
        def notebooks():
            return jsonify(self.list_running_servers())
        
        @app.route("/api/notebooks", methods=["POST"])
        def start_notebook():
            # Start the notebook server
            print("Starting notebook server")
            
            # TODO: Implement this
            return "Not implemented"
        
        @app.route("/api/notebooks/<path:name>", methods=["DELETE"])
        def stop_notebook(name):
            # Stop the notebook server
            print("Stopping notebook server")
            
            # TODO: Implement this
            return "Not implemented"
        
        return app
[/PYTHON]
