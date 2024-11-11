[PYTHON]
class SmartSubtransportHttp(SmartSubtransport):
    def __init__(self, owner: TransportSmart):
        super().__init__(owner)
        self.io = None
        self.connected = False
        self.auth_contexts = []
        self.credentials = None
        self.url_credentials = None
        self.connection_data = {}
        self.settings = {
            "on_header_field": self._on_header_field,
            "on_header_value": self._on_header_value,
            "on_headers_complete": self._on_headers_complete,
            "on_body": self._on_body,
            "on_message_complete": self._on_message_complete,
        }

    def action(self, stream: SmartSubtransportStream, url: str, action: int) -> int:
        if not stream:
            return -1

        if (not self.connection_data["host"] or not self.connection_data["port"] or not self.connection_data["path"]) and self._get_connection_data(url):
            return -1

        if not self.connected and self._connect():
            return -1

        if action == GIT_SERVICE_UPLOADPACK_LS:
            return self._uploadpack_ls(stream)

        elif action == GIT_SERVICE_UPLOADPACK:
            return self._uploadpack(stream)

        elif action == GIT_SERVICE_RECEIVEPACK_LS:
            return self._receivepack_ls(stream)

        elif action == GIT_SERVICE_RECEIVEPACK:
            return self._receivepack(stream)

        stream.ptr = None
        return -1

    def close(self) -> int:
        self.connected = False

        if self.io:
            self.io.close()
            self.io = None

        for context in self.auth_contexts:
            if context["free"]:
                context["free"](context)

        self.auth_contexts.clear()

        gitno_connection_data_free_ptrs(self.connection_data)
        memset(self.connection_data, 0x0, sizeof(gitno_connection_data))

        return 0

    def free(self):
        self.close()
        SmartSubtransport.__del__(self)
[/PYTHON]
