#include <stdio.h>
#include <stdlib.h>

int main() {
    int n;
    
    printf("Entrez le nombre d'éléments : ");
    scanf("%d", &n);
    
    int *tableau = (int*)malloc(n * sizeof(int));
    if (tableau == NULL) {
        printf("Erreur d'allocation\n");
        return 1;
    }
    
    printf("Entrez %d entiers :\n", n);
    for (int i = 0; i < n; i++) {
        printf("Élément %d : ", i + 1);
        scanf("%d", &tableau[i]);
    }
    
    FILE *fichier = fopen("tableau.bin", "wb");
    if (fichier == NULL) {
        printf("Erreur d'ouverture du fichier\n");
        free(tableau);
        return 1;
    }
    
    fwrite(&n, sizeof(int), 1, fichier);
    fwrite(tableau, sizeof(int), n, fichier);
    
    fclose(fichier);
    
    // Sous Unix/Linux, vous pouvez changer les permissions après création
    #ifdef __unix__
    chmod("tableau.bin", 0664);  // rw-rw-r--
    printf("Permissions définies : écriture pour le groupe, lecture pour les autres\n");
    #endif
    
    printf("Tableau sauvegardé dans 'tableau.bin'\n");
    
    free(tableau);
    return 0;
}