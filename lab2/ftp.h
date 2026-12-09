#ifndef FTP_H
#define FTP_H

#define RESPONSE_SIZE 4096

// Reads a response from the FTP server
int readResponse(int sockfd, char *response);

// Sends a command to the FTP server
int sendCommand(int sockfd, const char *command);

// Authenticates the user on the FTP server
int loginFTP(int sockfd, const char *user, const char *password);

#endif