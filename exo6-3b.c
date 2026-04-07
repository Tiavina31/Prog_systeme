#include <stdio.h>
#include <stdlib.h>

int main() {
    char nomFichier[256];
    
    // Saisie du nom du fichier
    printf("Entrez le nom du fichier binaire à charger : ");
    scanf("%255s", nomFichier);
    
    // Ouverture du fichier en mode lecture binaire
    FILE *fichier = fopen(nomFichier, "rb");
    if (fichier == NULL) {
        printf("Erreur : impossible d'ouvrir le fichier '%s'\n", nomFichier);
        return 1;
    }
    
    // Déterminer la taille du fichier
    fseek(fichier, 0, SEEK_END);  // Se déplacer à la fin du fichier
    long tailleFichier = ftell(fichier);  // Position courante = taille du fichier
    rewind(fichier);  // Revenir au début du fichier
    
    // Calculer le nombre d'entiers (chaque entier fait sizeof(int) octets)
    if (tailleFichier % sizeof(int) != 0) {
        printf("Erreur : la taille du fichier (%ld octets) n'est pas un multiple de %zu\n", 
               tailleFichier, sizeof(int));
        fclose(fichier);
        return 1;
    }
    
    int n = tailleFichier / sizeof(int);
    printf("Le fichier contient %d entier(s)\n", n);
    
    // Allocation dynamique du tableau
    int *tableau = (int*)malloc(n * sizeof(int));
    if (tableau == NULL) {
        printf("Erreur : allocation mémoire impossible pour %d entiers\n", n);
        fclose(fichier);
        return 1;
    }
    
    // Lecture des données
    size_t lus = fread(tableau, sizeof(int), n, fichier);
    if (lus != n) {
        printf("Erreur : lecture incomplète (lus %zu sur %d)\n", lus, n);
        free(tableau);
        fclose(fichier);
        return 1;
    }
    
    fclose(fichier);
    
    // Affichage du tableau chargé
    printf("\nTableau chargé avec succès :\n");
    for (int i = 0; i < n; i++) {
        printf("tableau[%d] = %d\n", i, tableau[i]);
    }
    
    // Optionnel : afficher quelques statistiques
    if (n > 0) {
        int min = tableau[0], max = tableau[0], somme = 0;
        for (int i = 0; i < n; i++) {
            if (tableau[i] < min) min = tableau[i];
            if (tableau[i] > max) max = tableau[i];
            somme += tableau[i];
        }
        printf("\nStatistiques :\n");
        printf("Minimum : %d\n", min);
        printf("Maximum : %d\n", max);
        printf("Somme : %d\n", somme);
        printf("Moyenne : %.2f\n", (float)somme / n);
    }
    
    // Libération de la mémoire
    free(tableau);
    
    return 0;
}