#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>

#define PORT 8888
#define BUFFER_SIZE 1024
#define IP_SERVEUR "127.0.0.1"  // À modifier

int sock = -1;
int actif = 1;

// Recevoir les messages du serveur
void* recevoir_messages(void* arg) {
    char buffer[BUFFER_SIZE];
    
    while (actif) {
        ssize_t bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            printf("\nDéconnecté du serveur.\n");
            actif = 0;
            break;
        }
        
        buffer[bytes] = '\0';
        printf("%s", buffer);
        fflush(stdout);
    }
    
    return NULL;
}

// Envoyer des messages au serveur
void* envoyer_messages(void* arg) {
    char buffer[BUFFER_SIZE];
    
    while (actif) {
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            buffer[strcspn(buffer, "\n")] = '\0';
            
            if (strlen(buffer) > 0) {
                if (send(sock, buffer, strlen(buffer), 0) < 0) {
                    actif = 0;
                    break;
                }
                
                if (strcmp(buffer, "quit") == 0) {
                    actif = 0;
                    break;
                }
            }
        }
    }
    
    return NULL;
}

int main() {
    struct sockaddr_in server_addr;
    
    printf("=== CLIENT CHAT ===\n");
    
    // Créer le socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Erreur création socket");
        return 1;
    }
    
    // Configurer l'adresse du serveur
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    
    if (inet_pton(AF_INET, IP_SERVEUR, &server_addr.sin_addr) <= 0) {
        perror("Erreur conversion adresse IP");
        close(sock);
        return 1;
    }
    
    // Se connecter au serveur
    printf("Connexion au serveur %s:%d...\n", IP_SERVEUR, PORT);
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Erreur connexion");
        close(sock);
        return 1;
    }
    
    printf("Connecté au serveur !\n");
    
    // Créer les threads
    pthread_t thread_recv, thread_send;
    pthread_create(&thread_recv, NULL, recevoir_messages, NULL);
    pthread_create(&thread_send, NULL, envoyer_messages, NULL);
    
    // Attendre la fin
    pthread_join(thread_recv, NULL);
    pthread_join(thread_send, NULL);
    
    close(sock);
    printf("Client terminé.\n");
    return 0;
}