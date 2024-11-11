 /* Curl Functions */
#ifdef HAVE_CURL

/* {{{ proto resource curl_init([string url])
   Initialize a cURL session */
PHP_FUNCTION(curl_init)
{
	php_curl *ch;
	zend_string *url = NULL;

	if (zend_parse_parameters(ZEND_NUM_ARGS(), "|S", &url) == FAILURE) {
		return;
	}

	ch = pecalloc(1, sizeof(php_curl), 1);
	ch->cp = curl_easy_init();
	if (!ch->cp) {
		pefree(ch, 1);
		RETURN_FALSE;
	}

#ifdef ZTS
	ts_allocate_id(&ch->thread_safe, 0, NULL, 0);
#endif

	if (url && url->len > 0) {
		curl_easy_setopt(ch->cp, CURLOPT_URL, url->val);
	}

	_php_curl_reset_handlers(ch);
	_php_curl_set_default_options(ch);
	_php_curl_postfields(ch);

#ifdef HAVE_CURLINFO_CONTENT_TYPE
	/* CURLOPT_FAILONERROR was introduced in libcurl 7.12.2 */
	if (PHP_CURL_OPT_FALSE >= 0) {
		curl_easy_setopt(ch->cp, CURLOPT_FAILONERROR, PHP_CURL_OPT_FALSE);
	}
#endif

	RETURN_RES(zend_register_resource(ch, le_curl));
}
/* }}} */

/* {{{ proto bool curl_setopt(resource ch, int option, mixed value)
   Set an option on the given cURL session */
