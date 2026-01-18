#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#include <wolfssl/options.h>
#include <wolfssl/ssl.h>

#define BUFFER_SIZE 4096
#define CERT_DIR "/certs"

typedef struct {
    const char* path;
    const char* description;
} TestEndpoint;

int make_request(WOLFSSL_CTX* ctx, const char* host, int port, const char* path, const char* description) {
    int sockfd;
    struct hostent* server;
    struct sockaddr_in server_addr;
    WOLFSSL* ssl = NULL;
    char request[512];
    char response[BUFFER_SIZE];
    int ret;
    int success = 0;
    
    printf("=============================================================\n");
    printf("Test: %s\n", description);
    printf("Path: %s\n", path);
    printf("=============================================================\n\n");
    
    // Create socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("ERROR: socket creation failed");
        return 0;
    }
    
    // Get server info
    server = gethostbyname(host);
    if (server == NULL) {
        fprintf(stderr, "ERROR: no such host: %s\n", host);
        close(sockfd);
        return 0;
    }
    
    // Setup server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    memcpy(&server_addr.sin_addr.s_addr, server->h_addr, server->h_length);
    server_addr.sin_port = htons(port);
    
    // Connect to server
    printf("Connecting to %s:%d...\n", host, port);
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("ERROR: connection failed");
        close(sockfd);
        return 0;
    }
    printf("TCP connection established\n\n");
    
    // Create SSL session
    ssl = wolfSSL_new(ctx);
    if (ssl == NULL) {
        fprintf(stderr, "ERROR: failed to create WOLFSSL object\n");
        close(sockfd);
        return 0;
    }
    
    // Attach socket
    wolfSSL_set_fd(ssl, sockfd);
    
    // Perform SSL handshake
    printf("Initiating SSL/TLS handshake...\n");
    ret = wolfSSL_connect(ssl);
    if (ret != SSL_SUCCESS) {
        int err = wolfSSL_get_error(ssl, ret);
        char error_string[80];
        wolfSSL_ERR_error_string(err, error_string);
        fprintf(stderr, "ERROR: SSL handshake failed: %s\n\n", error_string);
        goto cleanup;
    }
    printf("SSL/TLS handshake completed successfully\n");
    
    // Get cipher info
    WOLFSSL_CIPHER* cipher = wolfSSL_get_current_cipher(ssl);
    if (cipher) {
        printf("Cipher suite: %s\n", wolfSSL_CIPHER_get_name(cipher));
    }
    
    // Get protocol version
    const char* version = wolfSSL_get_version(ssl);
    if (version) {
        printf("TLS version: %s\n", version);
    }
    
    // Construct HTTP request
    snprintf(request, sizeof(request),
             "GET %s HTTP/1.1\r\n"
             "Host: %s\r\n"
             "User-Agent: WolfSSL-C-Client/1.0\r\n"
             "Accept: application/json\r\n"
             "Connection: close\r\n"
             "\r\n",
             path, host);
    
    // Send request
    printf("\nSending request...\n");
    ret = wolfSSL_write(ssl, request, strlen(request));
    if (ret <= 0) {
        int err = wolfSSL_get_error(ssl, ret);
        char error_string[80];
        wolfSSL_ERR_error_string(err, error_string);
        fprintf(stderr, "ERROR: write failed: %s\n\n", error_string);
        goto cleanup;
    }
    printf("Sent %d bytes\n", ret);
    
    // Receive response
    printf("\nWaiting for response...\n");
    memset(response, 0, sizeof(response));
    ret = wolfSSL_read(ssl, response, sizeof(response) - 1);
    if (ret <= 0) {
        int err = wolfSSL_get_error(ssl, ret);
        if (err != 0) {
            char error_string[80];
            wolfSSL_ERR_error_string(err, error_string);
            fprintf(stderr, "ERROR: read failed: %s\n\n", error_string);
            goto cleanup;
        }
    }
    
    printf("Received %d bytes\n", ret);
    
    // Display response
    printf("\n=============================================================\n");
    printf("Response:\n");
    printf("=============================================================\n");
    printf("%s\n", response);
    printf("=============================================================\n");
    printf("✓ Request completed successfully!\n");
    printf("=============================================================\n\n");
    
    success = 1;
    
