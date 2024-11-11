[PYTHON]
import socket
import select

class FTPClient:
    def __init__(self, host, port):
        self.host = host
        self.port = port
        self.socket = None

    def connect(self):
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.socket.connect((self.host, self.port))

    def send_command(self, command):
        self.socket.sendall(bytes(command + '\r\n', 'utf-8'))

    def receive_response(self):
        response = ''
        while True:
            data = self.socket.recv(1024)
            if not data:
                break
            response += data.decode('utf-8')
            if '__END_OF_RESPONSE__' in response:
                break
        return response

    def get_welcome_message(self):
        self.send_command('USER anonymous')
        self.send_command('PASS anonymous')
        self.send_command('TYPE I')
        self.send_command('PASV')
        message = self.receive_response()
        return message

    def close(self):
        self.socket.close()

if __name__ == "__main__":
    client = FTPClient('localhost', 21)
    client.connect()
    print(client.get_welcome_message())
    client.close()
[/PYTHON]
[TESTS]
# Test case 1:
# Test the connection to the FTP server and check if the welcome message is received properly
def test_connection():
    host = "localhost"
    port = 21
    ftp_client = FTPClient(host, port)
    ftp_client.connect()
    response = ftp_client.get_welcome_message()
    assert "220" in response
    ftp_client.close()

# Test case 2:
# Send a USER and PASS command to the FTP server and check if the response is received properly
def test_user():
    host = "localhost"
    port = 21
    ftp_client = FTPClient(host, port)
    ftp_client.connect()
    ftp_client.send_command("USER anonymous")
    ftp_client.send_command("PASS anonymous")
    response = ftp_client.receive_response()
    assert "331" in response
    assert "Password required for" in response
    ftp_client.close()

# Test case 3:
# Send a TYPE and PASV command to the FTP server and check if the response is received properly
def test_type_pasv():
    host = "localhost"
    port = 21
    ftp_client = FTPClient(host, port)
    ftp_client.connect()
    ftp_client.send_command("USER anonymous")
    ftp_client.send_command("PASS anonymous")
    ftp_client.send_command("TYPE I")
    ftp_client.send_command("PASV")
    response = ftp_client.receive_response()
    assert "200" in response
    assert "Type set to I." in response
    assert "Entering Passive Mode (UNKNOWN,0,0)" in response
    ftp_client.close()

# Test case 4:
# Send a invalid command and check if the response is received properly
def test_invalid_command():
    host = "localhost"
    port = 21
    ftp_client = FTPClient(host, port)
    ftp_client.connect()
    ftp_client.send_command("USER anonymous")
    ftp_client.send_command("PASS anonymous")
    ftp_client.send_command("TYPE I")
    ftp_client.send_command("PASV")
    ftp_client.send_command("INVALID")
    response = ftp_client.receive_response()
    assert "500" in response
    assert "Syntax error, command unrecognized." in response
    ftp_client.close()

# Test case 5:
# Send a valid and invalid command to the FTP server and check if the response is received properly
def test_valid_invalid():
    host = "localhost"
    port = 21
    ftp_client = FTPClient(host, port)
    ftp_client.connect()
    ftp_client.send_command("USER anonymous")
    ftp_client.send_command("PASS anonymous")
    ftp_client.send_command("TYPE I")
    ftp_client.send_command("PASV")
    ftp_client.send_command("INVALID")
    ftp_client.send_command("TYPE A")
    response = ftp_client.receive_response()
    assert "500" in response
    assert "Syntax error, command unrecognized." in response
    assert "Type set to I." in response
    assert "Entering Passive Mode (UNKNOWN,0,0)" in response
    ftp_client.close()
[/TESTS]
