#include "avl.h"
#include "rotaciones.h"
#include <stdlib.h>
#include <stdio.h>

// la altura de un AVL es cero si el nodo es NULL
// y es nodo.height en caso contrario
static int height(AVLNode *node) {
    return node ? node->height : 0;
}

// aumenta en 1 la altura de un nodo AVL
// se usa solo en el caso de inserción
static void update_height(AVLNode *node) {
    int lh = height(node->left);
    int rh = height(node->right);
    node->height = 1 + (lh > rh ? lh : rh);
}

// devuelve el Balance Factor BF de 
// un nodo de un AVL definido como la 
// diferencia de alturas de sus subarboles
static int bf(AVLNode *node) {
    return height(node->left) - height(node->right);
}

// crea un nuevo nodo AVL con clave key y altura 1
static AVLNode *create_node(int key) {
    AVLNode *node = malloc(sizeof(AVLNode));
    node->key = key;
    node->height = 1;
    node->left = NULL;
    node->right = NULL;
    return node;
}

// se encarga de aumentar la altura de un 
// nodo AVL y balancearlo si es necesario
static void rebalance(AVLNode **root) {
    AVLNode *node = *root;
    update_height(node);
    int balance = bf(node);
    // si BF(root) > 1 tenemos el caso LL y LR
    if (balance > 1) {
        // caso LL en el que BF(root->left) >= 0
        // en este aplicamos zig(root)
        if (bf(node->left) >= 0) {
            zig(root);
            AVLNode *x = *root;
            AVLNode *y = x->right;
            update_height(y);
            update_height(x);
        // caso LR en el que BF(root->left) < 0
        // en este aplicamos zig_zag(root)
        } else {
            zig_zag(root);
            AVLNode *x = *root;
            AVLNode *y = x->left;
            AVLNode *z = x->right;
            update_height(y);
            update_height(z);
            update_height(x);
        }
    // si BF(root) < -1 tenemos el caso RR y RL
    } else if (balance < -1) {
        // caso RR en el que BF(root->right) <= 0
        // en este aplicamos zag(root)
        if (bf(node->right) <= 0) {
            zag(root);
            AVLNode *x = *root;
            AVLNode *y = x->left;
            update_height(y);
            update_height(x);
        // caso RL en el que BF(root->right) > 0
        // en este aplicamos zag_zig(root)
        } else {
            zag_zig(root);
            AVLNode *x = *root;
            AVLNode *z = x->left;
            AVLNode *y = x->right;
            update_height(z);
            update_height(y);
            update_height(x);
        }
    }
}

// operacion de insercion de un AVL
// se inserta recursivamente como en un ABB
// a la vuelta de la recursion se balancean
// todos los nodos que tienen BF > 1 o < -1
void avl_insert(AVLNode **root, int key) {
    if (*root == NULL) {
        *root = create_node(key);
        return;
    }
    AVLNode *node = *root;
    if (key < node->key) {
        avl_insert(&node->left, key);
    } else if (key > node->key) {
        avl_insert(&node->right, key);
    } else {
        return;
    }
    rebalance(root);
}

// operacion de busqueda de un AVL
// se busca recursivamente como en un ABB
int avl_search(AVLNode *root, int key) {
    while (root != NULL) {
        if (key == root->key) return 1;
        root = (key < root->key) ? root->left : root->right;
    }
    return 0;
}

// funcion auxiliar para destruir un arbol AVL
void avl_destroy(AVLNode *root) {
    if (root == NULL) return;
    avl_destroy(root->left);
    avl_destroy(root->right);
    free(root);
}

// funcion auxiliar para imprimir un arbol AVL
void avl_inorder(AVLNode *root) {
    if (root == NULL) return;
    avl_inorder(root->left);
    printf("%d ", root->key);
    avl_inorder(root->right);
}

static int check_balanced(AVLNode *root) {
    if (root == NULL) return 1;
    int b = bf(root);
    if (b < -1 || b > 1) return 0;
    return check_balanced(root->left) && check_balanced(root->right);
}

// funcion auxiliar para saber si un arbol 
// AVL esta balanceado
int avl_is_balanced(AVLNode *root) {
    return check_balanced(root);
}
