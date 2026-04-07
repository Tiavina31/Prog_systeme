#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_IPS 100
#define IP_LENGTH 16
#define NAME_LENGTH 50

// Structure pour stocker IP et nom
typedef struct {
    char ip[IP_LENGTH];
    char name[NAME_LENGTH];
} AuthorizedClient;

// Fonction pour charger les IPs et noms autorisés
int load_authorized_clients(AuthorizedClient clients[]) {
    FILE *file;
    char line[100];
    int count = 0;
    
    file = fopen("add_autoris.txt", "r");
    if (file == NULL) {
        perror("Erreur d'ouverture du fichier add_autoris.txt");
        return 0;
    }
    
    // Lire chaque ligne du fichier (format: IP NOM)
    while (fgets(line, sizeof(line), file) != NULL && count < MAX_IPS) {
        // Supprimer le caractère de nouvelle ligne
        line[strcspn(line, "\n")] = 0;
        
        // Ignorer les lignes vides
        if (strlen(line) == 0) continue;
        
        // Extraire l'IP et le nom
        if (sscanf(line, "%s %[^\n]", clients[count].ip, clients[count].name) == 2) {
            count++;
        } else {
            printf("Format incorrect dans la ligne: %s\n", line);
        }
    }
    
    fclose(file);
    return count;
}

// Fonction pour vérifier si une IP est autorisée et obtenir le nom
int get_client_name(const char *client_ip, char *client_name, AuthorizedClient clients[], int client_count) {
    for (int i = 0; i < client_count; i++) {
        if (strcmp(client_ip, clients[i].ip) == 0) {
            strcpy(client_name, clients[i].name);
            return 1; // IP trouvée
        }
    }
    return 0; // IP non trouvée
}

// Fonction pour obtenir l'adresse IP du client
void get_client_ip(int client_socket, char *client_ip) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    if (getpeername(client_socket, (struct sockaddr*)&client_addr, &addr_len) == 0) {
        strcpy(client_ip, inet_ntoa(client_addr.sin_addr));
    } else {
        strcpy(client_ip, "unknown");
    }
}

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    char client_ip[IP_LENGTH];
    char client_name[NAME_LENGTH];
    char welcome_message[BUFFER_SIZE];
    
    // Charger la liste des clients autorisés
    AuthorizedClient authorized_clients[MAX_IPS];
    int client_count = load_authorized_clients(authorized_clients);
    
    if (client_count == 0) {
        printf("Aucun client autorisé trouvé dans le fichier. Arrêt du serveur.\n");
        exit(EXIT_FAILURE);
    }
    
    printf("Clients autorisés chargés (%d):\n", client_count);
    for (int i = 0; i < client_count; i++) {
        printf("  IP: %s, Nom: %s\n", authorized_clients[i].ip, authorized_clients[i].name);
    }
    
    // Création du socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        perror("Erreur de création du socket");
        exit(EXIT_FAILURE);
    }
    
    // Configuration de l'adresse du serveur
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    // Liaison du socket
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("Erreur de liaison");
        close(server_socket);
        exit(EXIT_FAILURE);
    }
    
    // Écoute des connexions
    if (listen(server_socket, 5) == -1) {
        perror("Erreur d'écoute");
        close(server_socket);
        exit(EXIT_FAILURE);
    }
    
    printf("\nServeur démarré sur le port %d\n", PORT);
    printf("En attente de connexions...\n\n");
    
    while (1) {
        // Acceptation d'une connexion client
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_addr_len);
        if (client_socket == -1) {
            perror("Erreur d'acceptation");
            continue;
        }
        
        // Récupération de l'IP du client
        get_client_ip(client_socket, client_ip);
        printf("Connexion reçue de %s\n", client_ip);
        
        // Vérification si l'IP est autorisée
        if (get_client_name(client_ip, client_name, authorized_clients, client_count)) {
            // IP autorisée - envoyer message de bienvenue personnalisé
            snprintf(welcome_message, sizeof(welcome_message), 
                    "Bienvenue %s ! Votre IP (%s) est autorisée.\n"
                    "Heureux de vous accueillir sur notre serveur.\n", 
                    client_name, client_ip);
            
            send(client_socket, welcome_message, strlen(welcome_message), 0);
            printf("IP %s autorisée - Bienvenue à %s\n", client_ip, client_name);
            
            // Lecture des données du client (optionnel)
            int bytes_read = read(client_socket, buffer, BUFFER_SIZE - 1);
            if (bytes_read > 0) {
                buffer[bytes_read] = '\0';
                printf("Message de %s: %s", client_name, buffer);
            }
        } else {
            // IP non autorisée
            char *message = "Accès refusé : Votre IP n'est pas autorisée.\n";
            send(client_socket, message, strlen(message), 0);
            printf("IP %s non autorisée - connexion refusée\n", client_ip);
        }
        
        // Fermeture de la connexion client
        close(client_socket);
        printf("Connexion fermée\n\n");
    }
    
    // Fermeture du socket serveur (jamais atteint dans cet exemple)
    close(server_socket);
    return 0;
}