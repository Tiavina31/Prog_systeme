#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>
#include <time.h>
#include <sys/stat.h>
#include <errno.h>
#include <libgen.h>

#define PORT 8888
#define BUFFER_SIZE 4096
#define IP_LENGTH 16
#define CHEMIN_MAX 512
#define COMMANDE_MAX 1024

// Créer le répertoire de sauvegarde s'il n'existe pas
void creer_repertoire_save() {
    struct stat st;
    if (stat("/home/save", &st) == -1) {
        if (mkdir("/home/save", 0755) == -1) {
            perror("Erreur création répertoire /home/save");
            exit(1);
        }
        printf("Répertoire /home/save créé\n");
    }
}

// Obtenir la date au format aaaa_mm_jj
void obtenir_date(char *date_str, size_t taille) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(date_str, taille, "%Y_%m_%d", tm_info);
}

// Construire le nom du fichier archive
void construire_nom_archive(const char *ip_client, char *nom_archive, size_t taille) {
    char date[20];
    obtenir_date(date, sizeof(date));
    
    // Remplacer les points de l'IP par des underscores
    char ip_safe[IP_LENGTH];
    strcpy(ip_safe, ip_client);
    for (int i = 0; ip_safe[i]; i++) {
        if (ip_safe[i] == '.') ip_safe[i] = '_';
    }
    
    snprintf(nom_archive, taille, "/tmp/%s_%s.tar.gz", ip_safe, date);
}

// Envoyer un message au client
void envoyer_message(int sock, const char *msg) {
    ssize_t ret = send(sock, msg, strlen(msg), 0);
    (void)ret;
}

// Recevoir un message du client
int recevoir_message(int sock, char *buffer, size_t taille) {
    ssize_t bytes = recv(sock, buffer, taille - 1, 0);
    if (bytes > 0) {
        buffer[bytes] = '\0';
    }
    return bytes;
}

// Extraire l'archive dans /home/save
int extraire_archive(const char *chemin_archive, const char *ip_client) {
    char commande[COMMANDE_MAX];
    char repertoire_dest[CHEMIN_MAX];
    char date[20];
    
    obtenir_date(date, sizeof(date));
    
    // Créer le répertoire de destination avec IP et date
    char ip_safe[IP_LENGTH];
    strcpy(ip_safe, ip_client);
    for (int i = 0; ip_safe[i]; i++) {
        if (ip_safe[i] == '.') ip_safe[i] = '_';
    }
    snprintf(repertoire_dest, sizeof(repertoire_dest), "/home/save/%s_%s", ip_safe, date);
    
    // Créer le répertoire de destination
    if (mkdir(repertoire_dest, 0755) == -1 && errno != EEXIST) {
        perror("Erreur création répertoire destination");
        return -1;
    }
    
    // Extraire l'archive
    snprintf(commande, sizeof(commande), "cd %s && tar -xzf %s && rm %s", 
             repertoire_dest, chemin_archive, chemin_archive);
    
    printf("Extraction dans : %s\n", repertoire_dest);
    int ret = system(commande);
    
    if (ret == 0) {
        printf("Archive extraite avec succès\n");
    } else {
        printf("Erreur lors de l'extraction\n");
    }
    
    return ret;
}

// Gérer le client
void gerer_client(int client_sock, struct sockaddr_in client_addr) {
    char client_ip[IP_LENGTH];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, IP_LENGTH);
    
    printf("\n=== Nouvelle connexion de %s:%d ===\n", 
           client_ip, ntohs(client_addr.sin_port));
    
    // 1. Recevoir le nom du répertoire source
    char repertoire_source[CHEMIN_MAX];
    if (recevoir_message(client_sock, repertoire_source, sizeof(repertoire_source)) <= 0) {
        printf("Erreur réception nom répertoire\n");
        close(client_sock);
        return;
    }
    
    printf("Répertoire source reçu : %s\n", repertoire_source);
    
    // 2. Construire le nom du fichier archive
    char fichier_archive[CHEMIN_MAX];
    construire_nom_archive(client_ip, fichier_archive, sizeof(fichier_archive));
    printf("Archive temporaire : %s\n", fichier_archive);
    
    // 3. Ouvrir le fichier archive en écriture
    FILE *f_archive = fopen(fichier_archive, "wb");
    if (!f_archive) {
        perror("Erreur création fichier archive");
        envoyer_message(client_sock, "ERREUR: Impossible de créer l'archive\n");
        close(client_sock);
        return;
    }
    
    // 4. Recevoir le contenu de l'archive et l'écrire
    char buffer[BUFFER_SIZE];
    ssize_t bytes_recus;
    long total_bytes = 0;
    
    envoyer_message(client_sock, "OK: Prêt à recevoir l'archive\n");
    
    while ((bytes_recus = recv(client_sock, buffer, sizeof(buffer), 0)) > 0) {
        size_t ecrits = fwrite(buffer, 1, bytes_recus, f_archive);
        if (ecrits != (size_t)bytes_recus) {
            perror("Erreur écriture archive");
            break;
        }
        total_bytes += bytes_recus;
    }
    
    fclose(f_archive);
    
    if (bytes_recus == -1) {
        perror("Erreur réception données");
        envoyer_message(client_sock, "ERREUR: Transfert interrompu\n");
        close(client_sock);
        return;
    }
    
    printf("Archive reçue : %ld octets\n", total_bytes);
    
    // 5. Extraire l'archive
    if (extraire_archive(fichier_archive, client_ip) == 0) {
        envoyer_message(client_sock, "SUCCES: Répertoire sauvegardé\n");
        printf("=== Succès pour %s ===\n", client_ip);
    } else {
        envoyer_message(client_sock, "ERREUR: Échec extraction\n");
        printf("=== Échec pour %s ===\n", client_ip);
    }
    
    close(client_sock);
}

int main(void) {
    // Ignorer SIGPIPE
    signal(SIGPIPE, SIG_IGN);
    
    // Créer le répertoire de sauvegarde
    creer_repertoire_save();
    
    // Créer le socket
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Erreur création socket");
        return 1;
    }
    
    // Réutiliser l'adresse
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // Configurer l'adresse du serveur
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    // Attacher le socket
    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Erreur bind");
        close(server_sock);
        return 1;
    }
    
    // Écouter les connexions
    if (listen(server_sock, 5) < 0) {
        perror("Erreur listen");
        close(server_sock);
        return 1;
    }
    
    printf("=== SERVEUR DE SAUVEGARDE DE RÉPERTOIRES ===\n");
    printf("Port d'écoute : %d\n", PORT);
    printf("Répertoire de sauvegarde : /home/save/\n");
    printf("En attente de connexions...\n\n");
    
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    // Boucle principale
    while (1) {
        int client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) {
            perror("Erreur accept");
            continue;
        }
        
        gerer_client(client_sock, client_addr);
    }
    
    close(server_sock);
    return 0;
}