#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>

pid_t pid_fils;  // Variable globale pour stocker le PID du fils

// Fonction exécutée par le fils : un calcul sans fin
void calcul_sans_fin() {
    long long compteur = 0;
    while (1) {
        compteur++;
        // Petit affichage périodique pour montrer que le fils tourne
        if (compteur % 500000000 == 0) {
            printf("Fils (PID=%d) : compteur = %lld\n", getpid(), compteur);
        }
    }
}

int main() {
    // Création du processus fils
    pid_fils = fork();
    
    if (pid_fils == -1) {
        perror("Erreur lors du fork");
        return 1;
    }
    
    if (pid_fils == 0) {
        // Code du fils
        printf("Fils créé avec PID = %d\n", getpid());
        calcul_sans_fin();
        exit(0);
    }
    
    // Code du père
    char choix;
    
    printf("\n=== MENU ===\n");
    printf("s : endormir le fils (SIGSTOP)\n");
    printf("r : réveiller le fils (SIGCONT)\n");
    printf("q : tuer le fils et quitter\n");
    printf("===========\n\n");
    
    while (1) {
        printf("Votre choix : ");
        scanf(" %c", &choix);  // L'espace avant %c ignore les caractères blancs
        
        switch (choix) {
            case 's':
                printf("Envoi de SIGSTOP au fils (PID=%d)...\n", pid_fils);
                if (kill(pid_fils, SIGSTOP) == -1) {
                    perror("Erreur lors de l'envoi de SIGSTOP");
                } else {
                    printf("Fils endormi.\n");
                }
                break;
                
            case 'r':
                printf("Envoi de SIGCONT au fils (PID=%d)...\n", pid_fils);
                if (kill(pid_fils, SIGCONT) == -1) {
                    perror("Erreur lors de l'envoi de SIGCONT");
                } else {
                    printf("Fils réveillé.\n");
                }
                break;
                
            case 'q':
                printf("Envoi de SIGTERM au fils (PID=%d)...\n", pid_fils);
                if (kill(pid_fils, SIGTERM) == -1) {
                    perror("Erreur lors de l'envoi de SIGTERM");
                } else {
                    // Attendre que le fils se termine proprement
                    int status;
                    waitpid(pid_fils, &status, 0);
                    printf("Fils terminé.\n");
                }
                printf("Arrêt du père. Au revoir !\n");
                return 0;
                
            default:
                printf("Choix invalide. Utilisez 's', 'r' ou 'q'.\n");
                break;
        }
        printf("\n");
    }
    
    return 0;
}