#include <stdio.h>
#include <string.h>
#include "utils.h"

int parseURL(const char *url, URL *parsedURL) {

    // Check the FTP prefix
    if (strncmp(url, "ftp://", 6) != 0) {
        return -1;
    }

    // Skip the FTP prefix
    url += 6;

    // Find the beginning of the file path
    const char *slash = strchr(url, '/');

    if (slash == NULL || *(slash + 1) == '\0') {
        return -1;
    }

    // Check for user credentials
    const char *at = strchr(url, '@');

    if (at != NULL && at < slash) {

        const char *colon = strchr(url, ':');

        if (colon == NULL || colon >= at || colon == url) {
            return -1;
        }

        // Extract username and password
        if (colon - url >= MAX_LENGTH ||
            at - colon - 1 >= MAX_LENGTH) {
            return -1;
        }

        strncpy(parsedURL->user, url, colon - url);
        parsedURL->user[colon - url] = '\0';

        strncpy(parsedURL->password, colon + 1, at - colon - 1);
        parsedURL->password[at - colon - 1] = '\0';

        url = at + 1;

    } else {

        // Use anonymous login
        strcpy(parsedURL->user, "anonymous");
        strcpy(parsedURL->password, "anonymous");
    }

    // Extract the hostname
    if (slash == url || slash - url >= MAX_LENGTH) {
        return -1;
    }

    strncpy(parsedURL->host, url, slash - url);
    parsedURL->host[slash - url] = '\0';

    // Extract the file path
    if (strlen(slash + 1) >= MAX_LENGTH) {
        return -1;
    }

    strcpy(parsedURL->path, slash + 1);

    // Extract the filename
    const char *lastSlash = strrchr(parsedURL->path, '/');

    if (lastSlash != NULL) {
        strcpy(parsedURL->filename, lastSlash + 1);
    } else {
        strcpy(parsedURL->filename, parsedURL->path);
    }

    if (strlen(parsedURL->filename) == 0) {
        return -1;
    }

    return 0;
}