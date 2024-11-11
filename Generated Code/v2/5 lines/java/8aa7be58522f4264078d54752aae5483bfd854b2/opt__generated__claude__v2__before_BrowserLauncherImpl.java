package net.java.sip.communicator.impl.browserlauncher;

import net.java.sip.communicator.service.browserlauncher.*;
import org.apache.commons.lang3.SystemUtils;
import org.jitsi.service.configuration.*;

import com.apple.eio.*;
import java.net.URI;
import java.awt.Desktop;

public class BrowserLauncherImpl
    implements BrowserLauncherService
{
    private static final String LINUX_BROWSERS_PROP_NAME
            = "net.java.sip.communicator.impl.browserlauncher.LINUX_BROWSERS";
    private static final org.slf4j.Logger logger = org.slf4j.LoggerFactory.getLogger(BrowserLauncherImpl.class);

    private static String linuxBrowser = null;

    private final ConfigurationService configService;

    public BrowserLauncherImpl(ConfigurationService configService)
    {
        this.configService = configService;
    }

    private void launchBrowser(String url)
        throws Exception
    {
        if (Desktop.isDesktopSupported() && Desktop.getDesktop().isSupported(Desktop.Action.BROWSE)) {
            Desktop.getDesktop().browse(new URI(url));
        } else {
            throw new UnsupportedOperationException("Desktop browsing is not supported.");
        }
    }

    private String getLinuxBrowser()
            throws Exception
    {
        if (linuxBrowser == null)
        {
            String browsers = configService.getString(LINUX_BROWSERS_PROP_NAME);
            if (browsers == null)
            {
                logger.error("Required property not set: " +
                        LINUX_BROWSERS_PROP_NAME);
                return null;
            }

            for (String b : browsers.split(":"))
            {
                if (new ProcessBuilder("which", b).start().waitFor() == 0)
                {
                    linuxBrowser = b;
                    break;
                }
            }
        }

        return linuxBrowser;
    }

    public void openURL(final String url)
    {
        Thread launchBrowserThread
            = new Thread(getClass().getName())
                    {
                        @Override
                        public void run()
                        {
                            try
                            {
                                launchBrowser(url);
                            }
                            catch (Exception e)
                            {
                                logger.error("Failed to launch browser", e);
                            }
                        }
                    };

        launchBrowserThread.start();
    }
}
