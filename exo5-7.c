#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <math.h>

// Variables globales
int compteur_iterations = 0;  // Compteur global d'itérations
double u = 1.0;               // Variable globale u initialisée à 1
int programme_actif = 1;      // Flag pour contrôler l'exécution

// Mutex pour protéger l'accès aux variables globales
pthread_mutex_t mutex_global = PTHREAD_MUTEX_INITIALIZER;

// Fonction pour générer un temps aléatoire entre min et max secondes
int temps_aleatoire(int min_sec, int max_sec) {
    return (rand() % (max_sec - min_sec + 1)) + min_sec;
}

// Fonction f1(x) = (x-1)² / 4
double f1(double x) {
    return pow(x - 1, 2) / 4.0;
}

// Fonction f2(x) = (x-2)² / 6
double f2(double x) {
    return pow(x - 2, 2) / 6.0;
}

// Thread T1 : applique f1 et incrémente le compteur
void* thread_T1(void* arg) {
    int iterations_locales = 0;
    
    while(programme_actif) {
        // Attendre un temps aléatoire entre 1 et 5 secondes
        int attente = temps_aleatoire(1, 5);
        
        // Protéger l'accès aux variables globales
        pthread_mutex_lock(&mutex_global);
        
        // Incrémenter le compteur
        compteur_iterations++;
        iterations_locales++;
        
        // Appliquer f1 à u
        double ancienne_valeur = u;
        u = f1(u);
        
        printf("\n[T1] Itération #%d (globale #%d)\n", iterations_locales, compteur_iterations);
        printf("     u = %.6f -> %.6f (f1 appliquée)\n", ancienne_valeur, u);
        printf("     Prochaine itération dans %d secondes\n", attente);
        
        pthread_mutex_unlock(&mutex_global);
        
        // Attendre avant la prochaine itération
        sleep(attente);
    }
    
    printf("[T1] Terminé après %d itérations locales\n", iterations_locales);
    return NULL;
}

// Thread T2 : applique f2 et incrémente le compteur
void* thread_T2(void* arg) {
    int iterations_locales = 0;
    
    while(programme_actif) {
        // Attendre un temps aléatoire entre 1 et 5 secondes
        int attente = temps_aleatoire(1, 5);
        
        // Protéger l'accès aux variables globales
        pthread_mutex_lock(&mutex_global);
        
        // Incrémenter le compteur
        compteur_iterations++;
        iterations_locales++;
        
        // Appliquer f2 à u
        double ancienne_valeur = u;
        u = f2(u);
        
        printf("\n[T2] Itération #%d (globale #%d)\n", iterations_locales, compteur_iterations);
        printf("     u = %.6f -> %.6f (f2 appliquée)\n", ancienne_valeur, u);
        printf("     Prochaine itération dans %d secondes\n", attente);
        
        pthread_mutex_unlock(&mutex_global);
        
        // Attendre avant la prochaine itération
        sleep(attente);
    }
    
    printf("[T2] Terminé après %d itérations locales\n", iterations_locales);
    return NULL;
}

// Fonction pour surveiller l'entrée utilisateur (optionnelle)
void* thread_surveillance(void* arg) {
    char c;
    while(1) {
        if(read(STDIN_FILENO, &c, 1) > 0) {
            if(c == 'q' || c == 'Q') {
                printf("\n=== ARRÊT DEMANDÉ PAR L'UTILISATEUR ===\n");
                programme_actif = 0;
                break;
            }
        }
        usleep(100000); // Vérifier toutes les 100ms
    }
    return NULL;
}

int main() {
    pthread_t t1, t2, thread_surv;
    
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║           PROGRAMME MULTI-THREAD AVEC FONCTIONS f1 ET f2       ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");
    
    // Initialiser le générateur aléatoire
    srand(time(NULL));
    
    // Afficher les fonctions
    printf("Fonctions appliquées :\n");
    printf("  • f1(x) = (x-1)² / 4\n");
    printf("  • f2(x) = (x-2)² / 6\n\n");
    
    printf("Valeur initiale : u = %.6f\n\n", u);
    
    // Créer les threads
    printf("Création des threads...\n");
    if(pthread_create(&t1, NULL, thread_T1, NULL) != 0) {
        printf("Erreur lors de la création du thread T1\n");
        return 1;
    }
    
    if(pthread_create(&t2, NULL, thread_T2, NULL) != 0) {
        printf("Erreur lors de la création du thread T2\n");
        return 1;
    }
    
    // Thread optionnel pour surveiller l'entrée utilisateur
    if(pthread_create(&thread_surv, NULL, thread_surveillance, NULL) != 0) {
        printf("Attention: Impossible de créer le thread de surveillance\n");
    }
    
    printf("✓ Threads créés avec succès\n");
    printf("  • T1 applique f1 et attend 1-5 secondes entre chaque itération\n");
    printf("  • T2 applique f2 et attend 1-5 secondes entre chaque itération\n");
    printf("  • Les accès à u et au compteur sont protégés par un mutex\n");
    printf("  • Appuyez sur 'q' puis Entrée pour arrêter le programme\n\n");
    
    printf("=== DÉBUT DE L'EXÉCUTION ===\n");
    
    // Attendre que l'utilisateur arrête le programme
    while(programme_actif) {
        sleep(1);
    }
    
    // Attendre la fin des threads
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║                       RÉSULTATS FINAUX                         ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    printf("Nombre total d'itérations : %d\n", compteur_iterations);
    printf("Valeur finale de u : %.6f\n", u);
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║                        FIN DU PROGRAMME                        ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    // Détruire le mutex
    pthread_mutex_destroy(&mutex_global);
    
    return 0;
}