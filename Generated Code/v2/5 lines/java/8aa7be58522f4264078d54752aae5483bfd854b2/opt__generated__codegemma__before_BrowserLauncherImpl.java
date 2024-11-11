private void launchBrowser(String url) throws Exception {
    if (SystemUtils.IS_OS_MAC) {
        FileManager.openURL(url);
    } else if (SystemUtils.IS_OS_WINDOWS) {
        Runtime.getRuntime().exec("rundll32 url.dll,FileProtocolHandler " + url);
    } else {
        String browser = getLinuxBrowser();

        if (browser == null) {
            logger.error("Could not find web browser");
        } else {
            // Sanitize the URL to prevent command injection vulnerabilities
            url = java.net.URLEncoder.encode(url, "UTF-8");
            Runtime.getRuntime().exec(new String[]{browser, url});
        }
    }
}
