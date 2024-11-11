#define CCP_HDRLEN	4
#define CCP_OPT_MINLEN 5
#define CCP_OPT_LENGTH(dp) ((dp)[2] + ((dp)[3] << 8))
#define CCP_CODE(dp)      ((dp)[0])
#define CCP_FLAGS(dp)     ((dp)[1])
#define CCP_MAX_PACKET	576
#define DEFLATE_METHOD	8
#define DEFLATE_FCHECK  32
