#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <string.h>

int main() {
    int entier;
    pid_t pid_affiche;
    FILE *fichier;
    
    // Demander le PID du programme affiche.c
    printf("Entrez le PID du programme affiche : ");
    scanf("%d", &pid_affiche);
    
    // Saisie de l'entier
    printf("Entrez un entier : ");
    scanf("%d", &entier);
    
    // Enregistrement dans /tmp/entier.txt
    fichier = fopen("/tmp/entier.txt", "w");
    if (fichier == NULL) {
        perror("Erreur d'ouverture du fichier");
        return 1;
    }
    fprintf(fichier, "%d", entier);
    fclose(fichier);
    
    printf("Entier %d enregistré dans /tmp/entier.txt\n", entier);
    
    // Envoi du signal SIGUSR1 au programme affiche
    if (kill(pid_affiche, SIGUSR1) == -1) {
        perror("Erreur lors de l'envoi du signal");
        return 1;
    }
    
    printf("Signal SIGUSR1 envoyé au processus %d\n", pid_affiche);
    
    return 0;
}