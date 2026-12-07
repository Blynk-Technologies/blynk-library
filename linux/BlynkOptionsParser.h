
#include <getopt.h>
#include <Blynk/BlynkDebug.h>

#ifdef BLYNK_USE_SSL
  #define BLYNK_OPT_DEFAULT_PORT BLYNK_DEFAULT_PORT_SSL
#else
  #define BLYNK_OPT_DEFAULT_PORT BLYNK_DEFAULT_PORT
#endif

static inline
void parse_options(int argc, char* argv[],
                   const char*& auth,
                   const char*& serv,
                   uint16_t&    port,
                   const char*& cafile)
{
    static struct option long_options[] = {
        {"token",   required_argument,   0, 't'},
        {"server",  required_argument,   0, 's'},
        {"port",    required_argument,   0, 'p'},
#ifdef BLYNK_USE_SSL
        {"cafile",  required_argument,   0, 'c'},
#endif
        {0, 0, 0, 0}
    };

    // Set default values
    auth = NULL;
    serv = BLYNK_DEFAULT_DOMAIN;
    port = BLYNK_OPT_DEFAULT_PORT;
    cafile = NULL;

    const char* usage =
        "Usage: blynk [options]\n"
        "\n"
        "Options:\n"
        "  -t auth, --token=auth    Your auth token\n"
        "  -s addr, --server=addr   Server name (default: " BLYNK_DEFAULT_DOMAIN ")\n"
        "  -p num,  --port=num      Server port (default: " BLYNK_TOSTRING(BLYNK_OPT_DEFAULT_PORT) ")\n"
#ifdef BLYNK_USE_SSL
        "  -c file, --cafile=file   Trusted root CAs, PEM (default: built-in)\n"
#endif
        "\n";

#ifdef BLYNK_USE_SSL
    const char* optstring = "t:s:p:c:";
#else
    const char* optstring = "t:s:p:";
#endif

    int rez;
    while (-1 != (rez = getopt_long(argc, argv, optstring, long_options, NULL))) {
        switch (rez) {
        case 't': auth = optarg; break;
        case 's': serv = optarg; break;
        case 'p': port = atoi(optarg); break;
        case 'c': cafile = optarg; break;
        default : fputs(usage, stdout); exit(1);
        };
    };

    // Check mandatory options
    if (!auth) {
        fputs(usage, stdout);
        exit(1);
    }
}

// Compatibility: without the CA file option
static inline
void parse_options(int argc, char* argv[],
                   const char*& auth,
                   const char*& serv,
                   uint16_t&    port)
{
    const char* cafile;
    parse_options(argc, argv, auth, serv, port, cafile);
}
