#ifndef UTILS_H
#define UTILS_H

#define MAX_LENGTH 1024

// Structure to store the FTP URL information
typedef struct {
    char user[MAX_LENGTH];
    char password[MAX_LENGTH];
    char host[MAX_LENGTH];
    char path[MAX_LENGTH];
    char filename[MAX_LENGTH];
} URL;

// Parses the FTP URL
int parseURL(const char *url, URL *parsedURL);

#endif