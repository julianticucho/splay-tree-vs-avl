#ifndef SPLAY_H
#define SPLAY_H

#include "types.h"

typedef Node SplayNode;

// api de un splay tree
void splay_insert(SplayNode **root, int key);
int  splay_search(SplayNode **root, int key);
void splay_destroy(SplayNode *root);
void splay_inorder(SplayNode *root);

#endif
