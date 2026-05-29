#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9000
#define SERVER_IP "127.0.0.1"
#define BUFSIZE 1024

int main() {
    int sock;
    struct sockaddr_in addr;
    char buffer[BUFSIZE];
    ssize_t n;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); exit(1); }

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect"); exit(1);
    }

    printf("Connecté au serveur. Entrez un message : ");
    fgets(buffer, sizeof(buffer), stdin);

    send(sock, buffer, strlen(buffer), 0);

    n = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (n > 0) {
        buffer[n] = '\0';
        printf("Écho du serveur : %s", buffer);
    }

    close(sock);
    return 0;
}
