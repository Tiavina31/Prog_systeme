#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

// Structure TypeTableau
typedef struct {
    int *tableau;      // Tableau d'entiers
    int nb_elements;   // Nombre d'éléments
    int x;             // Entier x
} TypeTableau;

// Structure pour passer des paramètres au thread de recherche
typedef struct {
    TypeTableau *data;
    int resultat;
} ThreadRechercheParams;

// Fonction du thread qui initialise le tableau
void* initialiser_tableau(void* arg) {
    TypeTableau *data = (TypeTableau*)arg;
    
    // Initialiser le générateur de nombres aléatoires
    srand(time(NULL));
    
    // Remplir le tableau avec des valeurs aléatoires entre 0 et 99
    for(int i = 0; i < data->nb_elements; i++) {
        data->tableau[i] = rand() % 100;
    }
    
    printf("Tableau initialisé avec %d éléments aléatoires\n", data->nb_elements);
    printf("Contenu du tableau : ");
    for(int i = 0; i < data->nb_elements; i++) {
        printf("%d ", data->tableau[i]);
    }
    printf("\n");
    
    return NULL;
}

// Fonction du thread qui recherche x dans le tableau
void* rechercher_x(void* arg) {
    ThreadRechercheParams *params = (ThreadRechercheParams*)arg;
    TypeTableau *data = params->data;
    
    printf("Recherche de l'élément %d dans le tableau...\n", data->x);
    
    params->resultat = 0; // Initialiser à 0 (non trouvé)
    
    // Rechercher x dans le tableau
    for(int i = 0; i < data->nb_elements; i++) {
        if(data->tableau[i] == data->x) {
            params->resultat = 1; // Trouvé
            break;
        }
    }
    
    return NULL;
}

int main(int argc, char *argv[]) {
    pthread_t thread_init, thread_recherche;
    int nb_elements;
    TypeTableau data;
    ThreadRechercheParams recherche_params;
    
    // Vérifier les arguments
    if(argc != 2) {
        printf("Usage: %s <nombre_d_elements>\n", argv[0]);
        return 1;
    }
    
    // Récupérer le nombre d'éléments
    nb_elements = atoi(argv[1]);
    if(nb_elements <= 0) {
        printf("Le nombre d'éléments doit être positif\n");
        return 1;
    }
    
    // Initialiser la structure
    data.nb_elements = nb_elements;
    data.tableau = (int*)malloc(nb_elements * sizeof(int));
    if(data.tableau == NULL) {
        printf("Erreur d'allocation mémoire\n");
        return 1;
    }
    
    printf("=== DÉBUT DU PROGRAMME ===\n");
    
    // Créer le thread pour initialiser le tableau
    if(pthread_create(&thread_init, NULL, initialiser_tableau, &data) != 0) {
        printf("Erreur lors de la création du thread d'initialisation\n");
        free(data.tableau);
        return 1;
    }
    
    // Pendant que le tableau se remplit, le thread principal lit x
    printf("Veuillez entrer la valeur de x (entier) : ");
    scanf("%d", &data.x);
    
    // Attendre que l'initialisation du tableau soit terminée
    pthread_join(thread_init, NULL);
    printf("Initialisation du tableau terminée.\n");
    
    // Préparer les paramètres pour le thread de recherche
    recherche_params.data = &data;
    recherche_params.resultat = 0;
    
    // Créer le thread pour rechercher x
    if(pthread_create(&thread_recherche, NULL, rechercher_x, &recherche_params) != 0) {
        printf("Erreur lors de la création du thread de recherche\n");
        free(data.tableau);
        return 1;
    }
    
    // Attendre la fin de la recherche
    pthread_join(thread_recherche, NULL);
    
    // Afficher le résultat
    printf("\n=== RÉSULTAT ===\n");
    if(recherche_params.resultat == 1) {
        printf("L'élément %d est présent dans le tableau (RÉPONSE : 1)\n", data.x);
    } else {
        printf("L'élément %d n'est pas présent dans le tableau (RÉPONSE : 0)\n", data.x);
    }
    
    // Libérer la mémoire
    free(data.tableau);
    
    printf("=== FIN DU PROGRAMME ===\n");
    return 0;
}