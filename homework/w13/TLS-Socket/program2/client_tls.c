#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

#define PORT 8443
#define SERVER_IP "127.0.0.1"

int main() {
    int sock;
    struct sockaddr_in serv_addr;
    SSL_CTX *ctx;
    SSL *ssl;
    char buf[1024] = {0};
    char *msg = "Client: Secure Hello!";

    // OpenSSL Context 初始化
    const SSL_METHOD *method = TLS_client_method();
    ctx = SSL_CTX_new(method);
    if (!ctx) {
        perror("Unable to create SSL context");
        exit(EXIT_FAILURE);
    }
    
    // 原本：關閉驗證
    // SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, NULL);

    // 改成：強制驗證伺服器憑證
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);

    // standard flow
    sock = socket(AF_INET, SOCK_STREAM, 0);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("TCP Connection Failed\n");
        return -1;
    }

    // --- TLS keyflow ---
    ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sock);

    // TLS Handshake 
    if (SSL_connect(ssl) <= 0) {
        ERR_print_errors_fp(stderr);
    } else {
        printf("Connected with %s encryption\n", SSL_get_cipher(ssl));
        
        // SSL write
        SSL_write(ssl, msg, strlen(msg));
        
        // SSL read
        int bytes = SSL_read(ssl, buf, sizeof(buf));
        printf("Server replied: %s\n", buf);
    }

    // clean
    SSL_free(ssl);
    close(sock);
    SSL_CTX_free(ctx);
    return 0;
}