PHP_FUNCTION(curl_setopt)
{
	zend_long       opt;
	zval            *value;
	php_curl        *ch;
	CURLcode        errornum = CURLE_OK;
	int             old_errno = EG(errno);
#ifdef HAVE_CURLOPT_INTERFACE
	char            ifname[64];
#endif

	if (zend_parse_parameters(ZEND_NUM_ARGS(), "rlz", &ch, &opt, &value) == FAILURE) {
		return;
	}

	SEPARATE_ZVAL(&value);

	if ((ch = (php_curl*)zend_fetch_resource(Z_RES_P(ch), le_curl_name, le_curl)) == NULL) {
		RETURN_FALSE;
	}

#define SET_OPTION(opt, val) do { \
	errornum = curl_easy_setopt(ch->cp, opt, (val)); \
} while (0)

	switch (opt) {
	case CURLOPT_AUTOREFERER:
#ifdef HAVE_CURLOPT_FOLLOWLOCATION
	case CURLOPT_FOLLOWLOCATION:
#endif
	case CURLOPT_RETURNTRANSFER:
	case CURLOPT_FAILONERROR:
	case CURLOPT_NOPROGRESS:
	case CURLOPT_TCP_NODELAY:
#ifdef HAVE_CURLOPT_CONNECTTIMEOUT_MS
	case CURLOPT_CONNECTTIMEOUT_MS:
#endif
#ifdef HAVE_CURLOPT_DNS_CACHE_TIMEOUT
	case CURLOPT_DNS_CACHE_TIMEOUT:
#endif
#ifdef HAVE_CURLOPT_HEADER
	case CURLOPT_HEADER:
#endif
#if defined(HAVE_CURLINFO_CONTENT_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FORBID_REUSE:
#endif
#ifdef HAVE_CURLOPT_FRESH_CONNECT
	case CURLOPT_FRESH_CONNECT:
#endif
#ifdef HAVE_CURLOPT_MAXCONNECTS
	case CURLOPT_MAXCONNECTS:
#endif
#if defined(HAVE_CURLOPT_FORBID_REUSE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FORBID_REUSE:
#endif
#ifdef HAVE_CURLOPT_MAXAGE_CONN
	case CURLOPT_MAXAGE_CONN:
#endif
#if defined(HAVE_CURLOPT_IPRESOLVE) && defined(CURL_IPRESOLVE_V4)
	/* For IPv6 support */
	case CURLOPT_IPRESOLVE:
#endif
#ifdef HAVE_CURLOPT_MAXREDIRS
	case CURLOPT_MAXREDIRS:
#endif
#ifdef HAVE_CURLOPT_ENCODING
	case CURLOPT_ENCODING:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(CURLPROTO_ALL)
	/* For FTP, FTPS and SFTP support */
	case CURLOPT_PROTOCOLS:
#endif
#ifdef HAVE_CURLOPT_REDIR_PROTOCOLS
	case CURLOPT_REDIR_PROTOCOLS:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(CURLPROTO_ALL)
	/* For Gopher and Telnet support */
	case CURLOPT_PROTOCOLS:
#endif
#ifdef HAVE_CURLOPT_SSL_VERIFYHOST
	case CURLOPT_SSL_VERIFYHOST:
#endif
#ifdef HAVE_CURLOPT_SSL_VERIFYPEER
	case CURLOPT_SSL_VERIFYPEER:
#endif
#if defined(HAVE_CURLOPT_TRANSFERENCODING) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_TRANSFERENCODING:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPGET:
#endif
#if defined(HAVE_CURLOPT_POSTREDIR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_POSTREDIR:
#endif
#ifdef HAVE_CURLINFO_HEADER_OUT
	case CURLOPT_HEADER:
#endif
#ifdef HAVE_CURLOPT_HTTPHEADER
	case CURLOPT_HTTPHEADER:
#endif
#if defined(HAVE_CURLINFO_CONTENT_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_UNRESTRICTED_AUTH:
#endif
#ifdef HAVE_CURLOPT_FTPAPPEND
	case CURLOPT_FTPAPPEND:
#endif
#if defined(HAVE_CURLINFO_CONTENT_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLOPT_FTP_CREATE_MISSING_DIRS
	case CURLOPT_FTP_CREATE_MISSING_DIRS:
#endif
#if defined(HAVE_CURLINFO_CONTENT_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_PROXYAUTH:
#endif
#ifdef HAVE_CURLOPT_NETRC
	case CURLOPT_NETRC:
#endif
#if defined(HAVE_CURLINFO_CONTENT_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLOPT_PROXYTYPE
	case CURLOPT_PROXYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPAUTH:
#endif
#if defined(HAVE_CURLOPT_MAXREDIRS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_MAXREDIRS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PUT:
#endif
#if defined(HAVE_CURLOPT_UPLOAD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_NOBODY:
#endif
#if defined(HAVE_CURLOPT_CRLF) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_CRLF:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HEADERFUNCTION:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_INFILESIZE:
#endif
#if defined(HAVE_CURLOPT_FTPSSLAUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTPSSLAUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPHEADER:
#endif
#if defined(HAVE_CURLOPT_TCP_NODELAY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_TCP_NODELAY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPASCII:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPRT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTP_USE_EPRT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_VERBOSE:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPSV) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTP_USE_EPSV:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOSTS_ERRNO:
#endif
#if defined(HAVE_CURLOPT_PROXYAUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_PROXYAUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTP_USE_EPSV:
#endif
#if defined(HAVE_CURLOPT_CONNECTTIMEOUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_CONNECTTIMEOUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_WRITEFUNCTION:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPRT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTP_USE_EPRT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_CONNECTTIMEOUT:
#endif
#if defined(HAVE_CURLOPT_TIMEOUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_TIMEOUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_LOW_SPEED_LIMIT:
#endif
#if defined(HAVE_CURLOPT_DNS_USE_GLOBAL_CACHE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_DNS_USE_GLOBAL_CACHE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_LOW_SPEED_TIME:
#endif
#if defined(HAVE_CURLOPT_FTP_SSL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTP_SSL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_DNS_CACHE_TIMEOUT:
#endif
#if defined(HAVE_CURLOPT_BUFFERSIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_BUFFERSIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_MAXREDIRS:
#endif
#if defined(HAVE_CURLOPT_NOSIGNAL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_NOSIGNAL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PORT:
#endif
#if defined(HAVE_CURLOPT_NOPROGRESS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_NOPROGRESS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FOLLOWLOCATION:
#endif
#if defined(HAVE_CURLOPT_SSL_VERIFYPEER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_SSL_VERIFYPEER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_UNRESTRICTED_AUTH:
#endif
#if defined(HAVE_CURLOPT_POST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_POST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSL_VERIFYHOST:
#endif
#if defined(HAVE_CURLOPT_DIRLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_DIRLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIEFILE:
#endif
#if defined(HAVE_CURLOPT_READFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_READFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_ERRORBUFFER:
#endif
#if defined(HAVE_CURLOPT_FTP_CREATE_MISSING_DIRS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_CREATE_MISSING_DIRS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_POSTFIELDS:
#endif
#if defined(HAVE_CURLOPT_PROXY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_PROXY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTP_FILEMETHOD:
#endif
#if defined(HAVE_CURLOPT_SOCKS5_HOSTNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_SOCKS5_HOSTNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYPORT:
#endif
#if defined(HAVE_CURLOPT_RESUME_FROM) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_RESUME_FROM:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPPROXYTUNNEL:
#endif
#if defined(HAVE_CURLOPT_COOKIE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_COOKIE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTPAPPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_IPRESOLVE:
#endif
#if defined(HAVE_CURLOPT_FTPASCII) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTPASCII:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_ACCEPT_ENCODING:
#endif
#if defined(HAVE_CURLOPT_USE_SSL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_USE_SSL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLAUTH:
#endif
#if defined(HAVE_CURLOPT_TRANSFERTEXT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_TRANSFERTEXT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PUT:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_PROXYUSERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTP_USE_EPSV:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_USERPWD:
#endif
#if defined(HAVE_CURLOPT_TCP_NODELAY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TCP_NODELAY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPAUTH:
#endif
#if defined(HAVE_CURLOPT_FTP_SKIP_PASV_IP) && defined(PHP_SIGCHILD)
	/* For HTTP status code parsing */
	case CURLOPT_FTP_SKIP_PASV_IP:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYAUTH:
#endif
#if defined(HAVE_CURLOPT_FTP_SSL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_SSL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_AUTOREFERER:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSL_CTX_FUNCTION:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_TIME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOW_SPEED_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_CONNECTTIMEOUT_MS:
#endif
#if defined(HAVE_CURLOPT_POSTREDIR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTREDIR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTP_USE_EPRT:
#endif
#if defined(HAVE_CURLOPT_HTTPGET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPGET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_STDERR:
#endif
#if defined(HAVE_CURLOPT_PROXYTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSH_AUTH_TYPES:
#endif
#if defined(HAVE_CURLOPT_REDIR_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REDIR_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTP_DOMAIN:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSH_COMPRESSION:
#endif
#if defined(HAVE_CURLOPT_SOCKS5_AUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SOCKS5_AUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSH_HOST_PUBLIC_KEY_MD5:
#endif
#if defined(HAVE_CURLOPT_SSL_VERIFYSTATUS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSL_VERIFYSTATUS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_POSTFIELDSIZE_LARGE:
#endif
#if defined(HAVE_CURLOPT_SSH_PRIVATE_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PRIVATE_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PATH_AS_IS:
#endif
#if defined(HAVE_CURLOPT_UNIX_SOCKET_PATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_UNIX_SOCKET_PATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_INTERFACE:
#endif
#if defined(HAVE_CURLOPT_CONNECTTO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CONNECTTO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTP09_ALLOWED:
#endif
#if defined(HAVE_CURLOPT_SSL_OPTIONS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSL_OPTIONS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTP_CREATE_MISSING_DIRS:
#endif
#if defined(HAVE_CURLOPT_TCP_KEEPALIVE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TCP_KEEPALIVE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_MAIL_FROM:
#endif
#if defined(HAVE_CURLOPT_SUPPRESS_CONNECT_HEADERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SUPPRESS_CONNECT_HEADERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPLISTONLY:
#endif
#if defined(HAVE_CURLOPT_SSL_ENABLE_ALPN) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSL_ENABLE_ALPN:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_RESOLVE:
#endif
#if defined(HAVE_CURLOPT_DNS_SERVERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_SERVERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSL_FALSESTART:
#endif
#if defined(HAVE_CURLOPT_TCP_FASTOPEN) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TCP_FASTOPEN:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS:
#endif
#if defined(HAVE_CURLOPT_PRE_PROXY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PRE_PROXY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_NO_ALPN:
#endif
#if defined(HAVE_CURLOPT_LOCALPORTRANGE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOCALPORTRANGE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSH_KNOWNHOSTS:
#endif
#if defined(HAVE_CURLOPT_ABSTRACT_UNIX_SOCKET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ABSTRACT_UNIX_SOCKET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_GSSAPI_DELEGATION:
#endif
#if defined(HAVE_CURLOPT_PROXY_SERVICE_NAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SERVICE_NAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_TFTP_BLKSIZE:
#endif
#if defined(HAVE_CURLOPT_DISALLOW_USERNAME_IN_URL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DISALLOW_USERNAME_IN_URL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_KEEP_SENDING_ON_ERROR:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXY_TLSAUTH_USERNAME:
#endif
#if defined(HAVE_CURLOPT_LOGIN_OPTIONS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOGIN_OPTIONS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_ACCEPT_ENCODING:
#endif
#if defined(HAVE_CURLOPT_SSH_PUBLIC_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PUBLIC_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_POSTFIELDS:
#endif
#if defined(HAVE_CURLOPT_READFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_READFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_WRITEHEADER:
#endif
#if defined(HAVE_CURLOPT_HTTP200ALIASES) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTP200ALIASES:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HEADERDATA:
#endif
#if defined(HAVE_CURLOPT_MAXCONNECTS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAXCONNECTS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYUSERPWD:
#endif
#if defined(HAVE_CURLOPT_HTTPPOST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPPOST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_REDIR_PROTOCOLS:
#endif
#if defined(HAVE_CURLOPT_SSLKEYPASSWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLKEYPASSWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIEJAR:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_QUOTE:
#endif
#if defined(HAVE_CURLOPT_SSLCERTPASSWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLCERTPASSWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIESESSION:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIELIST:
#endif
#if defined(HAVE_CURLOPT_CONNECTTO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CONNECTTO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FOLLOWLOCATION:
#endif
#if defined(HAVE_CURLOPT_WRITEFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLAUTH:
#endif
#if defined(HAVE_CURLOPT_PROXYHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPAUTH:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDSIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDSIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYTYPE:
#endif
#if defined(HAVE_CURLOPT_SSLKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPGET:
#endif
#if defined(HAVE_CURLOPT_HEADERFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADERFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_POSTREDIR:
#endif
#if defined(HAVE_CURLOPT_PUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPPORT:
#endif
#if defined(HAVE_CURLOPT_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYAUTH:
#endif
#if defined(HAVE_CURLOPT_POSTQUOTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTQUOTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_INTERFACE:
#endif
#if defined(HAVE_CURLOPT_FTPASCII) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPASCII:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYPASSWORD:
#endif
#if defined(HAVE_CURLOPT_TRANSFERTEXT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TRANSFERTEXT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPPROXYTUNNEL:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPAPPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_IGNORECONTENTLENGTH:
#endif
#if defined(HAVE_CURLOPT_FTPLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPCREATEMISSINGDIRS:
#endif
#if defined(HAVE_CURLOPT_POST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PROXYPORT:
#endif
#if defined(HAVE_CURLOPT_HTTPPUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPPUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_PUTDATA:
#endif
#if defined(HAVE_CURLOPT_FTPSSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPSSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_CRNL:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYUSERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLVERSION:
#endif
#if defined(HAVE_CURLOPT_TIMEOUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TIMEOUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_RESUMEFROM:
#endif
#if defined(HAVE_CURLOPT_REFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIESESSION:
#endif
#if defined(HAVE_CURLOPT_FTPSSL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPSSL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIEFILE:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPUSEEPSV) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPUSEEPSV:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIEJAR:
#endif
#if defined(HAVE_CURLOPT_USERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_HTTPHEADER:
#endif
#if defined(HAVE_CURLOPT_RANGE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_RANGE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLAUTH:
#endif
#if defined(HAVE_CURLOPT_PROXY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPPASV:
#endif
#if defined(HAVE_CURLOPT_ERRORBUFFER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ERRORBUFFER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLCERTTYPE:
#endif
#if defined(HAVE_CURLOPT_STDERR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_STDERR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_INFILESIZE:
#endif
#if defined(HAVE_CURLOPT_HTTPPOST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPPOST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCIPHER:
#endif
#if defined(HAVE_CURLOPT_CONNECTTIMEOUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CONNECTTIMEOUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLCCC:
#endif
#if defined(HAVE_CURLOPT_HEADERFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADERFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_COOKIE:
#endif
#if defined(HAVE_CURLOPT_LOWSPEEDLIMIT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOWSPEEDLIMIT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLAUTH:
#endif
#if defined(HAVE_CURLOPT_NOBODY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NOBODY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_AUTOREFERER:
#endif
#if defined(HAVE_CURLOPT_WRITEFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLKEYTYPE:
#endif
#if defined(HAVE_CURLOPT_INFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_INFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXREDIRS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAXREDIRS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLVERSION:
#endif
#if defined(HAVE_CURLOPT_UPLOAD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEY:
#endif
#if defined(HAVE_CURLOPT_HTTPGET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPGET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYTYPE:
#endif
#if defined(HAVE_CURLOPT_PUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLVERIFYHOST:
#endif
#if defined(HAVE_CURLOPT_PROGRESSFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROGRESSFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLVERIFYPEER:
#endif
#if defined(HAVE_CURLOPT_POST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPKERBOPTS:
#endif
#if defined(HAVE_CURLOPT_TCPNODELAY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TCPNODELAY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTTYPE:
#endif
#if defined(HAVE_CURLOPT_HTTPPROXYTUNNEL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPPROXYTUNNEL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLCACERT:
#endif
#if defined(HAVE_CURLOPT_DNSRESOLVERSTARTFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNSRESOLVERSTARTFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_POSTREDIR:
#endif
#if defined(HAVE_CURLOPT_WRITEHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_FTPSSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDSIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDSIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTP200ALIASES) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTP200ALIASES:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCAFILE:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPAPPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCACERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FILETIME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FILETIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCACERT:
#endif
#if defined(HAVE_CURLOPT_FTPASCII) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPASCII:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPPORT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPPORT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPRAW) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPRAW:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLCERTPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPSSLAUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPSSLAUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADERFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADERFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPAUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPAUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPGET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPGET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_IGNORECONTENTLENGTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_IGNORECONTENTLENGTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPPOST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPPOST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_INFILESIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_INFILESIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_IOCTLFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_IOCTLFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXFILESIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAXFILESIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NETRC) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NETRC:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NOBODY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NOBODY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NOPROGRESS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NOPROGRESS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NOSIGNAL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NOSIGNAL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROGRESSFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROGRESSFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_READFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_READFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SEEKFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SEEKFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CRLF) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CRLF:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_QUOTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_QUOTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPAPPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPPORT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPPORT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPSSLAUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPSSLAUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPASCII) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPASCII:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPSV) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_USE_EPSV:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_LIMIT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOW_SPEED_LIMIT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_TIME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOW_SPEED_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_RESUME_FROM) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_RESUME_FROM:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPPOST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPPOST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_UPLOAD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_BUFFERSIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_BUFFERSIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTP_VERSION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTP_VERSION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_IFMODSINCE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_IFMODSINCE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIEFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLVERSION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLVERSION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TIMECONDITION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TIMECONDITION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CUSTOMREQUEST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CUSTOMREQUEST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_STDERR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_STDERR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TRANSFERTEXT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TRANSFERTEXT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_RETURNTRANSFER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_RETURNTRANSFER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_QUOTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_QUOTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_READFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_READFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_READDATA) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_READDATA:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEDATA) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEDATA:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_UPLOAD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADERFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADERFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADERDATA) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADERDATA:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REQUEST_TARGET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REQUEST_TARGET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_URL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_URL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYUSERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYAUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYAUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTREDIR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTREDIR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_RESUME_FROM) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_RESUME_FROM:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIESESSION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIESESSION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIEFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SHARE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SHARE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEJAR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIEJAR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADEROPT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HEADEROPT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_AUTOREFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_AUTOREFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPPORT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPPORT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_QUOTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_QUOTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_WRITEHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTP200ALIASES) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTP200ALIASES:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MUTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MUTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_SERVERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_SERVERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ACCEPT_ENCODING) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ACCEPT_ENCODING:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ADDRESS_SCOPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ADDRESS_SCOPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CRLFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CRLFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ISSUERCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ISSUERCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_KEYPASSWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_KEYPASSWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTQUOTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTQUOTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PREQUOTE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PREQUOTE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYUSERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOGIN_OPTIONS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOGIN_OPTIONS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYUSERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYPASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYPASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_KRB4LEVEL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_KRB4LEVEL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PINNEDPUBLICKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PINNEDPUBLICKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_PRIVATE_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PRIVATE_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_EGDSOCKET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_EGDSOCKET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_RANDOM_FILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_RANDOM_FILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIEFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEJAR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIEJAR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CAINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CAINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CAPATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CAPATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLCERTTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLCERTTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLKEYTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSLKEYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_PUBLIC_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PUBLIC_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NETRC_FILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NETRC_FILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_SERVERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_SERVERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ISSUERCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ISSUERCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYUSERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYCAINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYCAINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYCAPATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYCAPATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYSSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYSSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYSSLCERTTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYSSLCERTTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYKEYTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYKEYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYSSLKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYSSLKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYSSLKEYTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYSSLKEYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_KRB4LEVEL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_KRB4LEVEL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOGIN_OPTIONS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOGIN_OPTIONS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CONNECT_TO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CONNECT_TO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_TYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_XOAUTH2_BEARER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_XOAUTH2_BEARER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SOCKS5_GSSAPI_SERVICE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SOCKS5_GSSAPI_SERVICE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_TYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ABSTRACT_UNIX_SOCKET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ABSTRACT_UNIX_SOCKET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_KNOWNHOSTS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_KNOWNHOSTS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REDIR_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REDIR_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_HOST_PUBLIC_KEY_MD5) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_HOST_PUBLIC_KEY_MD5:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAIL_RCPT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAIL_RCPT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_PRIVATE_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PRIVATE_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_ACCOUNT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_ACCOUNT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEJAR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_COOKIEJAR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SOCKS5_GSSAPI_SERVICE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SOCKS5_GSSAPI_SERVICE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PRIVATE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PRIVATE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SHARE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SHARE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSH_PRIVATE_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSH_PRIVATE_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_PUBLIC_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PUBLIC_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_ALTERNATIVE_TO_USER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_ALTERNATIVE_TO_USER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_CAINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_CAINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXFILESIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAXFILESIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_INFILESIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_INFILESIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_INTERFACE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_INTERFACE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_LOCAL_IP4) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_LOCAL_IP4:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_LOCAL_IP6) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_LOCAL_IP6:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_XOAUTH2_BEARER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_XOAUTH2_BEARER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLS13_CIPHERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLS13_CIPHERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DISALLOW_USERNAME_IN_URL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DISALLOW_USERNAME_IN_URL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_TYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ABSTRACT_UNIX_SOCKET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ABSTRACT_UNIX_SOCKET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SUPPRESS_CONNECT_HEADERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SUPPRESS_CONNECT_HEADERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REQUEST_TARGET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REQUEST_TARGET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SOCKS5_AUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SOCKS5_AUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_KNOWNHOSTS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_KNOWNHOSTS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_TYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSH_KNOWNHOSTS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSH_KNOWNHOSTS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_SERVERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DNS_SERVERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAIL_AUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAIL_AUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_RESOLVER_START_DATA) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_RESOLVER_START_DATA:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HAPROXYPROTOCOL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HAPROXYPROTOCOL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_STREAM_WEIGHT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_STREAM_WEIGHT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TCP_FASTOPEN) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TCP_FASTOPEN:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_KEEPIDLE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_KEEPIDLE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTREDIR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POSTREDIR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSH_HOST_PUBLIC_KEY_SHA256) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSH_HOST_PUBLIC_KEY_SHA256:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOCALPORT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOCALPORT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOCALPORTRANGE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOCALPORTRANGE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CONNECT_TO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CONNECT_TO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_CAINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_CAINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_CAPATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_CAPATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSL_CIPHER_LIST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSL_CIPHER_LIST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLS13_CIPHERS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLS13_CIPHERS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_TYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_TYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ABSTRACT_UNIX_SOCKET) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_ABSTRACT_UNIX_SOCKET:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DOH_URL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_DOH_URL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HSTSREADFUNCTIONS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HSTSREADFUNCTIONS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTP09_ALLOWED) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_HTTP09_ALLOWED:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXAGE_CONN) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAXAGE_CONN:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MIMEPOST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MIMEPOST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NETRC_FILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NETRC_FILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_CAINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_CAINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_CAPATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_CAPATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_CRLFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_CRLFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_ISSUERCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_ISSUERCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_KEYPASSWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_KEYPASSWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_PINNEDPUBLICKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_PINNEDPUBLICKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLCERTTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLCERTTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLKEYTYPE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLKEYTYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLCERT_BLOB) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLCERT_BLOB:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_SSLKEY_BLOB) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_SSLKEY_BLOB:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXY_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXY_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REDIR_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REDIR_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SOCKS5_AUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SOCKS5_AUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_KNOWNHOSTS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_KNOWNHOSTS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_PRIVATE_KEYFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_SSH_PRIVATE_KEYFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TCP_NODELAY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TCP_NODELAY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TFTP_BLKSIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TFTP_BLKSIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_PASSWORD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_PASSWORD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TLSAUTH_USERNAME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_TLSAUTH_USERNAME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_UNIX_SOCKET_PATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_UNIX_SOCKET_PATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_UPLOAD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_USERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROXYUSERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NOPROGRESS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_NOPROGRESS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_READFUNCTION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_READFUNCTION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPAPPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPSV) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_USE_EPSV:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_LIMIT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOW_SPEED_LIMIT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_TIME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_LOW_SPEED_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXREDIRS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_MAXREDIRS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_POST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REDIR_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_REDIR_PROTOCOLS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPRT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FTP_USE_EPRT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTP200ALIASES) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_HTTP200ALIASES:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_AUTOREFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_AUTOREFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ACCEPT_ENCODING) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_ACCEPT_ENCODING:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TRANSFER_ENCODING) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_TRANSFER_ENCODING:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FOLLOWLOCATION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_FOLLOWLOCATION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTREDIR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_POSTREDIR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_PUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_REFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_INFILESIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_INFILESIZE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_COOKIE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_COOKIEFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSL_VERIFYHOST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSL_VERIFYHOST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSL_VERIFYPEER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSL_VERIFYPEER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CAINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_CAINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CAPATH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_CAPATH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEJAR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_COOKIEJAR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSL_CIPHER_LIST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSL_CIPHER_LIST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_BINARYTRANSFER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_BINARYTRANSFER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CERTINFO) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_CERTINFO:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_CRLFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_CRLFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_ISSUERCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_ISSUERCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_KEYPASSWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_KEYPASSWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLKEY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSLKEY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSL_VERIFYSTATUS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSL_VERIFYSTATUS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_USERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_UNRESTRICTED_AUTH) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_UNRESTRICTED_AUTH:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_FTPAPPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPASCII) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_FTPASCII:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_FTPLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPSV) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_FTP_USE_EPSV:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_TRANSFERTEXT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_TRANSFERTEXT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROXYUSERPWD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_PROXYUSERPWD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTP200ALIASES) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_HTTP200ALIASES:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_HEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NOBODY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_NOBODY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_UPLOAD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_POST:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DIRLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_DIRLISTONLY:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_APPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_APPEND:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NETRC) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_NETRC:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FOLLOWLOCATION) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_FOLLOWLOCATION:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_PUT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POSTFIELDS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_POSTFIELDS:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REFERER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_REFERER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_USERAGENT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_USERAGENT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_COOKIE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_HTTPHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEFILE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_COOKIEFILE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSLCERT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_SSLCERT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_WRITEHEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_WRITEHEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_COOKIEJAR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_COOKIEJAR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_STDERR) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_STDERR:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_VERBOSE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_VERBOSE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HEADER) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CWRAP_CURL_OPT_HEADER:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_HTTPPROXYTUNNEL) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_HTTP_CODE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_USE_GLOBAL_CACHE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_EFFECTIVE_URL:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DNS_CACHE_TIMEOUT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_RESPONSE_CODE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PORT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_TOTAL_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_POST) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_NAMELOOKUP_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_DIRLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_CONNECT_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_APPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_PRETRANSFER_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPAPPEND) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_SIZE_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPASCII) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_SIZE_DOWNLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTPLISTONLY) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_SPEED_DOWNLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_USE_EPSV) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_SPEED_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_LIMIT) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_CONTENT_LENGTH_DOWNLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_LOW_SPEED_TIME) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_CONTENT_LENGTH_UPLOAD:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXREDIRS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_STARTTRANSFER_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NEW_DIRECTORY_PERMS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_CONTENT_TYPE:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_NEW_FILE_PERMS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_REDIRECT_TIME:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_REDIRECT_COUNT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_REDIR_PROTOCOLS) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_PRIMARY_IP:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_SSH_AUTH_TYPES) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_LOCAL_IP:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_FTP_FILEMETHOD) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_LOCAL_PORT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_IPRESOLVE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_REMOTE_IP:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	case CURLOPT_SSLKEYPASSWD:
#endif
#if defined(HAVE_CURLOPT_MAXFILESIZE) && defined(PHP_SIGCHILD)
	/* For HTTP status code parasing */
	case CURLOPT_CURLINFO_REMOTE_PORT:
#endif
#ifdef HAVE_CURLINFO_CONTENT_TYPE
	default:
		return "Unknown";
#endif
}