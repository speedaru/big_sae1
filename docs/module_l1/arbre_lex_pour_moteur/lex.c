#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
#include <assert.h>

// Définition du type Arbre Lexicographique (Trie en anglais), avec une strucutre Child/Sibling
typedef struct noeud{
    char elem; 
    struct noeud* fils; 
    struct noeud* frere; 
} TrieNode;

typedef TrieNode* Trie;

// constructeur
Trie newTrieNode(char elem){
    Trie a = malloc(sizeof(TrieNode));
    if (a == NULL) return NULL;
    a->elem = elem;
    a->fils = NULL;
    a->frere = NULL;
    return a;
}

//Longueur max d'un mot dans t
int maxLen(Trie t){
    if (t==NULL)
        return 0;
    int len1 = maxLen(t->fils)+1; // mots parmis les fils de t
    int len2 = maxLen(t->frere);  // mots sous les frères de t
    return len1<len2 ? len2:len1;

}

//Fonctions d'impression
int printNFirst_aux(Trie t, char* s, int n, int depth) {
    if (n<=0 || t==NULL) return n;
    s[depth]=t->elem;
    if (t->elem=='\0') { 
        printf("%s\n", s);
        n--;
    }
    n=printNFirst_aux(t->fils, s, n, depth+1);
    n=printNFirst_aux(t->frere, s, n, depth);   
    return n; 
}
//Imprime les n premiers mots présents dans t
void printNFirst(Trie t, int n) {
    int h=maxLen(t);
    char* buffer=malloc((h+1)*sizeof(char));
    printNFirst_aux(t, buffer, n, 0);
}

//Imprime le contenu de t
void printTrie(Trie t) {
    printf("Contenu du trie:\n<<\n");
    printNFirst(t, INT_MAX);
    printf(">>\n");
}

//Imprime t comme un arbre parenthésé
void printTrieDetails(Trie t) {
    if (t==NULL)  {
        printf("[trie vide]");
        return;
    }
    if (t->elem=='\0')
        printf("\\0");
    else 
        printf("%c", t->elem);
    if (t->fils!=NULL) {
        printf("(");
        printTrieDetails(t->fils);
        printf(")");
    }        
    if (t->frere!=NULL){
        printf(",");
        printTrieDetails(t->frere);
    }       
    
}

// Vérification: affiche un message si le trie est incorrect 
int correct(Trie t) {
    //l'arbre vide est correct
    if (t==NULL) return 1;
    //les sous-arbres doivent être corrects 
    if (!correct(t->frere) || !correct(t->fils)) return 0; 
    
    // les feuilles doivent être les noeuds avec '\0'
    if ((t->elem=='\0') != (t->fils==NULL)) {
        printf("Trie incorrect: l'étiquette est '\\0' si et seulement si le noeud n'a pas de fils.\n");
        return 0;
    }
    return 1; 
}

//Q1 Créer un Trie contenant uniquement une chaîne
Trie fromString(char* s) {    
    assert(s!=NULL);
    Trie t = newTrieNode(*s);
    if (*s) {
        t->fils = fromString(s + 1);
    }
    return t;
}


//Q2 Rechercher le frère contenant le caractère x (NULL si absent)
Trie lookup(Trie t, char x) {
    if (!t) return NULL;
    if (t->elem == x) return t;

    return lookup(t->frere, x);
}

//Q3 Rechercher le frère contenant le caractère x (créé si absent)
Trie lookupInsert(Trie* t, char x) {
    assert(t);

    Trie node = *t;
    if (!node) {
        // not found insert
        *t = newTrieNode(x);
        return *t;
    }

    if (node->elem == x) {
        return node;
    }

    return lookupInsert(&node->frere, x);
}

//Q4 Insérer une chaîne dans un Trie
void insertString(Trie* t, char* s) {
    assert(t && s);

    Trie suivant = lookupInsert(t, *s);
    if (*s != '\0') {
        insertString(&suivant->fils, s + 1);
    }
}


//Q5 Est-ce que t contient le mot s ? 
int containsString(Trie t, char* s) {
    assert(s);
    if (*s == '\0') {
        return lookup(t, '\0') != NULL; // chaine trouve, il faut le marqueur 0
    }
    
    Trie node = lookup(t, *s);
    if (!node) return 0; // chaine pas trouve
    return containsString(node->fils, s + 1);
}



int main() {
    printf("Q1 Trie avec une seule chaine: \"chat\"\n");    
    Trie t=fromString("chat");
    correct(t);
    printTrieDetails(t);
    printf("\n");
    printTrie(t);
    printf("Ajout d'une seconde chaine: \"poulain\"\n");    
    if (t!=NULL)
        t->frere=fromString("poulain"); 
    correct(t);
    printTrie(t);


    printf("\nQ2 Recherche de 'z' et 'p'\n");
    printf("adresse d'un frere avec 'z': %p\n", lookup(t, 'z'));
    printf("adresse d'un frere avec 'p': %p\n", lookup(t, 'p'));

    printf("\nQ3 Recherche et insertion de 'z' et 'p'\n");
    printf("adresse d'un frere avec 'z': %p\n", lookupInsert(&t, 'z'));
    printf("adresse d'un frere avec 'p': %p\n", lookupInsert(&t, 'p'));

    printf("\nQ4 Insertion de 'zoo' et 'chaton'\n");
    insertString(&t, "zoo");
    correct(t);
    insertString(&t, "chaton");
    correct(t);
    printTrie(t);

    return 0;
}

/* sortie attendue : (les adresses non-nulles peuvent varier)

Q1 Trie avec une seule chaine: "chat"
c(h(a(t(\0))))
Contenu du trie:
<<
chat
>>
Ajout d'une seconde chaine: "poulain"
Contenu du trie:
<<
chat
poulain
>>

Q2 Recherche de 'z' et 'p'
adresse d'un frere avec 'z': (nil)
adresse d'un frere avec 'p': 0x555555559770

Q3 Recherche et insertion de 'z' et 'p'
adresse d'un frere avec 'z': 0x555555559890
adresse d'un frere avec 'p': 0x555555559770

Q4 Insertion de 'zoo' et 'chaton'
Contenu du trie:
<<
chat
chaton
poulain
zoo
>>
*/
