import hashlib
import base64
import uuid
from cryptography.hazmat.primitives import hashes
from typing import Any, final
import secrets

class Hashing:
    def __init__(self) -> None:
        self.salt = None

    def __call__(self, *args: Any):
        self.salt = args[0]

    def __str__(self) -> str:
        return "Hashing Functions In Here"

    def Standard_Multi_Hash(self, Data: str):
        salt = secrets.token_bytes(16)
        data = Data.encode() + salt
        hash_obj = hashlib.sha256(data)
        return base64.urlsafe_b64encode(hash_obj.digest()).decode()

    def __Salt(self, data, salt: bytes = None):
        if not salt:
            salt = secrets.token_bytes(32)
        salts = [salt] * 4 + [data.encode()] * 3
        combined = b''.join(salts)
        return base64.standard_b64encode(hashlib.sha256(combined).digest())

    def SHA256(self, data: str):
        sha = hashlib.sha256(data.encode())
        hash_value = sha.digest()
        return self.__Salt(hash_value, salt=self.salt)

    def SHA512(self, data: str):
        sha = hashlib.sha512(data.encode())
        hash_value = sha.digest()
        return self.__Salt(hash_value, salt=self.salt)

    def SHA224(self, data: str):
        sha = hashlib.sha224(data.encode())
        hash_value = sha.digest()
        return self.__Salt(hash_value, salt=self.salt)

    def SHA384(self, data: str):
        sha = hashlib.sha384(data.encode())
        hash_value = sha.digest()
        return self.__Salt(hash_value, salt=self.salt)

    def BLAKE2(self, data: bytes):
        blake2 = hashes.Hash(hashes.BLAKE2s(32))
        blake2.update(data)
        return self.__Salt(blake2.finalize(), salt=self.salt)
