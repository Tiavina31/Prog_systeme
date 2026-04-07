#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8888
#define BUFFER_SIZE 1024
#define MAX_IPS 100
#define IP_LENGTH 16

// Structure pour stocker les IP autorisées
typedef struct {
    char ips[MAX_IPS][IP_LENGTH];
    int count;
} IpList;

// Charger les IP autorisées depuis le fichier
int charger_ips_autorisees(const char* fichier, IpList* liste) {
    FILE* f = fopen(fichier, "r");
    if (!f) {
        perror("Erreur ouverture fichier");
        return -1;
    }
    
    liste->count = 0;
    char ligne[IP_LENGTH];
    
    while (fgets(ligne, sizeof(ligne), f) && liste->count < MAX_IPS) {
        // Supprimer le saut de ligne
        ligne[strcspn(ligne, "\n")] = 0;
        
        if (strlen(ligne) > 0) {
            strcpy(liste->ips[liste->count], ligne);
            liste->count++;
        }
    }
    
    fclose(f);
    printf("Chargées %d IP autorisées\n", liste->count);
    return 0;
}

// Vérifier si l'IP est autorisée
int est_ip_autorisee(const char* ip, IpList* liste) {
    for (int i = 0; i < liste->count; i++) {
        if (strcmp(ip, liste->ips[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

// Gérer un client
void gerer_client(int client_socket, struct sockaddr_in client_addr, IpList* liste) {
    char client_ip[IP_LENGTH];
    char buffer[BUFFER_SIZE];
    
    // Récupérer l'IP du client
    inet_ntop(AF_INET, &(client_addr.sin_addr), client_ip, IP_LENGTH);
    printf("Connexion de : %s:%d\n", client_ip, ntohs(client_addr.sin_port));
    
    // Vérifier si l'IP est autorisée
    if (!est_ip_autorisee(client_ip, liste)) {
        printf("IP %s non autorisée - Connexion refusée\n", client_ip);
        const char* msg = "Accès refusé : IP non autorisée\n";
        send(client_socket, msg, strlen(msg), 0);
        close(client_socket);
        return;
    }
    
    printf("IP %s autorisée - Connexion acceptée\n", client_ip);
    
    // Envoyer message de bienvenue
    const char* msg = "Bienvenue ! Connexion autorisée.\n";
    send(client_socket, msg, strlen(msg), 0);
    
    // Lire les données du client
    int bytes_recus;
    while ((bytes_recus = recv(client_socket, buffer, BUFFER_SIZE - 1, 0)) > 0) {
        buffer[bytes_recus] = '\0';
        printf("Message reçu : %s", buffer);
        
        // Echo du message
        send(client_socket, buffer, bytes_recus, 0);
    }
    
    close(client_socket);
    printf("Client %s déconnecté\n", client_ip);
}

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    IpList ips_autorisees;
    
    // Charger les IP autorisées
    if (charger_ips_autorisees("add_autoris.txt", &ips_autorisees) < 0) {
        fprintf(stderr, "Impossible de charger les IP autorisées\n");
        return 1;
    }
    
    // Créer le socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Erreur création socket");
        return 1;
    }
    
    // Configurer l'adresse du serveur
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;  // Écouter sur toutes les interfaces
    server_addr.sin_port = htons(PORT);
    
    // Attacher le socket au port
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Erreur bind");
        close(server_socket);
        return 1;
    }
    
    // Écouter les connexions
    if (listen(server_socket, 5) < 0) {
        perror("Erreur listen");
        close(server_socket);
        return 1;
    }
    
    printf("Serveur TCP démarré sur le port %d\n", PORT);
    printf("En attente de connexions...\n");
    
    // Boucle principale
    while (1) {
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("Erreur accept");
            continue;
        }
        
        // Gérer le client (non bloquant dans cet exemple simple)
        gerer_client(client_socket, client_addr, &ips_autorisees);
    }
    
    close(server_socket);
    return 0;
}