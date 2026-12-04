#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

#define PORT 8443
#define BUFFER_SIZE 1024

// init OpenSSL Context
SSL_CTX *create_context() {
    const SSL_METHOD *method;
    SSL_CTX *ctx;

    method = TLS_server_method(); //  general TLS Server
    ctx = SSL_CTX_new(method);
    if (!ctx) {
        perror("Unable to create SSL context");
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
    return ctx;
}

// load 
void configure_context(SSL_CTX *ctx) {
    // load certificate (Public Key)
    if (SSL_CTX_use_certificate_file(ctx, "server.crt", SSL_FILETYPE_PEM) <= 0) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
    // load (Private Key)
    if (SSL_CTX_use_PrivateKey_file(ctx, "server.key", SSL_FILETYPE_PEM) <= 0 ) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    SSL_CTX *ctx;

    // OpenSSL init
    ctx = create_context();
    configure_context(ctx);

    // TCP Socket flow
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 1);
    printf("Listening on port %d (TLS)...\n", PORT);

    // accept
    new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
    if (new_socket < 0) {
        perror("Accept failed");
        exit(EXIT_FAILURE);
    }

    // key TLS procedure
    // 1. build SSL structure
    SSL *ssl = SSL_new(ctx);
    // 2. SSL binding 
    SSL_set_fd(ssl, new_socket);

    // 3. TLS Handshake 
    if (SSL_accept(ssl) <= 0) {
        ERR_print_errors_fp(stderr);
    } else {
        char buffer[BUFFER_SIZE] = {0};
        char *reply = "Server: Hello over Encrypted TLS!";
        
        // 4. SSL_read replace  read
        int bytes = SSL_read(ssl, buffer, sizeof(buffer));
        if (bytes > 0) {
            printf("Client sent: %s\n", buffer);
            // 5. SSL_write replace send
            SSL_write(ssl, reply, strlen(reply));
        }
    }

    // release resource
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(new_socket);
    SSL_CTX_free(ctx);

    return 0;
}
