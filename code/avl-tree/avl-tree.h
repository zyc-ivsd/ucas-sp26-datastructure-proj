#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#define MAX_NODE 100
#define IMBALANCE_FACTOR 1
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MAX_ROW 100
#define MAX_COL 100
typedef struct AVLNode{
    int data;
    int height;
    struct AVLNode *left;
    struct AVLNode *right;
} AVLNode;
AVLNode* createNode(int data);
AVLNode* findNode(AVLNode* root, int data);
void insertNode(AVLNode** root, int data);
void deleteNode(AVLNode** root, int data);
int getHeight(AVLNode* root);
int cmp(int a, int b);
AVLNode* findMin(AVLNode* root);
AVLNode* findMax(AVLNode* root);
void Rrotate(AVLNode** root);
void Lrotate(AVLNode** root);
void LRrotate(AVLNode** root);
void RLrotate(AVLNode** root);
void balancetree(AVLNode** root);
void numtochar(char res[MAX_ROW][MAX_COL], int row, int col, int num);
void drawTree(AVLNode* root, int row, int left, int right, char res[MAX_ROW][MAX_COL]);
void printAVLTree(AVLNode* root);
void printhints();
void splitandprint(AVLNode* root, int x);
void merge(AVLNode** leftTree, AVLNode* rightTree);
void createAVLTree(AVLNode** root, int arr[], int n);