#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

// Structure pour passer les paramètres au thread
typedef struct {
    int taille;
    int *tableau;
} ParametresThread;

// Fonction exécutée par le thread
void* creer_tableau_aleatoire(void* arg) {
    ParametresThread *params = (ParametresThread*)arg;
    int taille = params->taille;
    
    // Allocation dynamique du tableau
    int *tableau = (int*)malloc(taille * sizeof(int));
    if (tableau == NULL) {
        printf("Thread : Erreur d'allocation mémoire\n");
        return NULL;
    }
    
    // Initialisation avec des valeurs aléatoires entre 0 et 99
    printf("Thread : Création du tableau de %d éléments\n", taille);
    for (int i = 0; i < taille; i++) {
        tableau[i] = rand() % 100;
    }
    
    // Stockage du pointeur dans la structure
    params->tableau = tableau;
    
    return tableau;  // Retourne directement le tableau
}

int main() {
    pthread_t thread_id;
    ParametresThread params;
    int *tableau_recu;
    
    // Initialisation du générateur aléatoire
    srand(time(NULL));
    
    // Demande la taille du tableau
    printf("Entrez la taille du tableau : ");
    scanf("%d", &params.taille);
    
    if (params.taille <= 0) {
        printf("Taille invalide\n");
        return 1;
    }
    
    // Création du thread
    printf("Main : Création du thread\n");
    if (pthread_create(&thread_id, NULL, creer_tableau_aleatoire, &params) != 0) {
        perror("Erreur création thread");
        exit(EXIT_FAILURE);
    }
    
    // Attente du thread et récupération de la valeur de retour
    if (pthread_join(thread_id, (void**)&tableau_recu) != 0) {
        perror("Erreur pthread_join");
        exit(EXIT_FAILURE);
    }
    
    // Affichage du tableau reçu
    printf("\nMain : Tableau reçu du thread :\n");
    printf("Main : ");
    for (int i = 0; i < params.taille; i++) {
        printf("%d ", tableau_recu[i]);
    }
    printf("\n");
    
    // Libération de la mémoire
    free(tableau_recu);
    
    printf("Main : Programme terminé\n");
    
    return 0;
}