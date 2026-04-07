#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <fd_read>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    // Récupération du descripteur de lecture passé en argument
    int fd_read = atoi(argv[1]);
    
    printf("Fils : Descripteur de lecture reçu : %d\n", fd_read);
    
    // Lecture du message depuis le tube
    char buffer[256];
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