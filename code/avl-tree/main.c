#include"avl-tree.h"
int main(){
    AVLNode* root=NULL;
    int data;
    char command;
    int arr1[MAX_NODE], arr2[MAX_NODE];
    char input[MAX_NODE*4];
    printf("Welcome to the AVL Tree Program!\n");
    printhints();
    printf("Enter Commands:\n");
    while(1){
        while((command=getchar())=='\n');
        switch(command){
            case 'I':
                printf("Enter the data to insert: ");
                scanf("%d", &data);
                insertNode(&root, data);
                printf("Inserted %d into the AVL tree.\n", data);
                printAVLTree(root);
                break;
            case 'D':
                printf("Enter the data to delete: ");
                scanf("%d", &data);
                if(!findNode(root, data)){
                    printf("%d not found in the AVL tree. Cannot delete.\n", data);
                    break;
                }
                deleteNode(&root, data);
                printf("Deleted %d from the AVL tree.\n", data);
                printAVLTree(root);
                break;
            case 'H':
                printhints();
                break;
            case 'S':
                printf("Enter the value to split the AVL tree: ");
                scanf("%d", &data);
                splitandprint(root, data);
                printf("Exiting the program. Goodbye!\n");
                return 0;
            case 'M':
                while(getchar() != '\n');
                printf("Enter your data for the first AVL tree: (no more than 100 elements)\n");
                int n1=0, n2=0;
                fgets(input, sizeof(input), stdin);
                char *token = strtok(input, " \n");
                while(token != NULL && n1 < MAX_NODE){
                    arr1[n1++] = atoi(token);
                    token = strtok(NULL, " \n");
                }
                
                printf("Enter your data for the second AVL tree: (no more than 100 elements)\n");
                fgets(input, sizeof(input), stdin);
                token = strtok(input, " \n");
                while(token != NULL && n2 < MAX_NODE){
                    arr2[n2++] = atoi(token);
                    token = strtok(NULL, " \n");
                }
                AVLNode* leftTree = NULL;
                createAVLTree(&leftTree, arr1, n1);
                AVLNode* rightTree = NULL;
                createAVLTree(&rightTree, arr2, n2);
                merge(&leftTree, rightTree);
                root = leftTree;
                printf("Merged AVL tree:\n");
                printAVLTree(leftTree);
                break;
            case 'P':
                printAVLTree(root);
                break;
            case 'E':
                printf("Exiting the program. Goodbye!\n");
                return 0;
            case 'F':
                printf("Enter the data to find: ");
                scanf("%d", &data);
                AVLNode* foundNode = findNode(root, data);
                if(foundNode){
                    printf("%d found in the AVL tree.\n", data);
                    printf("Node details:\n");
                    printf("height: %d\n", foundNode->height+1);
                    printf("left child: %d\n", foundNode->left ? foundNode->left->data : -1);
                    printf("right child: %d\n", foundNode->right ? foundNode->right->data : -1);
                } else {
                    printf("%d not found in the AVL tree.\n", data);
                }
                break;
            default:
                printf("Invalid command. Please try again.\n");
        }
        printf("Enter Commands:\n");
    }
    return 0;
}
