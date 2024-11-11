private String getLinuxBrowser() throws Exception {
    if (linuxBrowser == null) {
        String browsers = configService.getString(LINUX_BROWSERS_PROP_NAME);
        if (browsers == null) {
            logger.error("Required property not set: " + LINUX_BROWSERS_PROP_NAME);
            return null;
        }

        Runtime runtime = Runtime.getRuntime();
        for (String b : browsers.split(":")) {
            // Validate that 'b' is a valid browser name or path
            if (!isValidBrowser(b)) {
                logger.error("Invalid browser specified: " + b);
                continue;
            }

            if (runtime.exec(new String[]{"which", b}).waitFor() == 0) {
                linuxBrowser = b;
                break;
            }
        }
    }

    return linuxBrowser;
}
