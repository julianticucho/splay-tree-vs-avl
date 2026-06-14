#ifndef AVL_H
#define AVL_H

#include "types.h"

typedef Node AVLNode;

// api de un arbol AVL
void avl_insert(AVLNode **root, int key);
int  avl_search(AVLNode *root, int key);
void avl_destroy(AVLNode *root);
void avl_inorder(AVLNode *root);
int  avl_is_balanced(AVLNode *root);

#endif
