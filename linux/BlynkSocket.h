/**
 * @file       BlynkSocket.h
 * @author     Volodymyr Shymanskyy
 * @license    This project is released under the MIT License (MIT)
 * @copyright  Copyright (c) 2015 Volodymyr Shymanskyy
 * @date       Mar 2015
 * @brief
 */

#ifndef BlynkSocket_h
#define BlynkSocket_h

#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>

#include <Blynk/BlynkProtocol.h>

class BlynkTransportSocket
{
public:
    BlynkTransportSocket()
        : sockfd(-1), domain(NULL), port(0)
    {}

    void begin(const char* h, uint16_t p) {
        this->domain = h;
        this->port = p;
    }

    bool connect()
    {
        BLYNK_LOG4(BLYNK_F("Connecting to "), domain, ':', port);

        struct addrinfo hints;
        struct addrinfo *res = NULL;  // will point to the results

        memset(&hints, 0, sizeof hints); // make sure the struct is empty
        hints.ai_family = AF_UNSPEC;     // don't care IPv4 or IPv6
        hints.ai_socktype = SOCK_STREAM; // TCP stream sockets

        // get ready to connect
        char port_str[8];
        snprintf(port_str, sizeof(port_str), "%u", port);
        if (0 != getaddrinfo(domain, port_str, &hints, &res) || res == NULL) {
            BLYNK_LOG1(BLYNK_F("Cannot get addr info"));
            return false;
        }

        // Try each address until one connects (i.e. IPv6 may be unreachable)
        for (struct addrinfo* ai = res; ai != NULL; ai = ai->ai_next) {
            sockfd = ::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
            if (sockfd < 0) {
                sockfd = -1;
                continue;
            }
            if (::connect(sockfd, ai->ai_addr, ai->ai_addrlen) == 0) {
                break;
            }
            disconnect(); // so connected() doesn't report the unconnected socket
        }
        freeaddrinfo(res);

        if (sockfd < 0) {
            BLYNK_LOG2(BLYNK_F("Can't connect to "), domain);
            return false;
        }

        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 1000;
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char *)&tv, sizeof(struct timeval));

        int one = 1;
        setsockopt(sockfd, SOL_TCP, TCP_NODELAY, &one, sizeof(one));

        return true;
    }

    void disconnect()
    {
        if (sockfd != -1) {
            ::close(sockfd);
            sockfd = -1;
        }
    }

    // Reads exactly len bytes, waiting up to BLYNK_TIMEOUT_MS for the rest
    // (TCP may deliver a message in several parts).
    // Returns fewer bytes on timeout, error or connection close.
    size_t read(void* buf, size_t len) {
        size_t rlen = 0;
        const millis_time_t started = BlynkMillis();
        while (rlen < len && connected()) {
            const ssize_t r = ::recv(sockfd, (char*)buf + rlen, len - rlen, 0);
            if (r > 0) {
                rlen += r;
            } else if (r == 0) {
                disconnect(); // Closed by peer
            } else if (errno == EINTR) {
                continue;
            } else if (errno == ETIMEDOUT || errno == EWOULDBLOCK || errno == EAGAIN) {
                if (BlynkMillis() - started >= BLYNK_TIMEOUT_MS) {
                    break;
                }
            } else {
                //BLYNK_LOG4("Read error ", errno, ": ", strerror(errno));
                disconnect();
            }
        }
        return rlen;
    }

    size_t write(const void* buf, size_t len) {
        size_t wlen = 0;
        while (wlen < len && connected()) {
#ifdef MSG_NOSIGNAL
            // Don't let a closed peer kill the process with SIGPIPE
            const ssize_t w = ::send(sockfd, (const char*)buf + wlen, len - wlen, MSG_NOSIGNAL);
#else
            const ssize_t w = ::write(sockfd, (const char*)buf + wlen, len - wlen);
#endif
            if (w > 0) {
                wlen += w;
            } else if (w < 0 && errno == EINTR) {
                continue;
            } else {
                break;
            }
        }
        return wlen;
    }

    bool connected() {
      return sockfd >= 0;
    }

    int available() {
        if (!connected()) {
            return 0;
        }

        int count = 0;
        if (0 != ioctl(sockfd, FIONREAD, &count)) {
            disconnect();
            return 0;
        }
        if (count > 0) {
            return count;
        }

        // Nothing to read: check if the peer has closed the connection
        char c;
        const ssize_t r = ::recv(sockfd, &c, 1, MSG_PEEK | MSG_DONTWAIT);
        if (r > 0) {
            return 1; // Data has just arrived
        } else if (r == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
            disconnect();
            return 0;
        }

        usleep(10000); // not to stall CPU with 100% load
        return 0;
    }

protected:
    int         sockfd;
    const char* domain;
    uint16_t    port;
};

class BlynkSocket
    : public BlynkProtocol<BlynkTransportSocket>
{
    typedef BlynkProtocol<BlynkTransportSocket> Base;
public:
    BlynkSocket(BlynkTransportSocket& transp)
        : Base(transp)
    {}

    void begin(const char* auth,
               const char* domain = BLYNK_DEFAULT_DOMAIN,
               uint16_t    port   = BLYNK_DEFAULT_PORT)
    {
        Base::begin(auth);
        this->conn.begin(domain, port);
    }

};

#endif
