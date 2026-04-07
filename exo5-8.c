#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

// Sémaphores pour la synchronisation
sem_t sem_T1;  // Signal que T1 a terminé
sem_t sem_T2;  // Signal que T2 a terminé

// Compteurs d'itérations
int iterations_T1 = 0;
int iterations_T2 = 0;

// Fonction pour générer un temps aléatoire entre min et max secondes
int temps_aleatoire(int min_sec, int max_sec) {
    return (rand() % (max_sec - min_sec + 1)) + min_sec;
}

// Thread T1 : traitement fixe de 2 secondes
void* thread_T1(void* arg) {
    for(int i = 1; i <= 10; i++) {
        printf("[T1] Début de l'itération %d\n", i);
        
        // Traitement qui dure 2 secondes
        sleep(2);
        iterations_T1++;
        
        printf("[T1] Fin du traitement de l'itération %d (durée: 2 sec)\n", i);
        
        // Signaler à T2 que T1 a terminé
        sem_post(&sem_T1);
        
        // Attendre que T2 ait terminé
        printf("[T1] Attente de T2...\n");
        sem_wait(&sem_T2);
        
        printf("[T1] Rendez-vous accompli pour l'itération %d\n\n", i);
    }
    
    return NULL;
}

// Thread T2 : traitement aléatoire entre 4 et 9 secondes
void* thread_T2(void* arg) {
    for(int i = 1; i <= 10; i++) {
        int duree = temps_aleatoire(4, 9);
        
        printf("[T2] Début de l'itération %d (durée prévue: %d sec)\n", i, duree);
        
        // Traitement avec durée aléatoire
        sleep(duree);
        iterations_T2++;
        
        printf("[T2] Fin du traitement de l'itération %d (durée réelle: %d sec)\n", i, duree);
        
        // Signaler à T1 que T2 a terminé
        sem_post(&sem_T2);
        
        // Attendre que T1 ait terminé
        printf("[T2] Attente de T1...\n");
        sem_wait(&sem_T1);
        
        printf("[T2] Rendez-vous accompli pour l'itération %d\n\n", i);
    }
    
    return NULL;
}

int main() {
    pthread_t t1, t2;
    
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║         RENDEZ-VOUS ENTRE 2 THREADS AVEC SÉMAPHORES            ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");
    
    // Initialiser les sémaphores (valeur initiale = 0)
    sem_init(&sem_T1, 0, 0);
    sem_init(&sem_T2, 0, 0);
    
    // Initialiser le générateur aléatoire
    srand(time(NULL));
    
    printf("Configuration :\n");
    printf("  • Nombre d'itérations : 10\n");
    printf("  • T1 : traitement fixe de 2 secondes\n");
    printf("  • T2 : traitement aléatoire entre 4 et 9 secondes\n");
    printf("  • Synchronisation : rendez-vous à chaque itération\n\n");
    
    // Créer les threads
    if(pthread_create(&t1, NULL, thread_T1, NULL) != 0) {
        printf("Erreur lors de la création de T1\n");
        return 1;
    }
    
    if(pthread_create(&t2, NULL, thread_T2, NULL) != 0) {
        printf("Erreur lors de la création de T2\n");
        return 1;
    }
    
    // Attendre la fin des threads
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║                     RÉSULTATS FINAUX                          ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    printf("Itérations T1 : %d\n", iterations_T1);
    printf("Itérations T2 : %d\n", iterations_T2);
    printf("Rendez-vous réussis : %d\n", (iterations_T1 + iterations_T2) / 2);
    
    // Détruire les sémaphores
    sem_destroy(&sem_T1);
    sem_destroy(&sem_T2);
    
    return 0;
}