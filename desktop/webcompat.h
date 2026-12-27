/* VADER desktop (0.11.1): what src/web.c's POSIX network calls are on Windows (mingw-w64), so the phone's screen server is the
 * same file as on the Force. Included by web.c only, before anything else of the system. */
#pragma once
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

#define SOCK_NONBLOCK 0x10000
#define MSG_NOSIGNAL 0
#define MSG_DONTWAIT 0x20000          /* every socket here is non-blocking anyway */
#define WEB_REUSE SO_EXCLUSIVEADDRUSE /* on Windows SO_REUSEADDR would let two programs share one port */

static int wc_err(void) {
    int e = WSAGetLastError();
    errno = e == WSAEWOULDBLOCK ? EAGAIN : e == WSAEINTR ? EINTR : EIO;
    return -1;
}
static void wc_nonblock(SOCKET s) { u_long m = 1; ioctlsocket(s, FIONBIO, &m); }
static int wc_socket(int af, int type, int proto) {
    static volatile LONG up = 0;
    if (!InterlockedExchange(&up, 1)) { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); }
    SOCKET s = socket(af, type & 0xffff, proto);
    if (s == INVALID_SOCKET) return wc_err();
    if (type & SOCK_NONBLOCK) wc_nonblock(s);
    return (int)s;
}
static int wc_accept(int ls, void *a, void *l, int fl) {
    (void)a; (void)l; (void)fl;
    SOCKET s = accept((SOCKET)ls, NULL, NULL);
    if (s == INVALID_SOCKET) return wc_err();
    wc_nonblock(s);
    return (int)s;
}
static ssize_t wc_send(int s, const void *p, size_t n, int fl) { int r = send((SOCKET)s, (const char *)p, (int)n, fl & 0xffff); return r < 0 ? wc_err() : r; }
static ssize_t wc_recv(int s, void *p, size_t n, int fl) { int r = recv((SOCKET)s, (char *)p, (int)n, fl & 0xffff); return r < 0 ? wc_err() : r; }
static ssize_t wc_sendto(int s, const void *p, size_t n, int fl, const struct sockaddr *a, int al) { int r = sendto((SOCKET)s, (const char *)p, (int)n, fl & 0xffff, a, al); return r < 0 ? wc_err() : r; }
static ssize_t wc_recvfrom(int s, void *p, size_t n, int fl, struct sockaddr *a, int *al) { int r = recvfrom((SOCKET)s, (char *)p, (int)n, fl & 0xffff, a, al); return r < 0 ? wc_err() : r; }
static int wc_setsockopt(int s, int lv, int o, const void *v, int l) { return setsockopt((SOCKET)s, lv, o, (const char *)v, l); }
static int wc_close(int s) { return closesocket((SOCKET)s); }
static int wc_poll(struct pollfd *p, unsigned long n, int ms) { return WSAPoll(p, n, ms); }
typedef unsigned long nfds_t;
static char *wc_strcasestr(const char *h, const char *n) {
    size_t l = strlen(n);
    for (; *h; h++) if (!_strnicmp(h, n, l)) return (char *)h;
    return NULL;
}
/* the computer's address on the network: of an adapter that is up and has a gateway (a cable or Wi-Fi, not a virtual one) first */
static int my_address(char *out, int len) {
    ULONG sz = 32 * 1024;
    IP_ADAPTER_ADDRESSES *a = NULL;
    for (int k = 0; k < 3; k++) {
        a = (IP_ADAPTER_ADDRESSES *)malloc(sz);
        if (!a) return 0;
        ULONG r = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, NULL, a, &sz);
        if (r == NO_ERROR) break;
        free(a);
        a = NULL;
        if (r != ERROR_BUFFER_OVERFLOW) return 0;
    }
    if (!a) return 0;
    int found = 0;
    for (int pass = 0; pass < 2 && !found; pass++)
        for (IP_ADAPTER_ADDRESSES *i = a; i && !found; i = i->Next) {
            if (i->OperStatus != IfOperStatusUp || i->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
            if (pass == 0 && (!i->FirstGatewayAddress || (i->IfType != IF_TYPE_ETHERNET_CSMACD && i->IfType != IF_TYPE_IEEE80211))) continue;
            for (IP_ADAPTER_UNICAST_ADDRESS *u = i->FirstUnicastAddress; u && !found; u = u->Next) {
                if (u->Address.lpSockaddr->sa_family != AF_INET) continue;
                const unsigned char *b = (const unsigned char *)&((struct sockaddr_in *)u->Address.lpSockaddr)->sin_addr;
                if (b[0] == 169 && b[1] == 254) continue;   /* no network gave it one */
                snprintf(out, (size_t)len, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
                found = 1;
            }
        }
    free(a);
    return found;
}

#define socket wc_socket
#define accept4 wc_accept
#define send wc_send
#define recv wc_recv
#define sendto wc_sendto
#define recvfrom wc_recvfrom
#define setsockopt wc_setsockopt
#define close wc_close
#define poll wc_poll
#define strcasestr wc_strcasestr
#endif
