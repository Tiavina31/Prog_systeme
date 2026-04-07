#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <string.h>

#define NB_FILS 5

// Structure pour stocker les informations des fils
typedef struct {
    pid_t pid;
    int numero;
    int actif;      // 1 = actif, 0 = terminé
    int endormi;    // 1 = endormi, 0 = réveillé
} ProcessusFils;

ProcessusFils fils[NB_FILS];

// Fonction exécutée par chaque fils
void fonction_fils(int num_fils) {
    long long compteur = 0;
    
    printf("FILS %d (PID=%d) : Je suis né !\n", num_fils, getpid());
    
    while (1) {
        compteur++;
        // Affichage périodique pour montrer l'activité
        if (compteur % 50000000 == 0) {
            printf("FILS %d (PID=%d) : %lld millions d'opérations\n", 
                   num_fils, getpid(), compteur / 1000000);
        }
    }
}

// Fonction pour afficher l'état de tous les fils
void afficher_etat_fils() {
    printf("\n=== ÉTAT DES FILS ===\n");
    for (int i = 0; i < NB_FILS; i++) {
        if (fils[i].actif) {
            // Vérifier l'état réel du processus
            int etat = kill(fils[i].pid, 0);
            if (etat == -1) {
                printf("FILS %d : PID=%d - TERMINÉ\n", i+1, fils[i].pid);
                fils[i].actif = 0;
            } else {
                printf("FILS %d : PID=%d - %s\n", i+1, fils[i].pid, 
                       fils[i].endormi ? "ENDORMI" : "ACTIF");
            }
        } else {
            printf("FILS %d : TERMINÉ\n", i+1);
        }
    }
    printf("====================\n\n");
}

// Fonction pour endormir un fils
void endormir_fils(int num) {
    if (num < 1 || num > NB_FILS) {
        printf("Numéro de fils invalide (1-%d)\n", NB_FILS);
        return;
    }
    
    if (!fils[num-1].actif) {
        printf("FILS %d est déjà terminé\n", num);
        return;
    }
    
    if (fils[num-1].endormi) {
        printf("FILS %d est déjà endormi\n", num);
        return;
    }
    
    printf("Endormissement du FILS %d (PID=%d)...\n", num, fils[num-1].pid);
    if (kill(fils[num-1].pid, SIGSTOP) == -1) {
        perror("Erreur lors de l'envoi de SIGSTOP");
    } else {
        fils[num-1].endormi = 1;
        printf("✓ FILS %d endormi\n", num);
    }
}

// Fonction pour réveiller un fils
void reveiller_fils(int num) {
    if (num < 1 || num > NB_FILS) {
        printf("Numéro de fils invalide (1-%d)\n", NB_FILS);
        return;
    }
    
    if (!fils[num-1].actif) {
        printf("FILS %d est terminé, impossible de le réveiller\n", num);
        return;
    }
    
    if (!fils[num-1].endormi) {
        printf("FILS %d n'est pas endormi\n", num);
        return;
    }
    
    printf("Réveil du FILS %d (PID=%d)...\n", num, fils[num-1].pid);
    if (kill(fils[num-1].pid, SIGCONT) == -1) {
        perror("Erreur lors de l'envoi de SIGCONT");
    } else {
        fils[num-1].endormi = 0;
        printf("✓ FILS %d réveillé\n", num);
    }
}

// Fonction pour terminer un fils
void terminer_fils(int num) {
    if (num < 1 || num > NB_FILS) {
        printf("Numéro de fils invalide (1-%d)\n", NB_FILS);
        return;
    }
    
    if (!fils[num-1].actif) {
        printf("FILS %d est déjà terminé\n", num);
        return;
    }
    
    printf("Terminaison du FILS %d (PID=%d)...\n", num, fils[num-1].pid);
    if (kill(fils[num-1].pid, SIGTERM) == -1) {
        perror("Erreur lors de l'envoi de SIGTERM");
    } else {
        int status;
        waitpid(fils[num-1].pid, &status, 0);
        fils[num-1].actif = 0;
        fils[num-1].endormi = 0;
        printf("✓ FILS %d terminé\n", num);
    }
}

// Fonction pour terminer tous les fils restants avant de quitter
void terminer_tous_les_fils() {
    printf("\nTerminaison de tous les fils...\n");
    for (int i = 0; i < NB_FILS; i++) {
        if (fils[i].actif) {
            terminer_fils(i+1);
        }
    }
}

int main() {
    pid_t pid;
    
    printf("=== PROGRAMME DE CONTRÔLE DE 5 PROCESSUS FILS ===\n");
    printf("PID du père : %d\n\n", getpid());
    
    // Création des 5 processus fils
    for (int i = 0; i < NB_FILS; i++) {
        pid = fork();
        
        if (pid == -1) {
            perror("Erreur lors du fork");
            terminer_tous_les_fils();
            return 1;
        }
        
        if (pid == 0) {
            // Code du fils
            fonction_fils(i+1);
            exit(0);
        } else {
            // Code du père : enregistrement du PID du fils
            fils[i].pid = pid;
            fils[i].numero = i+1;
            fils[i].actif = 1;
            fils[i].endormi = 0;
        }
    }
    
    // Petit délai pour permettre l'affichage initial des fils
    sleep(1);
    printf("\n");
    
    // Menu interactif pour le père
    int choix;
    int num_fils;
    
    while (1) {
        printf("\n╔══════════════════════════════════════════════════╗\n");
        printf("║                    MENU PRINCIPAL                ║\n");
        printf("╠══════════════════════════════════════════════════╣\n");
        printf("║  1 → Endormir un fils (SIGSTOP)                  ║\n");
        printf("║  2 → Réveiller un fils (SIGCONT)                 ║\n");
        printf("║  3 → Terminer un fils (SIGTERM)                  ║\n");
        printf("║  4 → Afficher l'état de tous les fils            ║\n");
        printf("║  5 → Quitter (termine tous les fils)             ║\n");
        printf("╚══════════════════════════════════════════════════╝\n");
        printf("Votre choix : ");
        
        scanf("%d", &choix);
        
        switch (choix) {
            case 1:  // Endormir un fils
                printf("Quel fils voulez-vous endormir (1-%d) ? ", NB_FILS);
                scanf("%d", &num_fils);
                endormir_fils(num_fils);
                break;
                
            case 2:  // Réveiller un fils
                printf("Quel fils voulez-vous réveiller (1-%d) ? ", NB_FILS);
                scanf("%d", &num_fils);
                reveiller_fils(num_fils);
                break;
                
            case 3:  // Terminer un fils
                printf("Quel fils voulez-vous terminer (1-%d) ? ", NB_FILS);
                scanf("%d", &num_fils);
                terminer_fils(num_fils);
                break;
                
            case 4:  // Afficher l'état
                afficher_etat_fils();
                break;
                
            case 5:  // Quitter
                terminer_tous_les_fils();
                printf("\nAu revoir !\n");
                return 0;
                
            default:
                printf("Choix invalide ! Veuillez entrer un nombre entre 1 et 5.\n");
                break;
        }
    }
    
    return 0;
}