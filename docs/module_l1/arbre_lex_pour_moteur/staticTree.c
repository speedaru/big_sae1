#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef char Element;
//Q1 comprendre les types ci-dessous
typedef struct node{
    Element elem; 
    int num; 
    struct node* left;
    struct node* right;
} Node;
typedef Node* Tree;

typedef struct {
    Element elem;
    int left;
    int right;
} Cell;
typedef struct {
    Cell* nodeArray;
    unsigned int nNodes;
} StaticTree;

#define NONE -1 

typedef struct {
    int headerSize;
    int cellCount;
    int cellSize;
} Header;

#define CELL_SIZE 16




Tree newNode(char elem, Tree left, Tree right){
    Tree a = malloc(sizeof(Node));
    if (a == NULL) return NULL;
    a->elem = elem;
    a->left = left;
    a->right = right;
    return a;
}
Tree example(){
    return  newNode('A',
                newNode('B', 
                    newNode('C', NULL,NULL),
                    NULL),
                newNode('D', 
                    newNode('E', NULL,NULL),
                    newNode('F', NULL,NULL)));
}


//Q2 Calculer le numéro de chaque noeud de l'arbre, renvoie la taille de l'arbre
int setNums(Tree t, int rootNumber){
    if (!t) {
        return 0;
    }

    t->num = rootNumber;
    int sizeLeft  = setNums(t->left,  rootNumber + 1);
    int sizeRight = setNums(t->right, rootNumber + 1 + sizeLeft);
    return 1 + sizeLeft + sizeRight;
}

//Q3 Ecrire chaque noeud du sous-arbre dans un fichier ouvert
void subtreeSave(Tree t, FILE* f) {
    if (!t) return;

    Cell cell = (Cell){
        .elem = t->elem,
        .left = NONE,
        .right = NONE
    };

    if (t->left) cell.left = t->left->num;
    if (t->right) cell.right = t->right->num;

    fwrite(&cell, sizeof(cell), 1, f);
    subtreeSave(t->left, f);
    subtreeSave(t->right, f);
}

//Q4 Recopier un arbre sur le disque (1=succès, 0=échec)
int treeSave(Tree t, const char* file){
    FILE* f = fopen(file, "w");
    if (!f) {
        return 0;
    }

    // write header
    int cellCount = setNums(t, 0);
    Header header = (Header){
        .headerSize = sizeof(Header),
        .cellCount = cellCount,
        .cellSize = sizeof(Cell)
    };
    fwrite(&header, sizeof(header), 1, f);

    subtreeSave(t, f);

    fclose(f);
    return 1;
}
	
// Q5 Lecture de l'en-tête
Header readHeader(FILE* f){
    Header h;
    fread(&h, sizeof(Header), 1, f);
    return h;
}

//Q6 Lecture d'une cellule
Cell readCell(FILE* f, Header h, int num){
    Cell c;
    size_t off = sizeof(Header) + num * sizeof(Cell);
    fseek(f, off, 0);
    fread(&c, sizeof(Cell), 1, f);
    return c;
}

//Q7 Affiche le contenu d'un sous-arbre en ordre suffixe
void printSuffix(FILE* f, Header h, int num){
    Cell cell = readCell(f, h, num);

    if (cell.left != NONE) {
        printSuffix(f, h, cell.left);
    }
    if (cell.right != NONE) {
        printSuffix(f, h, cell.right);
    }

    printf("%c, ", cell.elem);
}

int main(){
    Tree t=example();    
    printf("Q2 Taille de l'arbre= %d\n",setNums(t, 0));
    printf("   numéro du fils droit= %d \n", t->right->num);
    printf("\nQ4 Ecriture de l'arbre dans tree.bin\n");
    if (!treeSave(t, "tree.bin")){
         printf("Erreur d'écriture dans le fichier.\n");
         return 0;
    }
    
    printf("Ouverture du fichier en lecture\n");
    FILE *f = fopen("tree.bin", "rb");
    if (f == NULL) {
        printf("Erreur : Impossible d'ouvrir le fichier.\n");
        return 1;
    }
    Header h = readHeader(f);
    printf("\nQ5 Header= %d %d %d\n", h.headerSize, h.cellSize, h.cellCount);
    Cell root = readCell(f, h, 0);
    printf("\nQ6 Racine= %c %d %d\n", root.elem, root.left, root.right);
    printf("\nQ7 printSuffix:\n");
    printSuffix(f,h,0);
    printf("\n");
    fclose(f);
}

/* Sortie attendue:

Q2 Taille de l'arbre = 6
   numéro du fils droit = 3 

Q4 Ecriture de l'arbre dans tree.bin
Ouverture du fichier en lecture

Q5 Header= 12 12 6

Q6 Racine= A 1 3

Q7 printSuffix:
C B E F D A 
*/
