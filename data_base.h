#ifndef DATA_BASE_H
#define DATA_BASE_H

#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include<stdlib.h>

#define SUCCESS 0
#define FAILURE -1

#define HASH_SIZE 27        /* 26 letters + 1 bucket for non-alphabetic words */

typedef unsigned int uint;

typedef struct file_node    /* to preserve input filenames */
{
    char name[256];
    struct file_node *link;
}file_list_t;

typedef struct sub_node
{
    int word_count;
    char file[256];
    struct sub_node *link;
}subnode_t;

typedef struct main_node
{
    int file_count;
    char word[256];
    subnode_t *sublink;
    struct main_node *link;
}mainnode_t;

typedef struct hash_node
{
    mainnode_t *link;
}hash_t;


int create_database(hash_t *hash_table, file_list_t *head);
int display_database(hash_t *hash_table);
int save_database(hash_t *hash_table, char *file_name);
int search_database(hash_t *hash_table, char *word);
int update_database(hash_t *hash_table, file_list_t **head, char *file_name);
void free_file_list(file_list_t *head);
void free_database(hash_t *hash_table);

#endif
