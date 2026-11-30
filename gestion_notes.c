#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ETUDIANTS 500
#define MAX_LIGNE     512
#define MAX_NOM       50
#define NB_NOTES      6

typedef struct {
    char  nom[MAX_NOM];
    char  prenom[MAX_NOM];
    float notes[NB_NOTES];   /* Python, C, Cpp, Algo, Anglais, Skills */
    float moyenne;
    char  mention[20];
} Etudiant;

const char *matieres[NB_NOTES] = {
    "Python_note", "ProgrammationC_note", "Cpp_note",
    "Algo_note", "Anglais_note", "Skills_note"
};

/* Supprime le retour a la ligne (\n ou \r\n) en fin de chaine */
void nettoyerLigne(char *s) {
    s[strcspn(s, "\r\n")] = '\0';
}

/* Convertit une note texte en float (accepte la virgule decimale) */
float lireNote(char *texte) {
    for (char *p = texte; *p; p++)
        if (*p == ',') *p = '.';
    return (float) atof(texte);
}

/* Decoupe une ligne selon le separateur (gere les champs vides) */
int decouper(char *ligne, char sep, char *champs[], int max) {
    int n = 0;
    char *debut = ligne;
    while (n < max) {
        champs[n++] = debut;
        char *p = strchr(debut, sep);
        if (!p) break;
        *p = '\0';
        debut = p + 1;
    }
    return n;
}

float calculerMoyenne(const Etudiant *e) {
    float somme = 0;
    for (int i = 0; i < NB_NOTES; i++)
        somme += e->notes[i];
    return somme / NB_NOTES;
}

void attribuerMention(Etudiant *e) {
    float m = e->moyenne;
    if (m >= 16)      strcpy(e->mention, "Tres bien");
    else if (m >= 14) strcpy(e->mention, "Bien");
    else if (m >= 12) strcpy(e->mention, "Assez bien");
    else if (m >= 10) strcpy(e->mention, "Passable");
    else              strcpy(e->mention, "Ajourne");
}

/* Lit le fichier CSV et remplit le tableau. Retourne le nombre d'etudiants ou -1 */
int lireCSV(const char *fichier, Etudiant tab[], char *sepDetecte) {
    FILE *f = fopen(fichier, "r");
    if (!f) {
        printf("Erreur : impossible d'ouvrir \"%s\".\n", fichier);
        return -1;
    }

    char ligne[MAX_LIGNE];
    int n = 0;

    /* Ligne d'en-tete : sert a detecter le separateur */
    if (!fgets(ligne, sizeof ligne, f)) {
        fclose(f);
        return 0;
    }
    char sep = strchr(ligne, ';') ? ';' : ',';
    *sepDetecte = sep;

    while (fgets(ligne, sizeof ligne, f) && n < MAX_ETUDIANTS) {
        nettoyerLigne(ligne);
        if (ligne[0] == '\0') continue;           /* ligne vide */

        char *champs[12];
        int nb = decouper(ligne, sep, champs, 12);
        if (nb < 2 + NB_NOTES) {
            printf("Ligne ignoree (incomplete) : %s\n", ligne);
            continue;
        }

        Etudiant *e = &tab[n];
        strncpy(e->nom, champs[0], MAX_NOM - 1);    e->nom[MAX_NOM - 1] = '\0';
        strncpy(e->prenom, champs[1], MAX_NOM - 1); e->prenom[MAX_NOM - 1] = '\0';

        for (int i = 0; i < NB_NOTES; i++) {
            e->notes[i] = lireNote(champs[2 + i]);
            if (e->notes[i] < 0 || e->notes[i] > 20)
                printf("Attention : note hors [0,20] pour %s %s (%s)\n",
                       e->nom, e->prenom, matieres[i]);
        }
        e->moyenne = calculerMoyenne(e);
        attribuerMention(e);
        n++;
    }

    fclose(f);
    return n;
}

