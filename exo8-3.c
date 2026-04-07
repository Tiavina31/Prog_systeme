#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>

#define PORT 8888
#define BUFFER_SIZE 4096
#define IP_SERVEUR "127.0.0.1"  // À modifier selon l'adresse du serveur

// Envoyer un message au serveur
void envoyer_message(int sock, const char *msg) {
    ssize_t ret = send(sock, msg, strlen(msg), 0);
    (void)ret;
}

// Recevoir un message du serveur
int recevoir_message(int sock, char *buffer, size_t taille) {
    ssize_t bytes = recv(sock, buffer, taille - 1, 0);
    if (bytes > 0) {
        buffer[bytes] = '\0';
    }
    return bytes;
}

int main(int argc, char *argv[]) {
    // Vérifier les arguments
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <chemin_fichier_texte>\n", argv[0]);
        fprintf(stderr, "Exemple: %s /home/user/document.txt\n", argv[0]);
        return 1;
    }
    
    const char *chemin_fichier = argv[1];
    
    // Vérifier que le fichier existe et est accessible
    FILE *f_source = fopen(chemin_fichier, "r");
    if (!f_source) {
        perror("Erreur ouverture fichier source");
        fprintf(stderr, "Impossible d'ouvrir le fichier: %s\n", chemin_fichier);
        return 1;
    }
    
    // Obtenir la taille du fichier
    fseek(f_source, 0, SEEK_END);
    long taille_fichier = ftell(f_source);
    fseek(f_source, 0, SEEK_SET);
    
    printf("Fichier à envoyer : %s (%ld octets)\n", chemin_fichier, taille_fichier);
    
    // Créer le socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Erreur création socket");
        fclose(f_source);
        return 1;
    }
    
    // Configurer l'adresse du serveur
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    
    if (inet_pton(AF_INET, IP_SERVEUR, &server_addr.sin_addr) <= 0) {
        perror("Erreur conversion adresse IP");
        close(sock);
        fclose(f_source);
        return 1;
    }
    
    // Se connecter au serveur
    printf("Connexion au serveur %s:%d...\n", IP_SERVEUR, PORT);
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Erreur connexion");
        close(sock);
        fclose(f_source);
        return 1;
    }
    
    printf("Connecté au serveur\n");
    
    // 1. Envoyer le nom du fichier (sans le chemin)
    const char *nom_fichier = strrchr(chemin_fichier, '/');
    if (nom_fichier) {
        nom_fichier++;  // Ignorer le '/'
    } else {
        nom_fichier = chemin_fichier;
    }
    
    envoyer_message(sock, nom_fichier);
    printf("Nom du fichier envoyé : %s\n", nom_fichier);
    
    // 2. Attendre la confirmation du serveur
    char reponse[BUFFER_SIZE];
    if (recevoir_message(sock, reponse, sizeof(reponse)) <= 0) {
        printf("Erreur: Pas de réponse du serveur\n");
        close(sock);
        fclose(f_source);
        return 1;
    }
    
    printf("Réponse serveur : %s", reponse);
    
    if (strncmp(reponse, "OK", 2) != 0) {
        printf("Erreur: Le serveur refuse le transfert\n");
        close(sock);
        fclose(f_source);
        return 1;
    }
    
    // 3. Envoyer le contenu du fichier
    char buffer[BUFFER_SIZE];
    size_t bytes_lus;
    long total_envoyes = 0;
    
    printf("Envoi du fichier...\n");
    
    while ((bytes_lus = fread(buffer, 1, sizeof(buffer), f_source)) > 0) {
        ssize_t bytes_envoyes = send(sock, buffer, bytes_lus, 0);
        if (bytes_envoyes < 0) {
            perror("Erreur envoi données");
            break;
        }
        total_envoyes += bytes_envoyes;
        
        // Afficher la progression
        printf("Progression : %.1f%%\r", (float)total_envoyes / taille_fichier * 100);
        fflush(stdout);
    }
    
    printf("\nFichier envoyé : %ld octets\n", total_envoyes);
    
    // 4. Recevoir le verdict final
    if (recevoir_message(sock, reponse, sizeof(reponse)) > 0) {
        printf("Réponse finale : %s", reponse);
    }
    
    fclose(f_source);
    close(sock);
    
    printf("Transfert terminé\n");
    return 0;
}