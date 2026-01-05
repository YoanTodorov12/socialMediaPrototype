#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- Конфигурация ---
#define MAX_USERS 100
#define MAX_POST_LEN 280
#define USER_FILE "users.txt"
#define POST_FILE "posts.txt"

// --- Структури от данни ---

typedef struct {
    int id;
    char username[30];
    char password[30];
} User;

typedef struct Post {
    char content[MAX_POST_LEN];
    char authorName[30]; 
    struct Post* next;   
} Post;

// --- Глобални променливи ---
User userDatabase[MAX_USERS];
int userCount = 0;
Post* feedHead = NULL;  //Указател, това играе значение по-късно
int currentUserIndex = -1; 

// --- Прототипи на функции ---
void registerUser();
int loginUser();
void createPost();
void viewFeed();
void clearInputBuffer();
void saveData();
void loadData();
void addPostToTail(char* author, char* content); // Helper for loading

// --- Главна функция ---
int main() {
    int choice;

    // 1. Зареждане на данни от файлове
    loadData();

    while (1) {
        if (currentUserIndex == -1) {
            // == Състояние 1: невлязъл потребител ==
            printf("\n=== WELCOME TO C-SOCIAL ===\n");
            printf("1. Register\n");
            printf("2. Login\n");
            printf("3. Exit (Save & Quit)\n");
            printf("Choice: ");
            scanf("%d", &choice);
            clearInputBuffer(); 

            switch (choice) {
                case 1: registerUser(); break;
                case 2: currentUserIndex = loginUser(); break;
                case 3: 
                    // 2. запазване на данни във файлове преди изход
                    saveData();
                    printf("Data saved. Goodbye!\n"); 
                    exit(0);
                default: printf("Invalid choice.\n");
            }
        } else {
            // == Състояние 2: Влязъл потребител ==
            printf("\n--- DASHBOARD: %s ---\n", userDatabase[currentUserIndex].username);
            printf("1. Post something\n");
            printf("2. View Global Feed\n");
            printf("3. Logout\n");
            printf("Choice: ");
            scanf("%d", &choice);
            clearInputBuffer();

            switch (choice) {
                case 1: createPost(); break;
                case 2: viewFeed(); break;
                case 3: 
                    printf("Logging out...\n");
                    currentUserIndex = -1; 
                    break;
                default: printf("Invalid choice.\n");
            }
        }
    }
    return 0;
}

// --- Функции за работа с файлове ---

void saveData() {
    // 1. запазване на потребители
    FILE *fpUsers = fopen(USER_FILE, "w");
    if (fpUsers != NULL) {
        // първи ред: брой потребители
        fprintf(fpUsers, "%d\n", userCount);
        for (int i = 0; i < userCount; i++) {
            fprintf(fpUsers, "%d %s %s\n", 
                userDatabase[i].id, 
                userDatabase[i].username, 
                userDatabase[i].password);
        }
        fclose(fpUsers);
    }

    // 2. Запазване на постове
    FILE *fpPosts = fopen(POST_FILE, "w");
    if (fpPosts != NULL) {
        Post* current = feedHead;
        while (current != NULL) {
            // Формат: Първи ред = Автор, Втори ред = Съдържание
            fprintf(fpPosts, "%s\n%s\n", current->authorName, current->content);
            current = current->next;
        }
        fclose(fpPosts);
    }
}

