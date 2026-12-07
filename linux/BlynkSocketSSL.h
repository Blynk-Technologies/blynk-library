/**
 * @file       BlynkSocketSSL.h
 * @author     Volodymyr Shymanskyy
 * @license    This project is released under the MIT License (MIT)
 * @copyright  Copyright (c) 2026 Volodymyr Shymanskyy
 * @date       Dec 2026
 * @brief      TLS transport for Linux, based on OpenSSL (1.1.1 or newer)
 *
 * Link with: -lssl -lcrypto
 *
 * The server certificate and host name are verified against the root CAs
 * in certs/certs_pem.h, or against the ones set with setRootCA / setRootCAFile.
 *
 * TLS 1.3 is preferred; TLS 1.2 is accepted unless BLYNK_TLS_MIN_VERSION
 * is set to TLS1_3_VERSION.
 *
 * On reconnect, the last session ticket from the server is offered, so the
 * handshake is shorter. begin() (which a server redirect also calls) drops it,
 * so the first connection to a server is always a full handshake.
 *
 * Note: SIGPIPE is ignored once a secure connection is made, as OpenSSL
 * writes to the socket in a way that would raise it on a closed connection.
 */

#ifndef BlynkSocketSSL_h
#define BlynkSocketSSL_h

#include <BlynkSocket.h>
#include <signal.h>
#include <sys/time.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/x509v3.h>

#if OPENSSL_VERSION_NUMBER < 0x10101000L
  #error "Blynk TLS transport requires OpenSSL 1.1.1 or newer"
#endif

#ifndef BLYNK_TLS_MIN_VERSION
#define BLYNK_TLS_MIN_VERSION TLS1_2_VERSION
#endif

static const char BLYNK_DEFAULT_ROOT_CA[] =
#include <certs/certs_pem.h>

