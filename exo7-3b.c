#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>

#define NB_FILS 5

pid_t pids[NB_FILS];
int actif[NB_FILS];
int endormi[NB_FILS];

// Gestionnaire pour le père
void pere_sig_handler(int sig) {
    printf("\n⚠️  Le processus père (PID=%d) a reçu le signal %d\n", getpid(), sig);
    printf("⚠️  Le père va terminer tous ses fils avant de mourir...\n");
    
    // Terminer tous les fils
    for (int i = 0; i < NB_FILS; i++) {
        if (actif[i]) {
            kill(pids[i], SIGTERM);
        }
    }
    
    printf("👋 Père terminé.\n");
    exit(0);
}

// Gestionnaire pour les fils
void fils_sig_handler(int sig) {
    if (sig == SIGTERM) {
        printf("💀 FILS (PID=%d) : Je suis tué par SIGTERM ! Au revoir !\n", getpid());
        exit(0);
    }
}

void fonction_fils(int num) {
    // Installation du gestionnaire pour SIGTERM
    signal(SIGTERM, fils_sig_handler);
    
    printf("🌸 FILS %d (PID=%d) : Je commence mon travail\n", num, getpid());
    
    long long compteur = 0;
    while (1) {
        compteur++;
        if (compteur % 100000000 == 0) {
            printf("FILS %d : %lld millions d'opérations\n", num, compteur/1000000);
        }
    }
}

void afficher_etat() {
    printf("\n=== ÉTAT DES FILS ===\n");
    for (int i = 0; i < NB_FILS; i++) {
        if (actif[i]) {
            char etat[20];
            if (kill(pids[i], 0) == -1) {
                sprintf(etat, "TERMINÉ");
                actif[i] = 0;
            } else if (endormi[i]) {
                sprintf(etat, "ENDORMI");
            } else {
                sprintf(etat, "ACTIF");
            }
            printf("FILS %d : PID=%d - %s\n", i+1, pids[i], etat);
        } else {
            printf("FILS %d : TERMINÉ\n", i+1);
        }
    }
    printf("==================\n");
}

int main() {
    // Installation du gestionnaire pour le père
    signal(SIGTERM, pere_sig_handler);
    signal(SIGINT, pere_sig_handler);
    
    printf("=== PÈRE : PID=%d ===\n", getpid());
    printf("(Vous pouvez tuer ce père depuis un autre terminal avec 'kill -TERM %d')\n\n", getpid());
    
    // Création des fils
    for (int i = 0; i < NB_FILS; i++) {
        pid_t pid = fork();
        
        if (pid == 0) {
            fonction_fils(i+1);
            exit(0);
        } else {
            pids[i] = pid;
            actif[i] = 1;
            endormi[i] = 0;
        }
    }
    
    sleep(1);
    printf("\n✅ 5 fils créés !\n");
    
    int choix, num;
    
    while (1) {
        printf("\n--- MENU ---\n");
        printf("1. Endormir un fils\n");
        printf("2. Réveiller un fils\n");
        printf("3. Terminer un fils\n");
        printf("4. Afficher état\n");
        printf("5. Quitter\n");
        printf("Choix : ");
        scanf("%d", &choix);
        
        switch (choix) {
            case 1:
                printf("Numéro du fils (1-5) : ");
                scanf("%d", &num);
                if (num >= 1 && num <= NB_FILS && actif[num-1] && !endormi[num-1]) {
                    printf("😴 Envoi de SIGSTOP au fils %d\n", num);
                    kill(pids[num-1], SIGSTOP);
                    endormi[num-1] = 1;
                    printf("✅ Fils %d endormi\n", num);
                } else {
                    printf("❌ Impossible d'endormir ce fils\n");
                }
                break;
                
            case 2:
                printf("Numéro du fils (1-5) : ");
                scanf("%d", &num);
                if (num >= 1 && num <= NB_FILS && actif[num-1] && endormi[num-1]) {
                    printf("⏰ Envoi de SIGCONT au fils %d\n", num);
                    kill(pids[num-1], SIGCONT);
                    endormi[num-1] = 0;
                    printf("✅ Fils %d réveillé\n", num);
                } else {
                    printf("❌ Impossible de réveiller ce fils\n");
                }
                break;
                
            case 3:
                printf("Numéro du fils (1-5) : ");
                scanf("%d", &num);
                if (num >= 1 && num <= NB_FILS && actif[num-1]) {
                    printf("🔪 Envoi de SIGTERM au fils %d\n", num);
                    kill(pids[num-1], SIGTERM);
                    int status;
                    waitpid(pids[num-1], &status, 0);
                    actif[num-1] = 0;
                    printf("✅ Fils %d terminé\n", num);
                } else {
                    printf("❌ Ce fils est déjà terminé\n");
                }
                break;
                
            case 4:
                afficher_etat();
                break;
                
            case 5:
                printf("🧹 Terminaison de tous les fils...\n");
                for (int i = 0; i < NB_FILS; i++) {
                    if (actif[i]) {
                        kill(pids[i], SIGTERM);
                        waitpid(pids[i], NULL, 0);
                    }
                }
                printf("👋 Au revoir !\n");
                return 0;
        }
    }
    
    return 0;
}