#include <stdio.h>
#include <unistd.h>
#include "utils.h"
#include "getip.h"
#include "clientTCP.h"
#include "ftp.h"

int main(int argc, char *argv[]) {

    // Check the number of arguments
    if (argc != 2) {
        printf("Usage: %s <ftp-url>\n", argv[0]);
        return 1;
    }

    URL url;

    // Parse the FTP URL
    if (parseURL(argv[1], &url) != 0) {
        printf("Invalid FTP URL\n");
        return 1;
    }

    // Display the URL information
    printf("User: %s\n", url.user);
    printf("Host: %s\n", url.host);
    printf("Path: %s\n", url.path);
    printf("Filename: %s\n", url.filename);

    char ip[16];

    // Get the server IP address
    if (getIP(url.host, ip) != 0) {
        printf("Failed to resolve hostname\n");
        return 1;
    }

    printf("IP Address: %s\n", ip);

    // Establish the FTP control connection
    int controlSocket = connectTCP(ip, 21);

    if (controlSocket < 0) {
        printf("Failed to connect to the FTP server\n");
        return 1;
    }

    printf("Control connection established\n");

    char response[RESPONSE_SIZE];

    // Read the server welcome message
    if (readResponse(controlSocket, response) != 220) {
        printf("Invalid FTP welcome response\n");
        close(controlSocket);
        return 1;
    }

    // Send a test command
    if (sendCommand(controlSocket, "NOOP") != 0) {
        printf("Failed to send command\n");
        close(controlSocket);
        return 1;
    }

    // Read the command response
    if (readResponse(controlSocket, response) == -1) {
        printf("Failed to read response\n");
        close(controlSocket);
        return 1;
    }

    // Close the socket
    close(controlSocket);

    return 0;
}