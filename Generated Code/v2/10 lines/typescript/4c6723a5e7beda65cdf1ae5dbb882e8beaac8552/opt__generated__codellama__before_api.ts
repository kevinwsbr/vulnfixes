
[PYTHON]
import json
from typing import Any, Dict

class OpenIDConnectProvider:
    def __init__(self) -> None:
        self.providers = {}

    def register(self, provider_config: Dict[str, Any]) -> None:
        self.providers[provider_config["issuer"]] = provider_config

    def get_issuer(self, access_token: str) -> str:
        for issuer, config in self.providers.items():
            if access_token == config["client_id"] and config["client_secret"]:
                return issuer
        return None

    def get_user_info(self, access_token: str) -> Dict[str, Any]:
        issuer = self.get_issuer(access_token)
        if not issuer:
            raise Exception("Invalid access token")
        config = self.providers[issuer]
        response = json.loads(open(f"{config['userinfo_endpoint']}?access_token={access_token}", "r").read())
        return response["data"]
 [/PYTHON]
