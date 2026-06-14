#ifndef TYPES_H
#define TYPES_H

// un nodo de un arbol binario de busqueda
// contiene su clave, la altura de su subarbol
// y los punteros a los subarboles izquierdo y derecho
typedef struct Node {
    int key;
    int height;
    struct Node *left;
    struct Node *right;
} Node;

#endif
