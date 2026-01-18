#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <time.h>

#include <wolfssl/options.h>
#include <wolfssl/ssl.h>

#define SERVER_PORT 8443
#define BUFFER_SIZE 4096
#define CERT_DIR "/certs"

volatile sig_atomic_t keep_running = 1;

void handle_signal(int sig) {
    keep_running = 0;
}

void get_timestamp(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    strftime(buffer, size, "%Y-%m-%dT%H:%M:%S", t);
}

const char* get_response_body(const char* path) {
    if (strcmp(path, "/") == 0) {
        return "{\n"
               "  \"message\": \"WolfSSL Server POC\",\n"
               "  \"status\": \"success\",\n"
               "  \"encrypted\": \"WolfSSL TLS\"\n"
               "}";
    } else if (strcmp(path, "/health") == 0) {
        return "{\n"
               "  \"status\": \"healthy\"\n"
               "}";
    } else if (strcmp(path, "/info") == 0) {
        return "{\n"
               "  \"server\": \"WolfSSL C Server\",\n"
               "  \"version\": \"1.0\",\n"
               "  \"tls_version\": \"TLS 1.2/1.3\"\n"
               "}";
    } else {
        return "{\n"
               "  \"error\": \"Not Found\"\n"
               "}";
    }
}

void parse_request_path(const char* request, char* path, size_t path_size) {
    const char* start = strchr(request, ' ');
    if (start) {
        start++;
        const char* end = strchr(start, ' ');
        if (end) {
            size_t len = end - start;
            if (len >= path_size) len = path_size - 1;
            strncpy(path, start, len);
            path[len] = '\0';
            return;
        }
    }
    strcpy(path, "/");
}

void handle_client(WOLFSSL* ssl, struct sockaddr_in* client_addr) {
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE * 2];
    char path[256] = "/";
    char timestamp[32];
    
    get_timestamp(timestamp, sizeof(timestamp));
    
    printf("[%s] Connection from %s:%d\n", 
           timestamp,
           inet_ntoa(client_addr->sin_addr),
           ntohs(client_addr->sin_port));
    
    // Perform SSL handshake
    int ret = wolfSSL_accept(ssl);
    if (ret != SSL_SUCCESS) {
        int err = wolfSSL_get_error(ssl, ret);
        char error_string[80];
        wolfSSL_ERR_error_string(err, error_string);
        printf("  SSL handshake failed: %s\n", error_string);
        return;
    }
    
    printf("  SSL handshake completed\n");
    
    // Get cipher info
    WOLFSSL_CIPHER* cipher = wolfSSL_get_current_cipher(ssl);
    if (cipher) {
        printf("  Cipher: %s\n", wolfSSL_CIPHER_get_name(cipher));
    }
    
    // Read request
    memset(buffer, 0, sizeof(buffer));
    ret = wolfSSL_read(ssl, buffer, sizeof(buffer) - 1);
    
    if (ret > 0) {
        printf("  Received %d bytes\n", ret);
        
        // Parse path from request
        parse_request_path(buffer, path, sizeof(path));
        printf("  Path: %s\n", path);
        
        // Generate response
        const char* body = get_response_body(path);
        
        snprintf(response, sizeof(response),
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: application/json\r\n"
                "Content-Length: %zu\r\n"
                "Connection: close\r\n"
                "Server: WolfSSL/1.0\r\n"
                "\r\n"
                "%s",
                strlen(body), body);
        
        // Send response
        ret = wolfSSL_write(ssl, response, strlen(response));
        if (ret > 0) {
            printf("  Sent %d bytes\n", ret);
        }
    }
    
    printf("  Connection closed\n\n");
}

int main(int argc, char** argv) {
    int sockfd, clientfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    WOLFSSL_CTX* ctx = NULL;
    char cert_file[256], key_file[256], ca_file[256];
    
    // Setup signal handler
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    printf("===============================================\n");
    printf("WolfSSL C Server\n");
    printf("===============================================\n\n");
    
    // Initialize WolfSSL
    wolfSSL_Init();
    
    // Create SSL context
    ctx = wolfSSL_CTX_new(wolfTLSv1_2_server_method());
    if (ctx == NULL) {
        fprintf(stderr, "ERROR: failed to create WOLFSSL_CTX\n");
        return EXIT_FAILURE;
    }
    
    // Build certificate paths
    snprintf(cert_file, sizeof(cert_file), "%s/server-cert.pem", CERT_DIR);
    snprintf(key_file, sizeof(key_file), "%s/server-key.pem", CERT_DIR);
    snprintf(ca_file, sizeof(ca_file), "%s/ca-cert.pem", CERT_DIR);
    
    printf("Loading certificates from %s\n", CERT_DIR);
    printf("  - Server cert: %s\n", cert_file);
    printf("  - Server key: %s\n", key_file);
    printf("  - CA cert: %s\n\n", ca_file);
    
    // Load server certificate
    if (wolfSSL_CTX_use_certificate_file(ctx, cert_file, SSL_FILETYPE_PEM) != SSL_SUCCESS) {
        fprintf(stderr, "ERROR: failed to load server certificate\n");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Load server private key
    if (wolfSSL_CTX_use_PrivateKey_file(ctx, key_file, SSL_FILETYPE_PEM) != SSL_SUCCESS) {
        fprintf(stderr, "ERROR: failed to load server private key\n");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Load CA certificate for client verification
    if (wolfSSL_CTX_load_verify_locations(ctx, ca_file, NULL) != SSL_SUCCESS) {
        fprintf(stderr, "ERROR: failed to load CA certificate\n");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Require client certificate
    wolfSSL_CTX_set_verify(ctx, SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT, NULL);
    
    printf("Certificates loaded successfully\n\n");
    
    // Create socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("ERROR: socket creation failed");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Set socket options
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("WARNING: setsockopt failed");
    }
    
    // Setup server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);
    
    // Bind socket
    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("ERROR: bind failed");
        close(sockfd);
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Listen
    if (listen(sockfd, 5) < 0) {
        perror("ERROR: listen failed");
        close(sockfd);
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    printf("Server listening on 0.0.0.0:%d\n", SERVER_PORT);
    printf("Waiting for encrypted connections...\n\n");
    
    // Accept connections
    while (keep_running) {
        clientfd = accept(sockfd, (struct sockaddr*)&client_addr, &client_len);
        if (clientfd < 0) {
            if (keep_running) {
                perror("ERROR: accept failed");
            }
            continue;
        }
        
        // Create SSL session
        WOLFSSL* ssl = wolfSSL_new(ctx);
        if (ssl == NULL) {
            fprintf(stderr, "ERROR: failed to create WOLFSSL object\n");
            close(clientfd);
            continue;
        }
        
        // Attach socket
        wolfSSL_set_fd(ssl, clientfd);
        
        // Handle client
        handle_client(ssl, &client_addr);
        
        // Cleanup
        wolfSSL_free(ssl);
        close(clientfd);
    }
    
    printf("\nServer shutting down...\n");
    
    // Cleanup
    close(sockfd);
    wolfSSL_CTX_free(ctx);
    wolfSSL_Cleanup();
    
    printf("Server stopped\n");
    
    return EXIT_SUCCESS;
}
