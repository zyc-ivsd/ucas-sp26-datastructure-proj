//本文件是对于大作业中平衡树的实现
#include "avl-tree.h"
#include <string.h>
AVLNode* createNode(int data){
    AVLNode* newNode = (AVLNode*)malloc(sizeof(AVLNode));
    newNode->data = data;
    newNode->height = 0;
    newNode->left = NULL;
    newNode->right = NULL;
    return newNode;
}
AVLNode* findNode(AVLNode* root, int data){
    if(root == NULL) return NULL;
    if(root->data == data) return root;
    if(data < root->data) return findNode(root->left, data);
    else return findNode(root->right, data);
}
void insertNode(AVLNode** root, int data){
    AVLNode* tree = *root;
    if(tree == NULL){
        *root = createNode(data);
        return;
    }
    else{
        if(data<tree->data){
            insertNode(&tree->left, data);
        }
        else if(data>tree->data){
            insertNode(&tree->right, data);
        }
        else{
            return;
        }
    }
    balancetree(root);
}
void deleteNode(AVLNode** root, int data){
    AVLNode* tree = *root;
    if(tree == NULL) return;
    if(data < tree->data){
        deleteNode(&tree->left, data);
    }
    else if(data > tree->data){
        deleteNode(&tree->right, data);
    }
    else{
        if(tree->left == NULL && tree->right == NULL){
            free(tree);
            *root = NULL;
        }
        else if(tree->left == NULL){
            AVLNode* temp = tree;
            *root = tree->right;
            free(temp);
        }
        else if(tree->right == NULL){
            AVLNode* temp = tree;
            *root = tree->left;
            free(temp);
        }
        else{
            AVLNode* temp = findMin(tree->right);
            tree->data = temp->data;
            deleteNode(&tree->right, temp->data);
        }
    }
    balancetree(root);
}
int getHeight(AVLNode* root){
    if(root ==NULL) return -1;
    return root->height;
}
int cmp(int a, int b){
    if(a > b) return 1;
    else if(a < b) return -1;
    else return 0;
}
AVLNode* findMin(AVLNode* root){
    while(root->left != NULL){
        root = root->left;
    }
    return root;
}
AVLNode* findMax(AVLNode* root){
    while(root->right != NULL){
        root = root->right;
    }
    return root;
}
void Rrotate(AVLNode** root){
    AVLNode* tree=*root;
    AVLNode* newRoot=tree->left;
    tree->left=newRoot->right;
    newRoot->right=tree;
    tree->height=1+((getHeight(tree->left)>getHeight(tree->right))?getHeight(tree->left):getHeight(tree->right));
    newRoot->height=1+((getHeight(newRoot->left)>getHeight(newRoot->right))?getHeight(newRoot->left):getHeight(newRoot->right));
    *root=newRoot;
}
void Lrotate(AVLNode** root){
    AVLNode* tree=*root;
    AVLNode* newRoot=tree->right;
    tree->right=newRoot->left;
    newRoot->left=tree;
    tree->height=1+((getHeight(tree->left)>getHeight(tree->right))?getHeight(tree->left):getHeight(tree->right));
    newRoot->height=1+((getHeight(newRoot->left)>getHeight(newRoot->right))?getHeight(newRoot->left):getHeight(newRoot->right));
    *root=newRoot;
}
void LRrotate(AVLNode** root){
    AVLNode* tree=*root;
    Lrotate(&tree->left);
    Rrotate(root);
}
void RLrotate(AVLNode** root){
    AVLNode* tree=*root;
    Rrotate(&tree->right);
    Lrotate(root);
}
void balancetree(AVLNode** root){
    if(root == NULL || *root == NULL) return;

    AVLNode* tree = *root;
    int leftHeight = getHeight(tree->left);
    int rightHeight = getHeight(tree->right);
    tree->height = 1 + MAX(leftHeight, rightHeight);

    if(leftHeight - rightHeight > IMBALANCE_FACTOR){
        if(getHeight(tree->left->left) >= getHeight(tree->left->right)){
            Rrotate(root);
        }
        else{
            LRrotate(root);
        }
    }
    else if(rightHeight - leftHeight > IMBALANCE_FACTOR){
        if(getHeight(tree->right->right) >= getHeight(tree->right->left)){
            Lrotate(root);
        }
        else{
            RLrotate(root);
        }
    }
}
void numtochar(char res[MAX_ROW][MAX_COL], int row, int col, int num){
    char str[20];
    sprintf(str, "%d", num);
    int len = strlen(str);
    for(int i=0; i<len; i++){
        res[row][col+i] = str[i];
    }
}
void drawTree(AVLNode* root, int row, int left, int right, char res[MAX_ROW][MAX_COL]){
    if(root == NULL) return;
    int mid = (left + right) / 2;
    numtochar(res, row, mid, root->data);
    if(root->left != NULL){
        int leftmid= (left + mid ) / 2;
        res[row+1][(mid+leftmid)/2] = '/';
        drawTree(root->left, row + 2, left, mid - 1, res);
    }
    if(root->right != NULL){
        int rightmid = (mid + right) / 2;
        res[row+1][(mid+rightmid)/2] = '\\';
        drawTree(root->right, row + 2, mid + 1, right, res);
    }
}
void printAVLTree(AVLNode* root){
    if(root == NULL){
        printf("The AVL tree is empty.\n");
        return;
    }
    int height = getHeight(root);
    int rows = height*2 + 1;
    int col = (1 << height) * 4;
    if (col >= MAX_COL) {
        col = MAX_COL - 1;
    }
    char res[MAX_ROW][MAX_COL];
    for(int i=0; i<MAX_ROW; i++){
        for(int j=0; j<MAX_COL; j++){
            res[i][j] = ' ';
        }
    }
    drawTree(root, 0, 0, col-1, res);
    for (int i = 0; i < rows; i++) {
    int lastNonSpace = -1;
    for (int j = col - 1; j >= 0; j--) {
        if (res[i][j] != ' ') {
            lastNonSpace = j;
            break;
        }
    }
    if (lastNonSpace == -1) {
        printf("\n");
    } else {
        for (int j = 0; j <= lastNonSpace; j++) {
            putchar(res[i][j]);
        }
        putchar('\n');
    }
}
}
void printhints(){
    printf("Commands:\n");
    printf("I: Insert a node with the given data into the AVL tree.\n");
    printf("D: Delete the node with the given data from the AVL tree.\n");
    printf("F: Find the node with the given data in the AVL tree and print its height.\n");
    printf("P: Print the AVL tree in a structured format.\n");
    printf("S: Split the AVL tree by a given value and print the resulting trees. Then end the program.\n");
    printf("M: Merge two AVL trees.(will not change the original tree)\n");
    printf("H: Print this help message.\n");
    printf("E: Exit the program.\n");
}
void splitandprint(AVLNode* root, int x){
    AVLNode* leftTree = NULL;
    AVLNode* rightTree = NULL;
    int top=-1;
    AVLNode** stack=(AVLNode**)malloc(sizeof(AVLNode*)*MAX_NODE);
    AVLNode* current=root;
    while(current!=NULL || top!=-1){
        while(current!=NULL){
            stack[++top]=current;
            current=current->left;
        }
        if(top!=-1){
            current=stack[top--];
            if(current->data<=x){
                insertNode(&leftTree, current->data);
            }
            else{
                insertNode(&rightTree, current->data);
            }
            current=current->right;
        }
    }
    printf("The current tree split by %d:\n", x);
    printAVLTree(leftTree);
    printf("\n");
    printAVLTree(rightTree);
}
void merge(AVLNode** leftTree, AVLNode* rightTree){
    if(*leftTree == NULL) {
        *leftTree = rightTree;
        return;
    }
    if(rightTree == NULL) {
        return;
    }
    merge(leftTree, rightTree->left);
    insertNode(leftTree, rightTree->data);
    merge(leftTree, rightTree->right);
}
void createAVLTree(AVLNode** root, int arr[], int n){
    for(int i=0; i<n; i++){
        insertNode(root, arr[i]);
    }
}