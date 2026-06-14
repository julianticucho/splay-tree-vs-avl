#ifndef ROTACIONES_H
#define ROTACIONES_H

#include "types.h"

// una rotacion zig se define como
// y(x(A, B), C) -> x(A, y(B, C))
static inline void zig(Node **root) {
    Node *y = *root;
    Node *x = y->left;
    y->left = x->right; 
    x->right = y;
    *root = x;
}

// una rotacion zag se define como
// y(A, x(B, C)) -> x(y(A, B), C)
static inline void zag(Node **root) {
    Node *y = *root;
    Node *x = y->right;
    y->right = x->left;
    x->left = y;
    *root = x;
}

// una rotacion zig-zig se define como
// z(y(x(A, B), C), D) -> x(A, y(B, z(C, D)))
static inline void zig_zig(Node **root) {
    Node *z = *root;
    Node *y = z->left;
    Node *x = y->left;
    z->left = y->right;
    y->right = z;
    y->left = x->right;
    x->right = y;
    *root = x;
}

// una rotacion zig-zag se define como
// z(y(A, x(B, C)), D) -> x(y(A, B), z(C, D))
static inline void zig_zag(Node **root) {
    Node *z = *root;
    Node *y = z->left;
    Node *x = y->right;
    y->right = x->left;
    z->left = x->right;
    x->left = y;
    x->right = z;
    *root = x;
}

// una rotacion zag-zig se define como
// z(A, y(x(B, C), D)) -> x(z(A, B), y(C, D))
static inline void zag_zig(Node **root) {
    Node *z = *root;
    Node *y = z->right;
    Node *x = y->left;
    y->left = x->right;
    z->right = x->left;
    x->right = y;
    x->left = z;
    *root = x;
}

// una rotacion zag-zag se define como
// z(A, y(B, x(C, D))) -> x(y(z(A, B), C), D)
static inline void zag_zag(Node **root) {
    Node *z = *root;
    Node *y = z->right;
    Node *x = y->right;
    z->right = y->left;
    y->left = z;
    y->right = x->left;
    x->left = y;
    *root = x;
}

#endif