cleanup:
    if (ssl) {
        wolfSSL_free(ssl);
    }
    close(sockfd);
    
    return success;
}

int main(int argc, char** argv) {
    WOLFSSL_CTX* ctx = NULL;
    char cert_file[256], key_file[256], ca_file[256];
    const char* host;
    int port;
    int success_count = 0;
    int total_tests = 3;
    
    // Get environment variables
    host = getenv("SERVER_HOST");
    if (host == NULL) {
        host = "server";
    }
    
    const char* port_str = getenv("SERVER_PORT");
    if (port_str == NULL) {
        port = 8443;
    } else {
        port = atoi(port_str);
    }
    
    printf("\n=============================================================\n");
    printf("WolfSSL Client - Secure Communication Test\n");
    printf("=============================================================\n\n");
    
    // Initialize WolfSSL
    wolfSSL_Init();
    
    // Create SSL context
    ctx = wolfSSL_CTX_new(wolfTLSv1_2_client_method());
    if (ctx == NULL) {
        fprintf(stderr, "ERROR: failed to create WOLFSSL_CTX\n");
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Build certificate paths
    snprintf(cert_file, sizeof(cert_file), "%s/client-cert.pem", CERT_DIR);
    snprintf(key_file, sizeof(key_file), "%s/client-key.pem", CERT_DIR);
    snprintf(ca_file, sizeof(ca_file), "%s/ca-cert.pem", CERT_DIR);
    
    printf("Setting up WolfSSL client context...\n");
    printf("  - Client cert: %s\n", cert_file);
    printf("  - Client key: %s\n", key_file);
    printf("  - CA cert: %s\n\n", ca_file);
    
    // Load client certificate
    if (wolfSSL_CTX_use_certificate_file(ctx, cert_file, SSL_FILETYPE_PEM) != SSL_SUCCESS) {
        fprintf(stderr, "ERROR: failed to load client certificate\n");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Load client private key
    if (wolfSSL_CTX_use_PrivateKey_file(ctx, key_file, SSL_FILETYPE_PEM) != SSL_SUCCESS) {
        fprintf(stderr, "ERROR: failed to load client private key\n");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Load CA certificate for server verification
    if (wolfSSL_CTX_load_verify_locations(ctx, ca_file, NULL) != SSL_SUCCESS) {
        fprintf(stderr, "ERROR: failed to load CA certificate\n");
        wolfSSL_CTX_free(ctx);
        wolfSSL_Cleanup();
        return EXIT_FAILURE;
    }
    
    // Verify server certificate
    wolfSSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
    
    printf("Client context configured successfully\n\n");
    
    // Define test endpoints
    TestEndpoint endpoints[] = {
        {"/", "Root endpoint"},
        {"/health", "Health check"},
        {"/info", "Server information"}
    };
    
    // Run tests
    for (int i = 0; i < total_tests; i++) {
        if (make_request(ctx, host, port, endpoints[i].path, endpoints[i].description)) {
            success_count++;
        }
        
        if (i < total_tests - 1) {
            printf("-------------------------------------------------------------\n\n");
            sleep(1); // Brief delay between requests
        }
    }
    
    // Cleanup
    wolfSSL_CTX_free(ctx);
    wolfSSL_Cleanup();
    
    // Print summary
    printf("\n=============================================================\n");
    printf("Tests completed: %d/%d successful\n", success_count, total_tests);
    printf("=============================================================\n\n");
    
    if (success_count == total_tests) {
        printf("✓ All tests passed! WolfSSL encryption working correctly.\n\n");
        return EXIT_SUCCESS;
    } else {
        printf("✗ Some tests failed.\n\n");
        return EXIT_FAILURE;
    }
}
