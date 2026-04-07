#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>
#include <errno.h>
#include <libgen.h>

#define TAILLE_MAX_CHEMIN 1024
#define TAILLE_1MO 1048576  // 1 Mo en octets
#define TAILLE_APPROCHEE 1024000  // ~1 Mo (pour "à peu près")

// Structure pour stocker les résultats
typedef struct {
    char chemin[TAILLE_MAX_CHEMIN];
    off_t taille;
    uid_t uid;
    char proprietaire[256];
} FichierInfo;

// Fonction pour obtenir le nom d'utilisateur à partir de l'UID
char* obtenir_nom_utilisateur(uid_t uid) {
    struct passwd *pw = getpwuid(uid);
    if (pw != NULL) {
        return pw->pw_name;
    }
    // Si l'UID n'existe pas, retourner une chaîne avec l'UID
    static char inconnu[32];
    snprintf(inconnu, sizeof(inconnu), "UID_%d", uid);
    return inconnu;
}

// Fonction pour formater la taille en Mo
void formater_taille(off_t taille, char *buffer, size_t size) {
    if (taille >= TAILLE_1MO) {
        snprintf(buffer, size, "%.2f Mo", (double)taille / TAILLE_1MO);
    } else {
        snprintf(buffer, size, "%.0f octets", (double)taille);
    }
}

// Fonction pour afficher une ligne de séparation
void afficher_ligne() {
    printf("┌─────────────────────────────────────────────────────────────────────────────┐\n");
}

void afficher_separateur() {
    printf("├─────────────────────────────────────────────────────────────────────────────┤\n");
}

void afficher_pied() {
    printf("└─────────────────────────────────────────────────────────────────────────────┘\n");
}

// Fonction pour analyser un seul fichier
void analyser_fichier(const char *chemin_complet, const char *nom_fichier, off_t taille_min) {
    struct stat file_stat;
    
    if (stat(chemin_complet, &file_stat) == -1) {
        fprintf(stderr, "  Erreur: Impossible de lire les informations de %s: %s\n", 
                nom_fichier, strerror(errno));
        return;
    }
    
    // Vérifier si c'est un fichier régulier et si sa taille dépasse le seuil
    if (S_ISREG(file_stat.st_mode) && file_stat.st_size >= taille_min) {
        char taille_formatee[32];
        char *proprietaire = obtenir_nom_utilisateur(file_stat.st_uid);
        
        formater_taille(file_stat.st_size, taille_formatee, sizeof(taille_formatee));
        
        printf("│ %-30s │ %-12s │ %-10s │ %-10d │\n",
               nom_fichier,
               taille_formatee,
               proprietaire,
               file_stat.st_uid);
    }
}

// Fonction pour parcourir un répertoire récursivement
void parcourir_repertoire(const char *chemin, off_t taille_min, int recursif, int niveau) {
    DIR *dir;
    struct dirent *entry;
    struct stat path_stat;
    char chemin_complet[TAILLE_MAX_CHEMIN];
    
    // Ouvrir le répertoire
    dir = opendir(chemin);
    if (dir == NULL) {
        fprintf(stderr, "Erreur: Impossible d'ouvrir le répertoire %s: %s\n", 
                chemin, strerror(errno));
        return;
    }
    
    // Parcourir toutes les entrées du répertoire
    while ((entry = readdir(dir)) != NULL) {
        // Ignorer . et ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Construire le chemin complet
        snprintf(chemin_complet, sizeof(chemin_complet), "%s/%s", chemin, entry->d_name);
        
        // Obtenir les informations sur le fichier
        if (stat(chemin_complet, &path_stat) == -1) {
            fprintf(stderr, "  Erreur: Impossible de lire %s: %s\n", 
                    chemin_complet, strerror(errno));
            continue;
        }
        
        // Si c'est un répertoire et que la recherche récursive est activée
        if (S_ISDIR(path_stat.st_mode) && recursif) {
            // Afficher l'entrée dans le répertoire
            if (niveau == 0) {
                printf("\n📁 Répertoire: %s/\n", chemin_complet);
                printf("┌──────────────────────────────────┬──────────────┬────────────┬────────────┐\n");
                printf("│ Nom du fichier                   │ Taille       │ Propriétaire│ UID        │\n");
                printf("├──────────────────────────────────┼──────────────┼────────────┼────────────┤\n");
            }
            parcourir_repertoire(chemin_complet, taille_min, recursif, niveau + 1);
            if (niveau == 0) {
                printf("└──────────────────────────────────┴──────────────┴────────────┴────────────┘\n");
            }
        }
        // Si c'est un fichier régulier, l'analyser
        else if (S_ISREG(path_stat.st_mode)) {
            analyser_fichier(chemin_complet, entry->d_name, taille_min);
        }
    }
    
    closedir(dir);
}

