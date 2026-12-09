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

    // Authenticate on the FTP server
    if (loginFTP(controlSocket, url.user, url.password) != 0) {
        printf("FTP authentication failed\n");
        close(controlSocket);
        return 1;
    }

    printf("FTP authentication successful\n");

    // Set the binary transfer mode
    if (setBinaryMode(controlSocket) != 0) {
        printf("Failed to set binary mode\n");
        close(controlSocket);
        return 1;
    }

    char dataIP[16];
    int dataPort;

    // Enter passive mode
    if (enterPassiveMode(controlSocket, dataIP, &dataPort) != 0) {
        printf("Failed to enter passive mode\n");
        close(controlSocket);
        return 1;
    }

    printf("Data connection address: %s:%d\n", dataIP, dataPort);

    // Establish the FTP data connection
    int dataSocket = connectTCP(dataIP, dataPort);

    if (dataSocket < 0) {
        printf("Failed to open the data connection\n");
        close(controlSocket);
        return 1;
    }

    printf("Data connection established\n");

    // Request the file
    if (requestFile(controlSocket, url.path) != 0) {
        printf("File request failed\n");
        close(dataSocket);
        close(controlSocket);
        return 1;
    }

    long bytes;

    // Receive and save the file
    if (receiveFile(dataSocket, url.filename, &bytes) != 0) {
        printf("File reception failed\n");
        close(dataSocket);
        close(controlSocket);
        return 1;
    }

    // Close the data connection
    close(dataSocket);

    // Check the transfer confirmation
    if (confirmTransfer(controlSocket) != 0) {
        printf("File transfer was not confirmed by the server\n");
        close(controlSocket);
        return 1;
    }

    printf("File '%s' downloaded successfully (%ld bytes)\n",
           url.filename, bytes);

    // End the FTP session
    if (quitFTP(controlSocket) != 0) {
        printf("Failed to end the FTP session\n");
        close(controlSocket);
        return 1;
    }

    // Close the socket
    close(controlSocket);

    return 0;
}