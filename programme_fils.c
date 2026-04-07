#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[], char *envp[]) {
    // Récupération du descripteur de lecture depuis les variables d'environnement
    char *fd_read_str = getenv("PIPE_FD_READ");
    
    if (fd_read_str == NULL) {
        fprintf(stderr, "Erreur : Variable d'environnement PIPE_FD_READ non trouvée\n");
        exit(EXIT_FAILURE);
    }
    
    int fd_read = atoi(fd_read_str);
    
    printf("Fils : Descripteur de lecture récupéré depuis l'environnement : %d\n", fd_read);
    
    // Affichage de toutes les variables d'environnement (optionnel, pour déboguer)
    printf("Fils : Variables d'environnement reçues :\n");
    for (char **env = envp; *env != NULL; env++) {
        if (strncmp(*env, "PIPE_FD_READ", 12) == 0) {
            printf("  %s\n", *env);
        }
    }
    
    // Lecture du message depuis le tube
    char buffer[512];
    ssize_t nb_lus = read(fd_read, buffer, sizeof(buffer) - 1);
    
    if (nb_lus == -1) {
        perror("Erreur lecture du tube");
        exit(EXIT_FAILURE);
    }
    
    // Ajout du caractère nul de fin de chaîne
    buffer[nb_lus] = '\0';
    
    // Affichage du message reçu
    printf("Fils : Message reçu : \"%s\"\n", buffer);
    printf("Fils : %ld octets lus\n", nb_lus);
    
    // Fermeture du descripteur de lecture
    close(fd_read);
    
    return 0;
}