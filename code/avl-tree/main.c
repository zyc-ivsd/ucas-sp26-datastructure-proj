#include"avl-tree.h"
int main(){
    AVLNode* root=NULL;
    int data;
    char command;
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
                break;
            case 'D':
                printf("Enter the data to delete: ");
                scanf("%d", &data);
                deleteNode(&root, data);
                printf("Deleted %d from the AVL tree.\n", data);
                break;
            case 'P':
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
            case 'E':
                printf("Exiting the program. Goodbye!\n");
                return 0;
            default:
                printf("Invalid command. Please try again.\n");
        }
        printf("Enter Commands:\n");
    }
    return 0;
}