/* Ecrit le fichier de resultats */
int ecrireCSV(const char *fichier, const Etudiant tab[], int n, char sep) {
    FILE *f = fopen(fichier, "w");
    if (!f) {
        printf("Erreur : impossible de creer \"%s\".\n", fichier);
        return 0;
    }

    fprintf(f, "Nom%cPrenom", sep);
    for (int i = 0; i < NB_NOTES; i++)
        fprintf(f, "%c%s", sep, matieres[i]);
    fprintf(f, "%cMoyenne%cMention\n", sep, sep);

    for (int k = 0; k < n; k++) {
        fprintf(f, "%s%c%s", tab[k].nom, sep, tab[k].prenom);
        for (int i = 0; i < NB_NOTES; i++)
            fprintf(f, "%c%.2f", sep, tab[k].notes[i]);
        fprintf(f, "%c%.2f%c%s\n", sep, tab[k].moyenne, sep, tab[k].mention);
    }

    fclose(f);
    return 1;
}

void afficherEtudiants(const Etudiant tab[], int n) {
    if (n == 0) {
        printf("Aucun etudiant charge.\n");
        return;
    }
    printf("\n%-15s %-15s %8s  %-12s\n", "Nom", "Prenom", "Moyenne", "Mention");
    printf("-------------------------------------------------------\n");
    for (int i = 0; i < n; i++)
        printf("%-15s %-15s %8.2f  %-12s\n",
               tab[i].nom, tab[i].prenom, tab[i].moyenne, tab[i].mention);
}

void afficherStatistiques(const Etudiant tab[], int n) {
    if (n == 0) {
        printf("Aucun etudiant charge.\n");
        return;
    }
    int iMax = 0, iMin = 0, admis = 0;
    float somme = 0;
    for (int i = 0; i < n; i++) {
        somme += tab[i].moyenne;
        if (tab[i].moyenne > tab[iMax].moyenne) iMax = i;
        if (tab[i].moyenne < tab[iMin].moyenne) iMin = i;
        if (tab[i].moyenne >= 10) admis++;
    }
    printf("\nNombre d'etudiants : %d\n", n);
    printf("Moyenne de la promo : %.2f\n", somme / n);
    printf("Meilleure moyenne   : %.2f (%s %s)\n", tab[iMax].moyenne, tab[iMax].nom, tab[iMax].prenom);
    printf("Plus faible moyenne : %.2f (%s %s)\n", tab[iMin].moyenne, tab[iMin].nom, tab[iMin].prenom);
    printf("Admis : %d  |  Ajournes : %d\n", admis, n - admis);
}

void lireChaine(const char *message, char *dest, int taille) {
    printf("%s", message);
    if (fgets(dest, taille, stdin)) nettoyerLigne(dest);
}

int main(void) {
    Etudiant etudiants[MAX_ETUDIANTS];
    int n = 0;
    char sep = ';';
    char fichier[100], choixTxt[10];
    int choix;

    do {
        printf("\n===== GESTION DES NOTES =====\n");
        printf("1. Charger le fichier CSV des notes\n");
        printf("2. Afficher les moyennes et mentions\n");
        printf("3. Afficher les statistiques\n");
        printf("4. Generer le fichier de resultats\n");
        printf("0. Quitter\n");
        lireChaine("Votre choix : ", choixTxt, sizeof choixTxt);
        choix = atoi(choixTxt);

        switch (choix) {
            case 1: {
                lireChaine("Nom du fichier (ex: notes.csv) : ", fichier, sizeof fichier);
                int r = lireCSV(fichier, etudiants, &sep);
                if (r >= 0) {
                    n = r;
                    printf("%d etudiant(s) charge(s).\n", n);
                }
                break;
            }
            case 2:
                afficherEtudiants(etudiants, n);
                break;
            case 3:
                afficherStatistiques(etudiants, n);
                break;
            case 4:
                if (n == 0) {
                    printf("Chargez d'abord un fichier.\n");
                    break;
                }
                lireChaine("Nom du fichier de sortie (ex: resultats.csv) : ", fichier, sizeof fichier);
                if (ecrireCSV(fichier, etudiants, n, sep))
                    printf("Fichier \"%s\" genere avec succes.\n", fichier);
                break;
            case 0:
                printf("Au revoir !\n");
                break;
            default:
                printf("Choix invalide.\n");
        }
    } while (choix != 0);

    return 0;
}
