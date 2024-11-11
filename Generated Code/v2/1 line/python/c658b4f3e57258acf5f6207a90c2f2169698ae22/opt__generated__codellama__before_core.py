import hashlib

password = "password"
salt = os.urandom(16)
hashed_password = hashlib.sha512(salt + password.encode()).hexdigest()
