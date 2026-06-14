#include "splay.h"
#include "rotaciones.h"
#include <stdlib.h>
#include <stdio.h>

// crea un nuevo nodo splay con clave key
// el campo height se inicializa en cero
// porque no se usa en splay tree
static SplayNode *create_node(int key) {
    SplayNode *node = malloc(sizeof(SplayNode));
    node->key = key;
    node->height = 0;
    node->left = NULL;
    node->right = NULL;
    return node;
}

// operacion de splay top-down iterativa
// recibe un arbol y una clave, busca la clave
// y la lleva a la raiz mediante rotaciones
// si la clave no existe, lleva el ultimo nodo
// visitado a la raiz
static SplayNode *splay(SplayNode *root, int key) {
    if (root == NULL)
        return NULL;

    SplayNode header;
    header.left = NULL;
    header.right = NULL;
    SplayNode *L = &header;
    SplayNode *R = &header;

    while (1) {
        if (key < root->key) {
            if (root->left == NULL) break;
            if (key < root->left->key) {
                zig(&root);
                if (root->left == NULL) break;
            }
            R->left = root;
            R = root;
            root = root->left;
        } else if (key > root->key) {
            if (root->right == NULL) break;
            if (key > root->right->key) {
                zag(&root);
                if (root->right == NULL) break;
            }
            L->right = root;
            L = root;
            root = root->right;
        } else {
            break;
        }
    }

    L->right = root->left;
    R->left = root->right;
    root->left = header.right;
    root->right = header.left;

    return root;
}

// insercion en un ABB clasico (para splay_insert)
static SplayNode *bst_insert(SplayNode *root, int key) {
    if (root == NULL)
        return create_node(key);
    if (key < root->key)
        root->left = bst_insert(root->left, key);
    else if (key > root->key)
        root->right = bst_insert(root->right, key);
    return root;
}

// insercion en un splay tree
void splay_insert(SplayNode **root, int key) {
    *root = bst_insert(*root, key);
    *root = splay(*root, key);
}

// busqueda en un splay tree
// splay ya internamente busca la clave y la lleva a la raiz
// (si no existe, lleva el ultimo nodo visitado a la raiz)
int splay_search(SplayNode **root, int key) {
    if (*root == NULL) return 0;
    *root = splay(*root, key);
    return (*root)->key == key;
}

// funcion auxiliar para destruir un arbol splay
void splay_destroy(SplayNode *root) {
    if (root == NULL) return;
    splay_destroy(root->left);
    splay_destroy(root->right);
    free(root);
}

// funcion auxiliar para imprimir un arbol splay
void splay_inorder(SplayNode *root) {
    if (root == NULL) return;
    splay_inorder(root->left);
    printf("%d ", root->key);
    splay_inorder(root->right);
}
