#ifndef FTP_H
#define FTP_H

#define RESPONSE_SIZE 4096

// Reads a response from the FTP server
int readResponse(int sockfd, char *response);

// Sends a command to the FTP server
int sendCommand(int sockfd, const char *command);

// Authenticates the user on the FTP server
int loginFTP(int sockfd, const char *user, const char *password);

// Sets the transfer type to binary (TYPE I)
int setBinaryMode(int sockfd);

// Enters passive mode and gets the data connection IP and port
int enterPassiveMode(int sockfd, char *ip, int *port);

// Requests a file from the FTP server (RETR)
int requestFile(int sockfd, const char *path);

// Receives a file from the data connection and saves it locally
int receiveFile(int datafd, const char *filename, long *bytes);

// Checks that the file transfer was completed
int confirmTransfer(int sockfd);

// Ends the FTP session (QUIT)
int quitFTP(int sockfd);

#endif