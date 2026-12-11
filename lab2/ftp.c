#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "ftp.h"

int readResponse(int sockfd, char *response) {
    char c;
    int pos = 0;
    int lineStart = 0;
    int code = -1;

    // Read the response byte by byte
    while (pos < RESPONSE_SIZE - 1) {

        ssize_t bytes = read(sockfd, &c, 1);

        if (bytes < 0) {
            if (errno == EINTR) {
                continue;
            }

            perror("read()");
            return -1;
        }

        if (bytes == 0) {
            fprintf(stderr, "Server closed the connection\n");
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

    fprintf(stderr, "FTP response exceeds buffer size\n");

    return -1;
}

int sendCommand(int sockfd, const char *command) {
    char buffer[RESPONSE_SIZE];

    // Add CRLF to the command
    int length = snprintf(buffer, sizeof(buffer), "%s\r\n", command);

    if (length < 0 || length >= RESPONSE_SIZE) {
        fprintf(stderr, "Invalid FTP command length\n");
        return -1;
    }

    // Send the complete command
    int sent = 0;

    while (sent < length) {
        ssize_t bytes = write(sockfd, buffer + sent, length - sent);

        if (bytes < 0) {
            if (errno == EINTR) {
                continue;
            }

            perror("write()");
            return -1;
        }

        if (bytes == 0) {
            fprintf(stderr, "No bytes sent\n");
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
        fprintf(stderr, "Failed to send USER command\n");
        return -1;
    }

    code = readResponse(sockfd, response);

    // Check if login is already successful
    if (code == 230) {
        return 0;
    }

    // Check if a password is required
    if (code != 331) {
        fprintf(stderr, "Unexpected USER reply code: %d\n", code);
        return -1;
    }

    // Send the password
    snprintf(command, sizeof(command), "PASS %s", password);

    if (sendCommand(sockfd, command) != 0) {
        fprintf(stderr, "Failed to send PASS command\n");
        return -1;
    }

    // Check if login was successful
    code = readResponse(sockfd, response);

    if (code != 230) {
        printf("PASS reply code: %d\n", code);
        return -1;
    }

    return 0;
}

int setBinaryMode(int sockfd) {
    char response[RESPONSE_SIZE];

    // Send the binary type command
    if (sendCommand(sockfd, "TYPE I") != 0) {
        return -1;
    }

    // Check if the type was accepted
    if (readResponse(sockfd, response) != 200) {
        return -1;
    }

    return 0;
}

int enterPassiveMode(int sockfd, char *ip, int *port) {
    char response[RESPONSE_SIZE];
    int h1, h2, h3, h4, p1, p2;

    // Send the passive mode command
    if (sendCommand(sockfd, "PASV") != 0) {
        return -1;
    }

    if (readResponse(sockfd, response) != 227) {
        return -1;
    }

    // Find the beginning of the address
    char *start = strchr(response, '(');

    if (start == NULL) {
        return -1;
    }

    // Parse the six numbers
    if (sscanf(start, "(%d,%d,%d,%d,%d,%d)",
               &h1, &h2, &h3, &h4, &p1, &p2) != 6) {
        return -1;
    }

    // Check the values
    if (h1 < 0 || h1 > 255 || h2 < 0 || h2 > 255 ||
        h3 < 0 || h3 > 255 || h4 < 0 || h4 > 255 ||
        p1 < 0 || p1 > 255 || p2 < 0 || p2 > 255) {
        return -1;
    }

    // Build the IP address and port
    snprintf(ip, 16, "%d.%d.%d.%d", h1, h2, h3, h4);
    *port = p1 * 256 + p2;

    return 0;
}

int requestFile(int sockfd, const char *path) {
    char command[RESPONSE_SIZE];
    char response[RESPONSE_SIZE];

    // Send the retrieve command
    if (snprintf(command, sizeof(command), "RETR %s", path) >= RESPONSE_SIZE) {
        return -1;
    }

    if (sendCommand(sockfd, command) != 0) {
        return -1;
    }

    // Check if the transfer is starting
    int code = readResponse(sockfd, response);

    if (code != 150 && code != 125) {
        return -1;
    }

    return 0;
}

int receiveFile(int datafd, const char *filename, long *bytes) {
    char buffer[4096];
    ssize_t received;

    *bytes = 0;

    // Open the local file in binary mode
    FILE *file = fopen(filename, "wb");

    if (file == NULL) {
        perror("fopen()");
        return -1;
    }

    // Read until the server closes the connection
    while ((received = read(datafd, buffer, sizeof(buffer))) > 0) {

        if (fwrite(buffer, 1, received, file) != (size_t) received) {
            perror("fwrite()");
            fclose(file);
            return -1;
        }

        *bytes += received;
    }

    if (received < 0) {
        perror("read()");
        fclose(file);
        return -1;
    }

    // Close the local file
    if (fclose(file) != 0) {
        perror("fclose()");
        return -1;
    }

    return 0;
}

int confirmTransfer(int sockfd) {
    char response[RESPONSE_SIZE];

    // Check if the transfer was completed
    if (readResponse(sockfd, response) != 226) {
        return -1;
    }

    return 0;
}

int quitFTP(int sockfd) {
    char response[RESPONSE_SIZE];

    // Send the quit command
    if (sendCommand(sockfd, "QUIT") != 0) {
        return -1;
    }

    // Check if the session was closed
    if (readResponse(sockfd, response) != 221) {
        return -1;
    }

    return 0;
}
