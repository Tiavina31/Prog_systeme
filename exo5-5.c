#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

// Variables globales
int compteur = 0;
int limite = 0;
int programme_actif = 1;

// Mutex pour protéger l'accès au compteur
pthread_mutex_t mutex_compteur = PTHREAD_MUTEX_INITIALIZER;

// Fonction pour générer un temps aléatoire entre min et max secondes
int temps_aleatoire(int min, int max) {
    return (rand() % (max - min + 1)) + min;
}

// Thread 1 : Incrémente le compteur avec un délai aléatoire
void* thread_incrementeur(void* arg) {
    while(1) {
        // Générer un temps d'attente aléatoire entre 1 et 5 secondes
        int attente = temps_aleatoire(1, 5);
        
        // Attendre le temps aléatoire
        sleep(attente);
        
        // Protéger l'accès au compteur
        pthread_mutex_lock(&mutex_compteur);
        
        // Vérifier si on n'a pas déjà atteint la limite
        if(compteur < limite) {
            compteur++;
            printf("[INC] Compteur incrémenté à %d (attente: %d sec)\n", compteur, attente);
            
            // Vérifier si on a atteint la limite
            if(compteur >= limite) {
                printf("[INC] *** LIMITE ATTEINTE ! (%d) ***\n", compteur);
                programme_actif = 0;
                pthread_mutex_unlock(&mutex_compteur);
                break;
            }
        } else {
            programme_actif = 0;
            pthread_mutex_unlock(&mutex_compteur);
            break;
        }
        
        pthread_mutex_unlock(&mutex_compteur);
    }
    
    return NULL;
}

// Thread 2 : Affiche la valeur du compteur toutes les 2 secondes
void* thread_afficheur(void* arg) {
    while(1) {
        // Attendre 2 secondes
        sleep(2);
        
        // Protéger l'accès au compteur pour la lecture
        pthread_mutex_lock(&mutex_compteur);
        
        if(programme_actif) {
            printf("[AFF] --- Valeur actuelle du compteur : %d ---\n", compteur);
        }
        
        // Vérifier si le programme doit se terminer
        if(!programme_actif || compteur >= limite) {
            pthread_mutex_unlock(&mutex_compteur);
            break;
        }
        
        pthread_mutex_unlock(&mutex_compteur);
    }
    
    return NULL;
}

int main(int argc, char *argv[]) {
    pthread_t thread_inc, thread_aff;
    
    // Vérifier les arguments
    if(argc != 2) {
        printf("Usage: %s <valeur_limite>\n", argv[0]);
        printf("Exemple: %s 10\n", argv[1]);
        return 1;
    }
    
    // Récupérer la valeur limite
    limite = atoi(argv[1]);
    if(limite <= 0) {
        printf("Erreur: La valeur limite doit être positive\n");
        return 1;
    }
    
    // Initialiser le générateur aléatoire
    srand(time(NULL));
    
    printf("=== DÉBUT DU PROGRAMME ===\n");
    printf("Valeur limite : %d\n", limite);
    printf("Le compteur sera incrémenté avec des délais aléatoires (1-5 sec)\n");
    printf("L'affichage se fait toutes les 2 secondes\n\n");
    
    // Créer le thread incrémenteur
    if(pthread_create(&thread_inc, NULL, thread_incrementeur, NULL) != 0) {
        printf("Erreur lors de la création du thread incrémenteur\n");
        return 1;
    }
    
    // Créer le thread afficheur
    if(pthread_create(&thread_aff, NULL, thread_afficheur, NULL) != 0) {
        printf("Erreur lors de la création du thread afficheur\n");
        return 1;
    }
    
    // Attendre la fin des threads
    pthread_join(thread_inc, NULL);
    pthread_join(thread_aff, NULL);
    
    printf("\n=== FIN DU PROGRAMME ===\n");
    printf("Valeur finale du compteur : %d\n", compteur);
    
    // Détruire le mutex
    pthread_mutex_destroy(&mutex_compteur);
    
    return 0;
}