#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

int main() {
    int tube[2];  // tube[0] pour la lecture, tube[1] pour l'écriture
    
    // Création du tube
    if (pipe(tube) == -1) {
        perror("Erreur création du tube");
        exit(EXIT_FAILURE);
    }
    
    // Création du processus fils
    pid_t pid = fork();
    
    if (pid == -1) {
        perror("Erreur fork");
        exit(EXIT_FAILURE);
    }
    
    if (pid == 0) {
        // Processus fils
        // Fermeture du descripteur d'écriture dans le fils (il ne fera que lire)
        close(tube[1]);
        
        // Conversion des descripteurs en chaînes pour les variables d'environnement
        char fd_read_str[10];
        sprintf(fd_read_str, "%d", tube[0]);
        
        // Configuration des variables d'environnement
        setenv("PIPE_FD_READ", fd_read_str, 1);
        
        // Arguments pour execv (le premier argument est le nom du programme)
        char *args[] = {"./programme_fils_env", NULL};
        
        // Lancement du programme fils avec execv
        // Les variables d'environnement sont automatiquement héritées
        if (execv("./programme_fils_env", args) == -1) {
            perror("Erreur execv");
            exit(EXIT_FAILURE);
        }
    } else {
        // Processus père
        // Fermeture du descripteur de lecture dans le père (il ne fera qu'écrire)
        close(tube[0]);
        
        // Message à transmettre au fils
        char message[] = "Message du père transmis via le tube (avec variables d'environnement) !";
        
        // Envoi du message via le tube
        ssize_t nb_ecrits = write(tube[1], message, strlen(message) + 1); // +1 pour le '\0'
        
        if (nb_ecrits == -1) {
            perror("Erreur écriture dans le tube");
            exit(EXIT_FAILURE);
        }
        
        printf("Père : Message envoyé (%ld octets)\n", nb_ecrits);
        
        // Fermeture du descripteur d'écriture dans le père
        close(tube[1]);
        
        // Attente de la fin du processus fils
        wait(NULL);
        printf("Père : Fin du processus fils\n");
    }
    
    return 0;
}