#include <stdio.h>
#include <string.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "getip.h"

int getIP(const char *host, char *ip) {
    struct hostent *h;

    // Get the host information
    if ((h = gethostbyname(host)) == NULL) {
        herror("gethostbyname()");
        return -1;
    }

    // Convert the IP address to a string
    strcpy(ip, inet_ntoa(*((struct in_addr *) h->h_addr)));

    return 0;
}