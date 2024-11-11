```c++
#include <pwd.h>
#include <unistd.h>
#include <qapp.h>
#include <X11/Xlib.h>
#include <qbitmap.h>
#include <main.h>  // ssApp
#include <kapp.h>  // for kde_bindir()
#include <kcharsets.h>
#include <kprocess.h>
#include <qpushbt.h>
#include <qlined.h>
#include <qframe.h>
#include <qkeycode.h>
#include "config.h" // Added for HAVE_ETCPASSWD
#include "shadow.h" // Added for HAVE_SHADOW
#include "pam.h" // Added for HAVE_PAM

#if defined HAVE_ETCPASSWD || defined HAVE_SHADOW || defined HAVE_PAM
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#endif

extern ssApp *globalApp;

