# import stuff
import logging
FORMAT = '%(levelname)s | TIME - %(asctime)s | PROCESS - %(processName)s %(process)d | MSG - %(message)s'
logging.basicConfig(filename='LiuOS.log', encoding='utf-8', level=logging.DEBUG, format=FORMAT)
logging.debug("Created logging config")
import api
logging.debug(f"Loaded LiuOS API {api.VerAPI}")
import hashlib
logging.debug("Imported hashlib")
import getpass
logging.debug("Imported getpass")
import lang
logging.debug(f"Loaded LiuOS {lang.CURRENT_LANG}")
import cred
logging.debug("Imported cred.py")
import os
logging.debug("Imported os")
import sys
logging.debug("Imported sys")
import cmd
logging.debug("Imported cmd")
import runpy
logging.debug("Imported runpy")

class LiuShell(cmd.Cmd):
    intro = lang.SHELL_INTRO
    prompt = 'LiuOS: '
    file = None

    # ----- LiuOS Shell commands -----
    def do_runcmd(self, arg):
        'Runs the host shell command specified. Ex: runcmd echo'
        logging.info("Running command using runcmd in shell")
        os.system(arg)
    def do_runline(self, arg):
        'Runs the Python line specified. Ex: runline print("hello")'
        logging.info("Running Python code using runline in shell")
        exec(arg)
    def do_run(self, arg):
        'Runs the script specified, it must be in the programs dir in the same dir as LiuOS and exist, or Python will crash. Ex: run eteled.py'
        logging.info(f"Running Python file using run in shell")
        if os.path.exists(f"programs/{arg}"):
            runpy.run_path(path_name=f"programs/{arg}")
    def do_clear(self, arg):
        'Clears the terminal'
        os.system('cls' if os.name == 'nt' else 'clear')
    def do_logout(self, arg):
        'Logs out of the system'
        print("Logged out.")
        logging.debug("User logged out")
        return True  # Exit the Cmd loop
    def postloop(self):
        sys.exit()   # Terminate the program after logout

def parse_arg():
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('-f', '--file', type=str, help='Specify a file to run')
    return parser.parse_args()

# Authentication system
attempts = 0
max_attempts = 6

while attempts < max_attempts:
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
        shell = LiuShell()
        args = parse_arg()
        if args.file:
            shell.onecmd(f"run {args.file}")
        else:
            shell.cmdloop()
    else:
        print(lang.INCORRECT_LOGIN)
        logging.error("Incorrect login credentials")
        attempts += 1
        continue
