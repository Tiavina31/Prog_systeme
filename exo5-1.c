#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

// Structure pour passer plusieurs paramètres au thread
typedef struct {
    int *tableau;
    int taille;
} ParametresThread;

// Fonction exécutée par le thread
void* afficher_tableau(void* arg) {
    // Récupération des paramètres
    ParametresThread *params = (ParametresThread*)arg;
    
    printf("Thread : Affichage du tableau d'entiers\n");
    printf("Thread : ");
    for (int i = 0; i < params->taille; i++) {
        printf("%d ", params->tableau[i]);
    }
    printf("\n");
    
    return NULL;
}

int main() {
    pthread_t thread_id;
    
    // Création d'un tableau d'entiers
    int tableau[] = {10, 20, 30, 40, 50, 60, 70};
    int taille = sizeof(tableau) / sizeof(tableau[0]);
    
    // Préparation des paramètres pour le thread
    ParametresThread params;
    params.tableau = tableau;
    params.taille = taille;
    
    printf("Main : Création du thread\n");
    
    // Création du thread
    if (pthread_create(&thread_id, NULL, afficher_tableau, &params) != 0) {
        perror("Erreur création du thread");
        exit(EXIT_FAILURE);
    }
    
    // Attente de la fin du thread
    if (pthread_join(thread_id, NULL) != 0) {
        perror("Erreur pthread_join");
        exit(EXIT_FAILURE);
    }
    
    printf("Main : Thread terminé\n");
    
    return 0;
}