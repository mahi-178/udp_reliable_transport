/*=====================================
Assignment 3 Submission
Name: Bhukya Mahesh
Roll number: 22CS10017
pcapfile googledrivelink : https://drive.google.com/file/d/1nh1gU5OlkUZ1zZfS6Qzg_9gdebCHjEbz/view?usp=sharing
=====================================*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define CHUNK_SIZE 100
#define PORT 20000

// Function to encrypt a character using the substitution cipher
char encrypt_char(char c, const char* key) {
    if ((c >= 'A' && c <= 'Z')) {
        return key[c - 'A'];
    } else if (c >= 'a' && c <= 'z') {
        return key[c - 'a'] + ('a' - 'A');
    }
    return c;
}

int main() {
    int sockfd, newsockfd;
    struct sockaddr_in serv_addr, cli_addr;
    socklen_t clilen;
    char buffer[CHUNK_SIZE];
    char key[27];
    FILE *temp_file, *enc_file;
    char temp_filename[100];
    char enc_filename[100];
    
    // Create socket
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Cannot create socket");
        exit(0);
    }
    
    // Initialize server address structure
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(PORT);
    
    // Bind socket
    if (bind(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Unable to bind local address");
        exit(0);
    }
    
    // Listen for connections
    listen(sockfd, 5);
    printf("Server is listening on port %d...\n", PORT);
    
    while(1) {
        clilen = sizeof(cli_addr);
        newsockfd = accept(sockfd, (struct sockaddr*)&cli_addr, &clilen);
        
        if (newsockfd < 0) {
            perror("Accept error");
            continue;
        }
        
        // Create temp filename using client IP and port
        sprintf(temp_filename, "%s.%d.txt", inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port));
        
        // Receive key
        memset(key, 0, sizeof(key));
        if (recv(newsockfd, key, 26, 0) <= 0) {
            close(newsockfd);
            continue;
        }
        
        // Open temporary file for writing received data
        temp_file = fopen(temp_filename, "w");
        if (!temp_file) {
            close(newsockfd);
            continue;
        }
        
        // Receive file contents in chunks
        while (1) {
            memset(buffer, 0, CHUNK_SIZE);
            int bytes_received = recv(newsockfd, buffer, CHUNK_SIZE - 1, 0);
            if (bytes_received <= 0) break;
            
            fputs(buffer, temp_file);
            
            // Check if this is the end of file
            if (bytes_received < CHUNK_SIZE - 1) break;
        }
        fclose(temp_file);
        
        // Create encrypted filename
        sprintf(enc_filename, "%s.enc", temp_filename);
        
        // Open files for encryption
        temp_file = fopen(temp_filename, "r");
        enc_file = fopen(enc_filename, "w");
        
        if (!temp_file || !enc_file) {
            close(newsockfd);
            if (temp_file) fclose(temp_file);
            if (enc_file) fclose(enc_file);
            continue;
        }
        
        // Encrypt file contents
        int c;
        while ((c = fgetc(temp_file)) != EOF) {
            fputc(encrypt_char(c, key), enc_file);
        }
        
        fclose(temp_file);
        fclose(enc_file);
        
        // Send encrypted file back to client
        enc_file = fopen(enc_filename, "r");
        if (!enc_file) {
            close(newsockfd);
            continue;
        }
        
        while (1) {
            memset(buffer, 0, CHUNK_SIZE);
            size_t bytes_read = fread(buffer, 1, CHUNK_SIZE - 1, enc_file);
            if (bytes_read <= 0) break;
            
            send(newsockfd, buffer, bytes_read, 0);
            
            if (bytes_read < CHUNK_SIZE - 1) break;
        }
        
        fclose(enc_file);
        close(newsockfd);
    }
    
    close(sockfd);
    return 0;
}