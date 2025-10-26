#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 4096

void send_file(SOCKET client, const char* filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        char response[] = "HTTP/1.1 404 Not Found\r\n\r\n<h1>File Not Found</h1>";
        send(client, response, strlen(response), 0);
        return;
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *content = malloc(size + 1);
    fread(content, 1, size, file);
    content[size] = '\0';
    fclose(file);
    
    char header[256];
    const char* content_type = "text/html";
    if (strstr(filename, ".css")) content_type = "text/css";
    if (strstr(filename, ".js")) content_type = "application/javascript";
    
    sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n\r\n", content_type, size);
    
    send(client, header, strlen(header), 0);
    send(client, content, size, 0);
    
    free(content);
}

int main() {
    WSADATA wsaData;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    
    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed\n");
        return 1;
    }
    
    // Create socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        printf("Socket creation failed\n");
        WSACleanup();
        return 1;
    }
    
    // Setup server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    // Bind socket
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Bind failed\n");
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }
    
    // Listen for connections
    if (listen(server_socket, 5) == SOCKET_ERROR) {
        printf("Listen failed\n");
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }
    
    printf("VLSM Calculator Server running on http://localhost:%d\n", PORT);
    printf("Open your browser and navigate to the above URL\n");
    
    while (1) {
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        if (client_socket == INVALID_SOCKET) {
            printf("Accept failed\n");
            continue;
        }
        
        // Receive request
        int bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            
            // Parse HTTP request
            char method[16], path[256], version[16];
            sscanf(buffer, "%s %s %s", method, path, version);
            
            printf("Request: %s %s\n", method, path);
            
            // Route requests
            if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
                send_file(client_socket, "index.html");
            } else {
                char response[] = "HTTP/1.1 404 Not Found\r\n\r\n<h1>404 - Page Not Found</h1>";
                send(client_socket, response, strlen(response), 0);
            }
        }
        
        closesocket(client_socket);
    }
    
    closesocket(server_socket);
    WSACleanup();
    return 0;
}