public class SubversionSCM extends SCM implements Serializable {
    // ... (other code remains unchanged)

    public static class PasswordCredential extends Credential {
        private final String userName;
        private final Secret password;

        public PasswordCredential(String userName, String password) {
            this.userName = userName;
            this.password = Secret.fromString(password);
        }

        @Override
        public SVNAuthentication createSVNAuthentication(String kind) {
            if(kind.equals(ISVNAuthenticationManager.SSH))
                return new SVNSSHAuthentication(userName, Secret.toString(password).toCharArray(), -1, false);
            else
                return new SVNPasswordAuthentication(userName, Secret.toString(password), false);
        }
    }

    // ... (other code remains unchanged)

    public static class SshPublicKeyCredential extends Credential {
        private final String userName;
        private final Secret passphrase;
        private final String id;

        public SshPublicKeyCredential(String userName, String passphrase, File keyFile) throws SVNException {
            this.userName = userName;
            this.passphrase = Secret.fromString(passphrase);

            Random r = new Random();
            StringBuilder buf = new StringBuilder();
            for(int i=0;i<16;i++)
                buf.append(Integer.toHexString(r.nextInt(16)));
            this.id = buf.toString();

            try {
                File savedKeyFile = getKeyFile();
                FileUtils.copyFile(keyFile, savedKeyFile);
                setFilePermissions(savedKeyFile, "600");
            } catch (IOException e) {
                throw new SVNException(
                        SVNErrorMessage.create(SVNErrorCode.AUTHN_CREDS_UNAVAILABLE,"Unable to save private key").initCause(e));
            }
        }

        // ... (other methods remain unchanged)

        @Override
        public SVNSSHAuthentication createSVNAuthentication(String kind) throws SVNException {
            if(kind.equals(ISVNAuthenticationManager.SSH)) {
                try {
                    Channel channel = Channel.current();
                    String privateKey;
                    if(channel!=null) {
                        // remote
                        privateKey = channel.call(new Callable<String,IOException>() {
                            private static final long serialVersionUID = -3088632649290496373L;

                            public String call() throws IOException {
                                return FileUtils.readFileToString(getKeyFile(),"iso-8859-1");
                            }
                        });
                    } else {
                        privateKey = FileUtils.readFileToString(getKeyFile(),"iso-8859-1");
                    }
                    return new SVNSSHAuthentication(userName, privateKey.toCharArray(), Secret.toString(passphrase).toCharArray(), -1, false);
                } catch (IOException e) {
                    throw new SVNException(
                            SVNErrorMessage.create(SVNErrorCode.AUTHN_CREDS_UNAVAILABLE,"Unable to load private key").initCause(e));
                } catch (InterruptedException e) {
                    throw new SVNException(
                            SVNErrorMessage.create(SVNErrorCode.AUTHN_CREDS_UNAVAILABLE,"Unable to load private key").initCause(e));
                }
            } else
                return null; // unknown
        }
    }

    // ... (other code remains unchanged)
}