class BlynkTransportSocketSSL
    : public BlynkTransportSocket
{
    typedef BlynkTransportSocket Base;
public:
    BlynkTransportSocketSSL()
        : Base()
        , ctx(NULL), ssl(NULL), session(NULL), fatal(false)
        , caCert(BLYNK_DEFAULT_ROOT_CA), caFile(NULL)
    {}

    ~BlynkTransportSocketSSL() {
        disconnect();
        resetContext();
    }

    // Called on start and on a server redirect: a new server, so no resumption
    void begin(const char* h, uint16_t p) {
        dropSession();
        Base::begin(h, p);
    }

    BlynkTransportSocketSSL(const BlynkTransportSocketSSL&) = delete;
    BlynkTransportSocketSSL& operator=(const BlynkTransportSocketSSL&) = delete;

    // Trust the root CAs in a PEM string (one or more certificates)
    void setRootCA(const char* pem) {
        caCert = pem;
        caFile = NULL;
        resetContext();
    }

    // Trust the root CAs in a PEM file, e.g. /etc/ssl/certs/ca-certificates.crt
    void setRootCAFile(const char* path) {
        caCert = NULL;
        caFile = path;
        resetContext();
    }

    bool connect()
    {
        disconnect();

        if (!ctx && !createContext()) {
            return false;
        }

        if (!Base::connect()) {
            return false;
        }

        // OpenSSL writes with write(), which raises SIGPIPE on a closed socket
        signal(SIGPIPE, SIG_IGN);

        ssl = SSL_new(ctx);
        if (!ssl) {
            logError("TLS init failed");
            disconnect();
            return false;
        }
        SSL_set_fd(ssl, sockfd);
        SSL_set_app_data(ssl, this); // for onNewSession

        // Resume the previous session with this server, if any
        const bool resuming = session && SSL_SESSION_is_resumable(session) &&
                              SSL_set_session(ssl, session) == 1;

        // Check that the certificate was issued for this server
        if (isIpAddress(domain)) {
            X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(ssl), domain);
        } else {
            SSL_set_tlsext_host_name(ssl, domain);  // SNI
            SSL_set_hostflags(ssl, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
            SSL_set1_host(ssl, domain);
        }

        // The socket has a 1 ms receive timeout for polling: allow more for the handshake
        setTimeouts(BLYNK_TIMEOUT_MS, BLYNK_TIMEOUT_MS);
        ERR_clear_error();
        const int r = SSL_connect(ssl);
        setTimeouts(1, 0);

        if (r != 1) {
            const long vr = SSL_get_verify_result(ssl);
            if (vr != X509_V_OK) {
                BLYNK_LOG2(BLYNK_F("Certificate check failed: "), X509_verify_cert_error_string(vr));
            } else {
                logError("Secure connection failed");
            }
            fatal = true;
            disconnect();
            if (resuming) {
                dropSession(); // Next time, try a full handshake
            }
            return false;
        }

        BLYNK_LOG6(BLYNK_F("Secure connection: "), SSL_get_version(ssl), ' ', SSL_get_cipher(ssl),
                   ' ', SSL_session_reused(ssl) ? "(resumed)" : "(full handshake)");
        return true;
    }

    void disconnect()
    {
        if (ssl) {
            // Send close_notify, but not on a broken connection
            if (!fatal && Base::connected()) {
                SSL_shutdown(ssl);
            }
            SSL_free(ssl);
            ssl = NULL;
        }
        fatal = false;
        Base::disconnect();
    }

    bool connected() {
        return ssl && Base::connected();
    }

    // Reads exactly len bytes, waiting up to BLYNK_TIMEOUT_MS for the rest.
    // Returns fewer bytes on timeout, error or connection close.
    size_t read(void* buf, size_t len) {
        size_t rlen = 0;
        const millis_time_t started = BlynkMillis();
        while (rlen < len && connected()) {
            ERR_clear_error();
            const int r = SSL_read(ssl, (char*)buf + rlen, (int)(len - rlen));
            if (r > 0) {
                rlen += r;
            } else if (!canRetry(r)) {
                disconnect();
            } else if (BlynkMillis() - started >= BLYNK_TIMEOUT_MS) {
                break;
            }
        }
        return rlen;
    }

    size_t write(const void* buf, size_t len) {
        size_t wlen = 0;
        const millis_time_t started = BlynkMillis();
        while (wlen < len && connected()) {
            ERR_clear_error();
            const int w = SSL_write(ssl, (const char*)buf + wlen, (int)(len - wlen));
            if (w > 0) {
                wlen += w;
            } else if (!canRetry(w)) {
                disconnect();
            } else if (BlynkMillis() - started >= BLYNK_TIMEOUT_MS) {
                break;
            }
        }
        return wlen;
    }

    int available() {
        if (!connected()) {
            return 0;
        }

        // Data that is already decrypted
        int count = SSL_pending(ssl);
        if (count > 0) {
            return count;
        }

        // Raw bytes on the socket (also detects a closed connection)
        count = Base::available();
        if (!Base::connected()) {
            disconnect();
            return 0;
        }
        if (count <= 0) {
            return 0;
        }

        // The raw bytes may be a partial record, or no app data at all
        // (i.e. a TLS 1.3 session ticket): decrypt them to see
        char c;
        ERR_clear_error();
        const int r = SSL_peek(ssl, &c, 1);
        if (r > 0) {
            count = SSL_pending(ssl);
            return (count > 0) ? count : 1;
        }
        if (!canRetry(r)) {
            disconnect();
        }
        return 0;
    }

private:
    bool createContext() {
        ctx = SSL_CTX_new(TLS_client_method());
        if (!ctx) {
            logError("TLS init failed");
            return false;
        }
        // Highest version both sides support is used, so TLS 1.3 is preferred
        SSL_CTX_set_min_proto_version(ctx, BLYNK_TLS_MIN_VERSION);
        SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);

        // Keep session tickets for resumption. With TLS 1.3 they arrive
        // after the handshake, so they are collected by a callback
        SSL_CTX_set_session_cache_mode(ctx, SSL_SESS_CACHE_CLIENT | SSL_SESS_CACHE_NO_INTERNAL_STORE);
        SSL_CTX_sess_set_new_cb(ctx, onNewSession);

        bool ok;
        if (caFile) {
            ok = (1 == SSL_CTX_load_verify_locations(ctx, caFile, NULL));
        } else {
            ok = loadRootCA(caCert);
        }
        if (!ok) {
            logError("Cannot load root certificates");
            resetContext();
            return false;
        }
        return true;
    }

    bool loadRootCA(const char* pem) {
        if (!pem) {
            return false;
        }
        BIO* bio = BIO_new_mem_buf(pem, -1);
        if (!bio) {
            return false;
        }
        X509_STORE* store = SSL_CTX_get_cert_store(ctx);
        int qty = 0;
        X509* cert;
        while ((cert = PEM_read_bio_X509(bio, NULL, NULL, NULL)) != NULL) {
            if (X509_STORE_add_cert(store, cert)) {
                qty++;
            }
            X509_free(cert);
        }
        BIO_free(bio);
        ERR_clear_error(); // Reading past the last certificate leaves an error
        return qty > 0;
    }

    static int onNewSession(SSL* s, SSL_SESSION* sess) {
        BlynkTransportSocketSSL* self = (BlynkTransportSocketSSL*)SSL_get_app_data(s);
        if (!self) {
            return 0;
        }
        self->dropSession();
        self->session = sess;
        return 1; // Keep the reference
    }

    void dropSession() {
        if (session) {
            SSL_SESSION_free(session);
            session = NULL;
        }
    }

    void resetContext() {
        dropSession(); // Trusted CAs may have changed
        if (ctx) {
            SSL_CTX_free(ctx); // A live connection keeps its own reference
            ctx = NULL;
        }
    }

    // true if the call can be repeated (timeout), false if the connection is unusable
    bool canRetry(int ret) {
        switch (SSL_get_error(ssl, ret)) {
        case SSL_ERROR_WANT_READ:
        case SSL_ERROR_WANT_WRITE:
            return true;
        case SSL_ERROR_ZERO_RETURN:
            return false; // Closed by peer
        default:
            fatal = true; // SSL_shutdown must not be called after this
            //logError("TLS error");
            return false;
        }
    }

    void setTimeouts(unsigned long rcv_ms, unsigned long snd_ms) {
        struct timeval tv;
        tv.tv_sec  = rcv_ms / 1000;
        tv.tv_usec = (rcv_ms % 1000) * 1000;
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(tv));
        tv.tv_sec  = snd_ms / 1000;
        tv.tv_usec = (snd_ms % 1000) * 1000;
        setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(tv));
    }

    static bool isIpAddress(const char* host) {
        unsigned char addr[sizeof(struct in6_addr)];
        return inet_pton(AF_INET,  host, addr) == 1 ||
               inet_pton(AF_INET6, host, addr) == 1;
    }

    static void logError(const char* msg) {
        char err[256] = "";
        const unsigned long e = ERR_get_error();
        if (e) {
            ERR_error_string_n(e, err, sizeof(err));
        }
        BLYNK_LOG3(msg, BLYNK_F(": "), err);
        ERR_clear_error();
    }

    SSL_CTX*     ctx;
    SSL*         ssl;
    SSL_SESSION* session;
    bool         fatal;
    const char* caCert;
    const char* caFile;
};

class BlynkSocketSSL
    : public BlynkProtocol<BlynkTransportSocketSSL>
{
    typedef BlynkProtocol<BlynkTransportSocketSSL> Base;
public:
    BlynkSocketSSL(BlynkTransportSocketSSL& transp)
        : Base(transp)
    {}

    void begin(const char* auth,
               const char* domain = BLYNK_DEFAULT_DOMAIN,
               uint16_t    port   = BLYNK_DEFAULT_PORT_SSL)
    {
        Base::begin(auth);
        this->conn.begin(domain, port);
    }

};

#endif