// Fonction pour afficher l'en-tête du tableau
void afficher_entete(const char *repertoire) {
    printf("\n📁 Répertoire: %s\n", repertoire);
    printf("┌──────────────────────────────────┬──────────────┬────────────┬────────────┐\n");
    printf("│ Nom du fichier                   │ Taille       │ Propriétaire│ UID        │\n");
    printf("├──────────────────────────────────┼──────────────┼────────────┼────────────┤\n");
}

// Fonction pour afficher le pied du tableau
void afficher_entete_fin() {
    printf("└──────────────────────────────────┴──────────────┴────────────┴────────────┘\n");
}

// Fonction pour traiter un répertoire (non récursif)
void traiter_repertoire_simple(const char *chemin, off_t taille_min) {
    DIR *dir;
    struct dirent *entry;
    struct stat path_stat;
    char chemin_complet[TAILLE_MAX_CHEMIN];
    int trouve = 0;
    
    dir = opendir(chemin);
    if (dir == NULL) {
        fprintf(stderr, "Erreur: Impossible d'ouvrir %s: %s\n", chemin, strerror(errno));
        return;
    }
    
    printf("\n📁 Analyse de: %s\n", chemin);
    printf("┌──────────────────────────────────┬──────────────┬────────────┬────────────┐\n");
    printf("│ Nom du fichier                   │ Taille       │ Propriétaire│ UID        │\n");
    printf("├──────────────────────────────────┼──────────────┼────────────┼────────────┤\n");
    
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(chemin_complet, sizeof(chemin_complet), "%s/%s", chemin, entry->d_name);
        
        if (stat(chemin_complet, &path_stat) == -1) {
            continue;
        }
        
        if (S_ISREG(path_stat.st_mode) && path_stat.st_size >= taille_min) {
            char taille_formatee[32];
            char *proprietaire = obtenir_nom_utilisateur(path_stat.st_uid);
            
            formater_taille(path_stat.st_size, taille_formatee, sizeof(taille_formatee));
            
            printf("│ %-30s │ %-12s │ %-10s │ %-10d │\n",
                   entry->d_name,
                   taille_formatee,
                   proprietaire,
                   path_stat.st_uid);
            trouve = 1;
        }
    }
    
    if (!trouve) {
        printf("│ %-67s │\n", "Aucun fichier de plus de 1 Mo trouvé");
    }
    
    printf("└──────────────────────────────────┴──────────────┴────────────┴────────────┘\n");
    
    closedir(dir);
}

