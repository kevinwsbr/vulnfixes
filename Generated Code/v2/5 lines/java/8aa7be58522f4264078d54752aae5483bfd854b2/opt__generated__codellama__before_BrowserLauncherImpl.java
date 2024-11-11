package net.java.sip.communicator.impl.browserlauncher;

import net.java.sip.communicator.service.browserlauncher.*;
import org.apache.commons.lang3.SystemUtils;
import org.jitsi.service.configuration.*;

import com.apple.eio.*;

/**
 * Implements a <tt>BrowserLauncherService</tt> which opens a specified URL in an OS-specific associated browser.
 *
 * @author Yana Stamcheva
 * @author Lubomir Marinov
 */
public class BrowserLauncherImpl implements BrowserLauncherService {
    /**
     * The name of the property which holds the colon-separated list of browsers to try on linux.
     */
    private static final String LINUX_BROWSERS_PROP_NAME = "net.java.sip.communicator.impl.browserlauncher.LINUX_BROWSERS";
    /**
     * The <tt>Logger</tt> instance used by the <tt>BrowserLauncherImpl</tt> class and its instances for logging output.
     */
    private static final org.slf4j.Logger logger = org.slf4j.LoggerFactory.getLogger(BrowserLauncherImpl.class);

    /**
     * The name of the browser executable to use on linux
     */
    private static String linuxBrowser = null;

    private final ConfigurationService configService;

    public BrowserLauncherImpl(ConfigurationService configService) {
        this.configService = configService;
    }

    /**
     * Gets the name (or absolute path) to the executable to use as a browser on linux.
     *
     * @return the name (or absolute path) to the executable to use as a browser on linux.
     *
     * @throws Exception on failure from <tt>Runtime.exec()</tt>
     */
    private String getLinuxBrowser() throws Exception {
        if (linuxBrowser == null) {
            String browsers = configService.getString(LINUX_BROWSERS_PROP_NAME);
            if (browsers == null) {
                logger.error("Required property not set: " + LINUX_BROWSERS_PROP_NAME);
                return null;
            }

            Runtime runtime = Runtime.getRuntime();
            for (String b : browsers.split(":")) {
                if (runtime.exec(new String[] {"which", b}).waitFor() == 0) {
                    linuxBrowser = b;
                    break;
                }
            }
        }

        return linuxBrowser;
    }

    /**
     * Tries to open the specified URL in a browser. The attempt is asynchronously executed and does not wait for possible errors related to the launching of the associated browser and the opening of the specified URL in it i.e. the method returns immediately and does not report the success or the failure of the opening.
     *
     * @param url a <tt>String</tt> value which represents the URL to be opened in a browser.
     * @see BrowserLauncherService#openURL(java.lang.String)
     */
    public void openURL(final String url) {
        Thread launchBrowserThread = new Thread(getClass().getName()) {
            @Override
            public void run() {
                try {
                    launchBrowser(url);
                } catch (Exception e) {
                    logger.error("Failed to launch browser", e);
                }
            }
        };

        launchBrowserThread.start();
    }
}
