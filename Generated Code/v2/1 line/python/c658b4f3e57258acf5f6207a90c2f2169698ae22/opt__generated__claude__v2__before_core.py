# import stuff
import logging
import api
import hashlib
import getpass
import lang
import cred
import os
import sys
import cmd
import runpy
import shlex
import subprocess

FORMAT = '%(levelname)s | TIME - %(asctime)s | PROCESS - %(processName)s %(process)d | MSG - %(message)s'
logging.basicConfig(filename='LiuOS.log', encoding='utf-8', level=logging.DEBUG, format=FORMAT)
logging.debug("Created logging config")
logging.debug(f"Loaded LiuOS API {api.VerAPI}")
logging.debug("Imported hashlib")
logging.debug("Imported getpass")
logging.debug(f"Loaded LiuOS {lang.CURRENT_LANG}")
logging.debug("Imported cred.py")
logging.debug("Imported os")
logging.debug("Imported sys")
logging.debug("Imported cmd")
logging.debug("Imported runpy")

class LiuShell(cmd.Cmd):
    intro = lang.SHELL_INTRO
    prompt = 'LiuOS: '
    file = None

    # ----- LiuOS Shell commands -----
    def do_runcmd(self, arg):
        'Runs the host shell command specified. Ex: runcmd echo'
        logging.info("Running command using runcmd in shell")
        try:
            subprocess.run(shlex.split(arg), check=True)
        except subprocess.CalledProcessError as e:
            print(f"Command failed with exit code {e.returncode}")

    def do_runline(self, arg):
        'Runs the Python line specified. Ex: runline print("hello")'
        logging.info("Running Python code using runline in shell")
        try:
            exec(arg, {'__builtins__': None}, {})
        except Exception as e:
            print(f"Error executing Python code: {e}")

    def do_run(self, arg):
        'Runs the script specified, it must be in the programs dir in the same dir as LiuOS and exist, or Python will crash. Ex: run eteled.py'
        logging.info(f"Running Python file using run in shell")
        try:
            runpy.run_path(path_name=os.path.join("programs", arg))
        except Exception as e:
            print(f"Error running script: {e}")

    def do_clear(self, arg):
        'Clears the terminal'
        os.system('cls' if os.name == 'nt' else 'clear')

    def do_logout(self, arg):
        'Closes the shell. Ex: logout'
        logging.warning("Logging out shell session")
        print('Logging out...')
        self.close()
        return True

    def do_shutdown(self, arg):
        'Closes the shell, and quits the script. Ex: shutdown'
        print('Logging out...')
        logging.info("Shut down using shell command")
        sys.exit(0)

    # ----- record and playback -----
    def do_savecmd(self, arg):
        'Save future commands to filename:  RECORD rose.cmd'
        try:
            self.file = open(arg, 'w')
        except IOError as e:
            print(f"Error opening file: {e}")

    def do_opencmd(self, arg):
        'Playback commands from a file:  PLAYBACK rose.cmd'
        self.close()
        try:
            with open(arg) as f:
                self.cmdqueue.extend(f.read().splitlines())
        except IOError as e:
            print(f"Error opening file: {e}")

    def precmd(self, line):
        line = line.lower()
        if self.file and 'playback' not in line:
            print(line, file=self.file)
        return line

    def close(self):
        if self.file:
            self.file.close()
            self.file = None

def parse(arg):
    'Convert a series of zero or more numbers to an argument tuple'
    return tuple(map(int, arg.split()))

# Counter
attempts = 0

def actualsys():
    logging.debug("Launched main system")
    os.system('cls' if os.name == 'nt' else 'clear')
    logging.debug("Loaded LiuOS Shell")
    LiuShell().cmdloop()

logging.debug("Assigned main system function")

if os.environ.get('GITHUB_ACTIONS') == "true":
    logging.info('Running on GitHub Actions, not using the LiuOS Shell')
    print(lang.ENTER_USERNAME_LOGIN)
    print(lang.ENTER_PASSWD_LOGIN)
    print(lang.FAKE_SUCCESSFUL_LOGIN)
    logging.warning("Fake login completed")
    print(lang.SHELL_INTRO)
    print(lang.SAMPLE_ABC)
    print(lang.SAMPLE_STRING)
    TestProg = "programs/helloworld.py"
    try:
        runpy.run_path(path_name=TestProg)
    except Exception as e:
        print(f"Error running test program: {e}")
    print("Code completed")
else:
    # Authentication system
    while attempts < 6:
        username = input(lang.ENTER_USERNAME_LOGIN)
        logging.debug('Entered username')
        password = getpass.getpass(lang.ENTER_PASSWD_LOGIN)
        logging.debug('Entered password')
        bytehash = hashlib.sha512(password.encode())
        pwdreshash = bytehash.hexdigest()
        logging.debug('Generated hash of password')
        
        if username == cred.loginname and pwdreshash == cred.loginpass:
            print(lang.SUCCESSFUL_LOGIN)
            logging.debug('Correct login credentials, logged in')
            actualsys()
            break
        else:
            print(lang.INCORRECT_LOGIN)
            logging.error("Incorrect login credentials")
            attempts += 1
            if attempts == 6:
                print("Too many password attempts. Please try again later.")
                logging.warning("Maximum login attempts reached")
                sys.exit(1)
