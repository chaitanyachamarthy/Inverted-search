#include "data_base.h"

/* return 1 if name is already in the list */
static int in_list(file_list_t *head, const char *name){
    for (; head; head = head->link)
        if (strcmp(head->name, name) == 0)
            return 1;
    return 0;
}

/* release everything main allocated */
static void cleanup(hash_t *hash_table, file_list_t *loaded_files, file_list_t *new_files)
{
    free_database(hash_table);
    free_file_list(loaded_files);
    free_file_list(new_files);
}

int main(int argc, char *argv[])
{
    hash_t hash_table[HASH_SIZE] = {NULL};
    file_list_t *loaded_files = NULL;   /* files already present in the loaded database */
    file_list_t *new_files = NULL;      /* valid CLI files not in the database */
    file_list_t *tail = NULL;
    char input[256];
    char choice;

    /* 1. optionally load an existing database */
    printf("Do you want to load an existing database? (y/n): ");
    if (scanf(" %c", &choice) != 1)
        return FAILURE;
    if (choice == 'y' || choice == 'Y')
    {
        printf("Enter the database file name: ");
        if (scanf("%255s", input) != 1)
            return FAILURE;
        if (update_database(hash_table, &loaded_files, input) == FAILURE)
        {
            printf("failed to load database %s\n", input);
            cleanup(hash_table, loaded_files, new_files);
            return FAILURE;
        }
        printf("database %s loaded successfully\n", input);
    }

    /* 2. process CLI files, ignoring those already present in the database */
    for (int i = 1; i < argc; i++)
    {
        if (strstr(argv[i], ".txt") == NULL)
        {
            printf("invalid filename %s\n", argv[i]);
            cleanup(hash_table, loaded_files, new_files);
            return FAILURE;
        }

        FILE *fp = fopen(argv[i], "r");
        if (fp == NULL)
        {
            printf("file %s not exist\n", argv[i]);
            continue;
        }
        fclose(fp);

        if (in_list(loaded_files, argv[i]) || in_list(new_files, argv[i]))
        {
            printf("ignoring %s (already present)\n", argv[i]);
            continue;
        }

        file_list_t *new_node = malloc(sizeof(file_list_t));
        if (new_node == NULL)
        {
            cleanup(hash_table, loaded_files, new_files);
            return FAILURE;
        }

        snprintf(new_node->name, sizeof new_node->name, "%s", argv[i]);
        new_node->link = NULL;

        if (new_files == NULL)
            new_files = new_node;
        else
            tail->link = new_node;
        tail = new_node;
    }

    /* 3. ask whether to create the database from the new files */
    printf("Do you want to create the database? (y/n): ");
    if (scanf(" %c", &choice) != 1)
    {
        cleanup(hash_table, loaded_files, new_files);
        return FAILURE;
    }
    if (choice == 'y' || choice == 'Y')
    {
        if (create_database(hash_table, new_files) == FAILURE)
        {
            printf("failed to create the database\n");
            cleanup(hash_table, loaded_files, new_files);
            return FAILURE;
        }
        printf("database created successfully\n");
    }

    /* 4. menu */
    uint option;
    while (1)
    {
        printf("1. display\n2. search\n3. save & exit\n");
        printf("Enter the operation: ");
        int ret = scanf("%u", &option);
        if (ret == EOF)
        {
            cleanup(hash_table, loaded_files, new_files);
            return FAILURE;
        }
        if (ret != 1)
        {
            while (getchar() != '\n');      /* discard bad input */
            option = 0;
        }

        switch (option)
        {
            case 1:
                display_database(hash_table);
                break;
            case 2:
                printf("Enter the word to search: ");
                if (scanf("%255s", input) != 1)
                {
                    cleanup(hash_table, loaded_files, new_files);
                    return FAILURE;
                }
                search_database(hash_table, input);
                break;
            case 3:
                printf("Enter the file name to save: ");
                if (scanf("%255s", input) != 1)
                {
                    cleanup(hash_table, loaded_files, new_files);
                    return FAILURE;
                }
                if (save_database(hash_table, input) == FAILURE)
                {
                    printf("failed to save the database to %s\n", input);
                    cleanup(hash_table, loaded_files, new_files);
                    return FAILURE;
                }
                printf("database saved to %s successfully\n", input);
                cleanup(hash_table, loaded_files, new_files);
                return SUCCESS;
            default:
                printf("invalid option\n");
        }
    }
}
