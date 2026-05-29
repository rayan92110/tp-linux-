#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9000
#define BUFSIZE 1024

/* Évite les zombies en récupérant les fils terminés */
void sigchld_handler(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

void handle_client(int client_fd, struct sockaddr_in *addr) {
    char buffer[BUFSIZE];
    ssize_t n;

    printf("[fils %d] Client : %s\n", getpid(), inet_ntoa(addr->sin_addr));

    n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (n > 0) {
        buffer[n] = '\0';
        printf("[fils %d] Message reçu : %s", getpid(), buffer);
        send(client_fd, buffer, n, 0);
    }

    close(client_fd);
    printf("[fils %d] Connexion fermée.\n", getpid());
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in addr;
    socklen_t addrlen = sizeof(addr);
    pid_t pid;

    /* Nettoyage des zombies */
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, NULL);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }

    if (listen(server_fd, 10) < 0) { perror("listen"); exit(1); }

    printf("[père %d] Serveur écho concurrent en écoute sur le port %d...\n", getpid(), PORT);

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&addr, &addrlen);
        if (client_fd < 0) { perror("accept"); continue; }

        pid = fork();
        if (pid < 0) {
            perror("fork");
            close(client_fd);
            continue;
        }

        if (pid == 0) {
            /* Processus fils : traite le client */
            close(server_fd);
            handle_client(client_fd, &addr);
            exit(0);
        } else {
            /* Processus père : continue à accepter des connexions */
            close(client_fd);
        }
    }

    close(server_fd);
    return 0;
}
