#include"data_base.h"

/* create a sub node for file with word_count 1 */
static subnode_t *create_sub_node(const char *file)
{
    subnode_t *new_sub = malloc(sizeof *new_sub);
    if (new_sub == NULL)
        return NULL;

    new_sub->word_count = 1;
    snprintf(new_sub->file, sizeof new_sub->file, "%s", file);
    new_sub->link = NULL;

    return new_sub;
}

/* create a main node for word along with its first sub node for file */
static mainnode_t *create_main_node(const char *word, const char *file)
{
    mainnode_t *new_main = malloc(sizeof *new_main);
    if (new_main == NULL)
        return NULL;

    subnode_t *new_sub = create_sub_node(file);
    if (new_sub == NULL)
    {
        free(new_main);              /* avoid leaking the first allocation */
        return NULL;
    }

    new_main->file_count = 1;
    snprintf(new_main->word, sizeof new_main->word, "%s", word);
    new_main->sublink = new_sub;
    new_main->link = NULL;

    return new_main;
}

int create_database(hash_t *hash_table, file_list_t *head)
{
    while(head != NULL)
    {
        FILE *fp = fopen(head->name, "r");
        if(fp == NULL){
            perror("fopen");
            printf("ERROR: failed to open file %s, skipping it\n", head->name);
            head = head->link;
            continue;
        }
        char word[256];
        while(fscanf(fp,"%255s", word) == 1)
        {
            int index = tolower((unsigned char)word[0]) - 'a';
            if(index < 0 || index >= 26)
                index = 26;

            if(hash_table[index].link == NULL)
            {
                mainnode_t *new_main = create_main_node(word, head->name);
                if (new_main == NULL)
                {
                    fclose(fp);
                    return FAILURE;
                }

                hash_table[index].link = new_main;    /* attach only after everything succeeded */
            }
            else
            {
                mainnode_t *main_prev = NULL, *main_cur = hash_table[index].link;

                while(main_cur){        // check whether word is present
                    if(strcmp(main_cur->word, word) == 0)
                        break;
                    main_prev = main_cur;
                    main_cur = main_cur->link;
                }

                if(main_cur == NULL)        //not present create a node and link at index list.
                {
                    mainnode_t *new_main = create_main_node(word, head->name);
                    if (new_main == NULL)
                    {
                        fclose(fp);
                        return FAILURE;
                    }

                    main_prev->link = new_main;
                }
                else        //word already exist.
                {
                    subnode_t *sub_prev = NULL, *sub_cur = main_cur->sublink;
                    while(sub_cur){               //check whether same file.
                        if(strcmp(sub_cur->file, head->name) == 0)
                            break;
                        sub_prev = sub_cur;
                        sub_cur = sub_cur->link;
                    }

                    if(sub_cur == NULL){        //new file for this word.
                        subnode_t *new_sub = create_sub_node(head->name);
                        if(new_sub == NULL)
                        {
                            fclose(fp);
                            return FAILURE;
                        }

                        sub_prev->link = new_sub;
                        main_cur->file_count++;     //count only new files
                    }
                    else        //file already exist.
                    {
                        sub_cur->word_count++;    //update word count;
                    }
                }
            }
        }
        fclose(fp);
        head = head->link;
    }
    return SUCCESS;
}

#define COL_W 30    /* width of the Word and File_name columns (longer text is cut) */

/* print a table border line */
static void print_border(void)
{
    printf("+-------+------------+-");
    for (int i = 0; i < COL_W; i++) putchar('-');
    printf("-+------------+-");
    for (int i = 0; i < COL_W; i++) putchar('-');
    printf("-+\n");
}

int display_database(hash_t *hash_table)
{
    int total = 0;
    for (int i = 0; i < HASH_SIZE; i++)
        if (hash_table[i].link)
            total++;

    if (total == 0)
    {
        printf("database is empty, nothing to display\n");
        return FAILURE;
    }

    print_border();
    printf("| %-5s | %-10s | %-*s | %-10s | %-*s |\n",
           "Index", "File_count", COL_W, "Word", "Word_count", COL_W, "File_name");
    print_border();

    for (int i = 0; i < HASH_SIZE; i++)
    {
        for (mainnode_t *main_cur = hash_table[i].link; main_cur; main_cur = main_cur->link)
        {
            int first = 1;
            for (subnode_t *sub_cur = main_cur->sublink; sub_cur; sub_cur = sub_cur->link)
            {
                if (first)
                    printf("| %-5d | %-10d | %-*.*s | %-10d | %-*.*s |\n", i, main_cur->file_count,
                           COL_W, COL_W, main_cur->word, sub_cur->word_count, COL_W, COL_W, sub_cur->file);
                else    /* blank main columns for further files of the same word */
                    printf("| %-5s | %-10s | %-*s | %-10d | %-*.*s |\n", "", "",
                           COL_W, "", sub_cur->word_count, COL_W, COL_W, sub_cur->file);
                first = 0;
            }
            print_border();
        }
    }
    return SUCCESS;
}

