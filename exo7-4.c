#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <setjmp.h>

int *tab = NULL;
int n;
sigjmp_buf env;
int resaisir = 0;

// Gestionnaire de signal pour l'erreur de segmentation
void gestionnaire_segmentation(int sig) {
    printf("\n⚠️  Erreur de segmentation ! L'indice que vous avez saisi est invalide.\n");
    printf("   Veuillez ressaisir un indice valide (0 à %d).\n", n-1);
    resaisir = 1;
    siglongjmp(env, 1);  // Retourner au point de sauvegarde
}

int main() {
    struct sigaction sa;
    
    // Installation du gestionnaire pour SIGSEGV
    sa.sa_handler = gestionnaire_segmentation;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;  // Redémarrer les fonctions interrompues
    if (sigaction(SIGSEGV, &sa, NULL) == -1) {
        perror("Erreur d'installation du gestionnaire SIGSEGV");
        return 1;
    }
    
    // Saisie du nombre d'éléments
    printf("Entrez le nombre d'éléments du tableau : ");
    scanf("%d", &n);
    
    // Allocation dynamique du tableau
    tab = (int*)malloc(n * sizeof(int));
    if (tab == NULL) {
        printf("Erreur d'allocation mémoire !\n");
        return 1;
    }
    
    // Saisie des valeurs du tableau
    printf("\nSaisie des %d éléments :\n", n);
    for (int i = 0; i < n; i++) {
        printf("tab[%d] = ", i);
        scanf("%d", &tab[i]);
    }
    
    // Affichage du tableau saisi
    printf("\nTableau saisi :\n");
    for (int i = 0; i < n; i++) {
        printf("tab[%d] = %d\n", i, tab[i]);
    }
    
    // Recherche d'éléments avec gestion d'erreur de segmentation
    int i;
    int valeur;
    
    printf("\n=== Accès aux éléments du tableau ===\n");
    printf("Le tableau contient des indices de 0 à %d\n", n-1);
    
    do {
        resaisir = 0;
        
        // Point de retour en cas d'erreur de segmentation
        if (sigsetjmp(env, 1) == 0) {
            // Première exécution ou retour normal
            if (!resaisir) {
                printf("\nEntrez l'indice à afficher (ou -1 pour quitter) : ");
                scanf("%d", &i);
                
                if (i == -1) {
                    break;
                }
            }
            
            // Tentative d'accès au tableau (peut générer une erreur de segmentation)
            valeur = tab[i];
            
            // Si on arrive ici, pas d'erreur
            printf("tab[%d] = %d\n", i, valeur);
            
        } else {
            // Retour après une erreur de segmentation
            // La boucle continue pour ressaisir l'indice
            continue;
        }
        
    } while (i != -1);
    
    printf("\nAu revoir !\n");
    
    // Libération de la mémoire
    free(tab);
    
    return 0;
}