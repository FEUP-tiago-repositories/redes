#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ftp.h"

int readResponse(int sockfd, char *response) {
    char c;
    int pos = 0;
    int lineStart = 0;
    int code = -1;

    // Read the response byte by byte
    while (pos < RESPONSE_SIZE - 1) {

        if (read(sockfd, &c, 1) <= 0) {
            return -1;
        }

        response[pos++] = c;

        // Check if a line has ended
        if (c == '\n') {
            response[pos] = '\0';

            char *line = response + lineStart;

            // Get the response code
            if (code == -1) {
                code = atoi(line);
            }

            // Check if this is the last line
            if (pos - lineStart >= 5 &&
                atoi(line) == code && line[3] == ' ') {
                printf("%s", response);
                return code;
            }

            lineStart = pos;
        }
    }

    return -1;
}

int sendCommand(int sockfd, const char *command) {
    char buffer[RESPONSE_SIZE];

    // Add CRLF to the command
    int length = snprintf(buffer, sizeof(buffer), "%s\r\n", command);

    if (length < 0 || length >= RESPONSE_SIZE) {
        return -1;
    }

    // Send the complete command
    int sent = 0;

    while (sent < length) {
        int bytes = write(sockfd, buffer + sent, length - sent);

        if (bytes <= 0) {
            return -1;
        }

        sent += bytes;
    }

    return 0;
}

int loginFTP(int sockfd, const char *user, const char *password) {
    char command[RESPONSE_SIZE];
    char response[RESPONSE_SIZE];
    int code;

    // Send the username
    snprintf(command, sizeof(command), "USER %s", user);

    if (sendCommand(sockfd, command) != 0) {
        return -1;
    }

    code = readResponse(sockfd, response);

    // Check if login is already successful
    if (code == 230) {
        return 0;
    }

    // Check if a password is required
    if (code != 331) {
        return -1;
    }

    // Send the password
    snprintf(command, sizeof(command), "PASS %s", password);

    if (sendCommand(sockfd, command) != 0) {
        return -1;
    }

    // Check if login was successful
    if (readResponse(sockfd, response) != 230) {
        return -1;
    }

    return 0;
}