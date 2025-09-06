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

// Function to validate the encryption key
int validate_key(const char* key) {
    if (strlen(key) != 26) return 0;
    return 1;
}

int main() {
    int sockfd;
    struct sockaddr_in serv_addr;
    char buffer[CHUNK_SIZE];
    char filename[100];
    char key[27];
    FILE *file, *enc_file;
    char enc_filename[104];  // filename + ".enc" + null terminator
    char user_choice[10];
    
    // Create socket
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Unable to create socket");
        exit(0);
    }
    
    // Initialize server address structure
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_aton("127.0.0.1", &serv_addr.sin_addr);
    
    // Connect to server
    if (connect(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Unable to connect to server");
        exit(0);
    }
    
    while (1) {
        // Get filename from user
        while (1) {
            printf("Enter filename to encrypt: ");
            scanf("%s", filename);
            file = fopen(filename, "r");
            if (file) break;
            printf("NOTFOUND %s\n", filename);
        }
        
        // Get encryption key from user
        while (1) {
            printf("Enter 26-character encryption key: ");
            scanf("%s", key);
            if (validate_key(key)) break;
            printf("Invalid key. Key must be exactly 26 characters.\n");
        }
        
        // Send key to server
        send(sockfd, key, 26, 0);
        
        // Send file contents to server
        while (1) {
            memset(buffer, 0, CHUNK_SIZE);
            size_t bytes_read = fread(buffer, 1, CHUNK_SIZE - 1, file);
            if (bytes_read <= 0) break;
            
            send(sockfd, buffer, bytes_read, 0);
            
            if (bytes_read < CHUNK_SIZE - 1) break;
        }
        
        fclose(file);
        
        // Create encrypted filename
        sprintf(enc_filename, "%s.enc", filename);
        
        // Receive encrypted file from server
        enc_file = fopen(enc_filename, "w");
        if (!enc_file) {
            perror("Unable to create encrypted file");
            break;
        }
        
        while (1) {
            memset(buffer, 0, CHUNK_SIZE);
            int bytes_received = recv(sockfd, buffer, CHUNK_SIZE - 1, 0);
            if (bytes_received <= 0) break;
            
            fwrite(buffer, 1, bytes_received, enc_file);
            
            if (bytes_received < CHUNK_SIZE - 1) break;
        }
        
        fclose(enc_file);
        
        printf("File encrypted successfully!\n");
        printf("Original file: %s\n", filename);
        printf("Encrypted file: %s\n", enc_filename);
        
        // Ask user if they want to encrypt another file
        printf("Do you want to encrypt another file? (Yes/No): ");
        scanf("%s", user_choice);
        
        if (strcasecmp(user_choice, "No") == 0) {
            printf("Closing connection. Goodbye!\n");
            close(sockfd);
            exit(0);
        }
    }
    
    close(sockfd);
    return 0;
}