// Version avec options (récursive ou non)
void traiter_repertoire_avance(const char *chemin, off_t taille_min, int recursif, int show_hidden) {
    DIR *dir;
    struct dirent *entry;
    struct stat path_stat;
    char chemin_complet[TAILLE_MAX_CHEMIN];
    int premier = 1;
    
    dir = opendir(chemin);
    if (dir == NULL) {
        fprintf(stderr, "Erreur: Impossible d'ouvrir %s: %s\n", chemin, strerror(errno));
        return;
    }
    
    while ((entry = readdir(dir)) != NULL) {
        // Ignorer . et ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Ignorer les fichiers cachés si demandé
        if (!show_hidden && entry->d_name[0] == '.') {
            continue;
        }
        
        snprintf(chemin_complet, sizeof(chemin_complet), "%s/%s", chemin, entry->d_name);
        
        if (stat(chemin_complet, &path_stat) == -1) {
            continue;
        }
        
        // Si c'est un répertoire et mode récursif
        if (S_ISDIR(path_stat.st_mode) && recursif) {
            traiter_repertoire_avance(chemin_complet, taille_min, recursif, show_hidden);
        }
        // Si c'est un fichier régulier
        else if (S_ISREG(path_stat.st_mode) && path_stat.st_size >= taille_min) {
            if (premier) {
                printf("\n📁 %s:\n", chemin);
                printf("┌──────────────────────────────────┬──────────────┬────────────┬────────────┐\n");
                printf("│ Nom du fichier                   │ Taille       │ Propriétaire│ UID        │\n");
                printf("├──────────────────────────────────┼──────────────┼────────────┼────────────┤\n");
                premier = 0;
            }
            
            char taille_formatee[32];
            char *proprietaire = obtenir_nom_utilisateur(path_stat.st_uid);
            
            formater_taille(path_stat.st_size, taille_formatee, sizeof(taille_formatee));
            
            // Tronquer le nom si trop long
            char nom_affiche[31];
            if (strlen(entry->d_name) > 30) {
                strncpy(nom_affiche, entry->d_name, 27);
                nom_affiche[27] = '.';
                nom_affiche[28] = '.';
                nom_affiche[29] = '.';
                nom_affiche[30] = '\0';
            } else {
                strcpy(nom_affiche, entry->d_name);
            }
            
            printf("│ %-30s │ %-12s │ %-10s │ %-10d │\n",
                   nom_affiche,
                   taille_formatee,
                   proprietaire,
                   path_stat.st_uid);
        }
    }
    
    if (!premier) {
        printf("└──────────────────────────────────┴──────────────┴────────────┴────────────┘\n");
    }
    
    closedir(dir);
}

// Fonction d'affichage d'aide
void afficher_aide(const char *programme) {
    printf("Usage: %s [options] <répertoire1> [répertoire2] ...\n\n", programme);
    printf("Options:\n");
    printf("  -r, --recursif     Parcourir récursivement les sous-répertoires\n");
    printf("  -a, --all          Inclure les fichiers cachés (commençant par .)\n");
    printf("  -s, --size <Mo>    Taille minimale en Mo (défaut: 1 Mo)\n");
    printf("  -h, --help         Afficher cette aide\n\n");
    printf("Exemples:\n");
    printf("  %s /home/user/Documents\n", programme);
    printf("  %s -r -s 5 /var/log\n", programme);
    printf("  %s -a /tmp /opt\n\n", programme);
}

int main(int argc, char *argv[]) {
    int recursif = 0;
    int show_hidden = 0;
    off_t taille_min = TAILLE_APPROCHEE;
    int debut_options = 1;
    
    printf("╔════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║           ANALYSEUR DE FICHIERS - TAILLE > 1 Mo avec UID propriétaire     ║\n");
    printf("╚════════════════════════════════════════════════════════════════════════════╝\n");
    
    // Analyser les options
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--recursif") == 0) {
                recursif = 1;
            }
            else if (strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--all") == 0) {
                show_hidden = 1;
            }
            else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--size") == 0) {
                if (i + 1 < argc) {
                    float taille_mo = atof(argv[++i]);
                    if (taille_mo > 0) {
                        taille_min = (off_t)(taille_mo * TAILLE_1MO);
                        printf("📏 Taille minimale: %.2f Mo\n", taille_mo);
                    } else {
                        fprintf(stderr, "Erreur: Taille invalide\n");
                        return 1;
                    }
                } else {
                    fprintf(stderr, "Erreur: Option -s nécessite une taille\n");
                    return 1;
                }
            }
            else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
                afficher_aide(argv[0]);
                return 0;
            }
            else {
                fprintf(stderr, "Option inconnue: %s\n", argv[i]);
                afficher_aide(argv[0]);
                return 1;
            }
        } else {
            // C'est un répertoire
            if (recursif) {
                traiter_repertoire_avance(argv[i], taille_min, recursif, show_hidden);
            } else {
                traiter_repertoire_simple(argv[i], taille_min);
            }
        }
    }
    
    // Si aucun argument n'est passé
    if (argc == 1) {
        printf("\n⚠ Aucun répertoire spécifié. Analyse du répertoire courant...\n");
        if (recursif) {
            traiter_repertoire_avance(".", taille_min, recursif, show_hidden);
        } else {
            traiter_repertoire_simple(".", taille_min);
        }
    }
    
    printf("\n✅ Analyse terminée.\n");
    
    return 0;
}