void loadData() {
    // 1. Зареждане на потребители
    FILE *fpUsers = fopen(USER_FILE, "r");
    if (fpUsers != NULL) {
        fscanf(fpUsers, "%d", &userCount);
        for (int i = 0; i < userCount; i++) {
            fscanf(fpUsers, "%d %s %s", 
                &userDatabase[i].id, 
                userDatabase[i].username, 
                userDatabase[i].password);
        }
        fclose(fpUsers);
        printf("Loaded %d users.\n", userCount);
    }

    // 2. Зареждане на постове
    FILE *fpPosts = fopen(POST_FILE, "r");
    if (fpPosts != NULL) {
        char tempAuthor[30];
        char tempContent[MAX_POST_LEN];
        int postsLoaded = 0;

        // Използваме fgets за сигурно четене на редове (включително интервали)
        // Приемаме формата : Line 1 = Author, Line 2 = Content
        while (fgets(tempAuthor, 30, fpPosts) != NULL) {
            // Remove the newline character at the end of author
            tempAuthor[strcspn(tempAuthor, "\n")] = 0; // Намира позицията на char \n в низа и го заменя с 0 
                                                    // който символизира края на низа в C

            if (fgets(tempContent, MAX_POST_LEN, fpPosts) != NULL) {
                // Премахваме новия ред от съдържанието
                tempContent[strcspn(tempContent, "\n")] = 0; // Правиш същото за съдържанието във временната променлива
                
                addPostToTail(tempAuthor, tempContent); // Викаме помощната функция за добавяне на пост
                postsLoaded++; // Добавяме единица към брояча на заредените постове
            }
        }
        fclose(fpPosts);
        printf("Loaded %d posts.\n", postsLoaded);
    }
}

// Помощна функция за добавяне на пост в края на свързания списък
// (Ако използвахме вмъкване в началото, постовете щяха да са в обратен ред)
void addPostToTail(char* author, char* content) {
    Post* newPost = (Post*)malloc(sizeof(Post)); //Динамично заделяне на памет за новата структура данни пост
    strcpy(newPost->authorName, author); //Същото като (*newPost).authorName = author; по-кратък запис
    strcpy(newPost->content, content);
    newPost->next = NULL; //Тъй като това е най-новият пост, той не сочи към нищо

    if (feedHead == NULL) { //Ако списъкът е празен, новият пост става глава на списъка
        feedHead = newPost;
    } else { //Иначе обхождаме списъка до края и добавяме новия пост там
        Post* current = feedHead;
        while (current->next != NULL) { //
            current = current->next;
        }
        current->next = newPost;
    }
}

// --- Потребителски функции ---

void registerUser() {
    if (userCount >= MAX_USERS) {
        printf("Error: Database full!\n");
        return;
    }

    printf("Enter username: ");
    scanf("%s", userDatabase[userCount].username); 
    
    printf("Enter password: ");
    scanf("%s", userDatabase[userCount].password);

    userDatabase[userCount].id = userCount; 
    userCount++;
    printf("Success! You can now login.\n");
}

int loginUser() {
    char inUser[30], inPass[30];
    
    printf("Username: ");
    scanf("%s", inUser);
    printf("Password: ");
    scanf("%s", inPass);

    for (int i = 0; i < userCount; i++) {
        if (strcmp(inUser, userDatabase[i].username) == 0 && 
            strcmp(inPass, userDatabase[i].password) == 0) {
            return i; 
        }
    }
    
    printf("Error: Wrong credentials.\n");
    return -1;
}

// --- Функции за работа с постове ---

void createPost() {
    Post* newPost = (Post*)malloc(sizeof(Post));
    if (newPost == NULL) {
        printf("Memory error.\n");
        return;
    }

    printf("What's on your mind? ");
    scanf("%[^\n]s", newPost->content); 

    strcpy(newPost->authorName, userDatabase[currentUserIndex].username);

    // Head вмъкване (най-новите постове са най-отгоре)
    newPost->next = feedHead; 
    feedHead = newPost;

    printf("Posted!\n");
}

void viewFeed() {
    printf("\n=== GLOBAL FEED ===\n");
    Post* current = feedHead;
    
    if (current == NULL) {
        printf("No posts yet.\n");
        return;
    }

    while (current != NULL) {
        printf("[%s] says: %s\n", current->authorName, current->content);
        printf("-------------------\n");
        current = current->next; 
    }
}

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}