int save_database(hash_t *hash_table, char *file_name)
{
    while(!strstr(file_name, ".txt")){
        printf("invalid file to create database. try again!\n");
        printf("Enter the file name to save: ");
        if(scanf("%255s", file_name)!= 1)
            return FAILURE;
    }

    FILE *db = fopen(file_name, "w");
    if(db == NULL)
    {
        printf("failed to open %s for writing\n", file_name);
        return FAILURE;
    }

    for (int i = 0; i < HASH_SIZE; i++)
    {
        mainnode_t *main_cur = hash_table[i].link;
        while (main_cur)
        {
            subnode_t *sub_cur = main_cur->sublink;

            fprintf(db, "#%d;%s;%d;", i, main_cur->word, main_cur->file_count);
            while (sub_cur)
            {
                fprintf(db, "%s;%d;", sub_cur->file, sub_cur->word_count);
                sub_cur = sub_cur->link;
            }
            fprintf(db, "#\n");
            main_cur = main_cur->link;
        }
    }
    fclose(db);
    return SUCCESS;
}

int search_database(hash_t *hash_table, char *word)
{
    int index = tolower((unsigned char)word[0]) - 'a';
    if(index < 0 || index >= 26)
        index = 26;
    mainnode_t *main_cur = hash_table[index].link;
    while(main_cur)
    {
        if(strcmp(main_cur->word, word) == 0)
        {
            printf("word %s is present in %d files\n", word, main_cur->file_count);
            subnode_t *sub_cur = main_cur->sublink;
            while(sub_cur)
            {
                printf("In %s => %d times\n", sub_cur->file, sub_cur->word_count);

                sub_cur = sub_cur->link;
            }
            return SUCCESS;
        }
        main_cur = main_cur->link;
    }

    printf("word %s not found in the data base\n", word);
    return FAILURE;
}

/* add filename to the list only if it isn't already there */
static int add_unique_file(file_list_t **head, const char *name)
{
    file_list_t *cur = *head, *tail = NULL;

    while (cur)
    {
        if (strcmp(cur->name, name) == 0)
            return SUCCESS;            /* already present */
        tail = cur;
        cur = cur->link;
    }

    file_list_t *new_node = malloc(sizeof *new_node);
    if (new_node == NULL)
        return FAILURE;

    snprintf(new_node->name, sizeof new_node->name, "%s", name);
    new_node->link = NULL;

    if (tail) tail->link = new_node;
    else      *head = new_node;

    return SUCCESS;
}

int update_database(hash_t *hash_table, file_list_t **head, char *file_name)
{
    FILE *fp = fopen(file_name, "r");
    if (fp == NULL)
        return FAILURE;

    char line[1024];

    while (fgets(line, sizeof line, fp))
    {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '#')
            continue;                               /* skip malformed lines */

        /* #index;word;file_count;file;word_count;...;# */
        char *token = strtok(line + 1, ";");
        if (token == NULL) continue;
        int index = atoi(token);
        if (index < 0 || index >= HASH_SIZE) continue;

        char *word = strtok(NULL, ";");
        char *count_str = strtok(NULL, ";");
        if (word == NULL || count_str == NULL) continue;
        int file_count = atoi(count_str);

        mainnode_t *new_main = malloc(sizeof *new_main);
        if (new_main == NULL) { fclose(fp); return FAILURE; }

        new_main->file_count = file_count;
        snprintf(new_main->word, sizeof new_main->word, "%s", word);
        new_main->sublink = NULL;
        new_main->link = NULL;

        subnode_t *sub_tail = NULL;

        for (int i = 0; i < file_count; i++)
        {
            char *file = strtok(NULL, ";");
            char *word_count_str = strtok(NULL, ";");
            if (file == NULL || word_count_str == NULL)
                break;

            subnode_t *new_sub = create_sub_node(file);
            if (new_sub == NULL) { fclose(fp); return FAILURE; }

            new_sub->word_count = atoi(word_count_str);

            if (sub_tail) sub_tail->link = new_sub;             /* append, keeps file order */
            else          new_main->sublink = new_sub;
            sub_tail = new_sub;

            if (add_unique_file(head, file) == FAILURE)
            {
                fclose(fp);
                return FAILURE;
            }
        }

        /* append main node at the end of hash_table[index]'s chain */
        if (hash_table[index].link == NULL)
            hash_table[index].link = new_main;
        else
        {
            mainnode_t *main_tail = hash_table[index].link;
            while (main_tail->link)
                main_tail = main_tail->link;
            main_tail->link = new_main;
        }
    }

    fclose(fp);
    return SUCCESS;
}

/* free every node of a filename list */
void free_file_list(file_list_t *head)
{
    while (head)
    {
        file_list_t *next = head->link;
        free(head);
        head = next;
    }
}

/* free all main nodes and their sub nodes, leaving the table empty */
void free_database(hash_t *hash_table)
{
    for (int i = 0; i < HASH_SIZE; i++)
    {
        mainnode_t *main_cur = hash_table[i].link;
        while (main_cur)
        {
            mainnode_t *main_next = main_cur->link;
            subnode_t *sub_cur = main_cur->sublink;
            while (sub_cur)
            {
                subnode_t *sub_next = sub_cur->link;
                free(sub_cur);
                sub_cur = sub_next;
            }
            free(main_cur);
            main_cur = main_next;
        }
        hash_table[i].link = NULL;
    }
}
