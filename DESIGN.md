# Inverted Search – Design & Flow

An inverted index over text files: for every word it records **which files contain it and how many times**.
The index is a hash table (one bucket per starting letter) of linked lists.

Diagrams are written in Mermaid, which GitHub renders automatically.

---

## 1. Project files

| File | Role |
|---|---|
| `data_base.h` | constants, structures, function prototypes |
| `data_base.c` | all database operations (create, display, search, save, update, free) |
| `main.c` | command-line handling, user prompts, menu loop, cleanup |

---

## 2. Data structures

```text
hash_table[27]  mainnode_t  (chained horizontally through link)
+------+
| [0]  |---> NULL
+------+     +------------+-------+------+---------+       +------------+-------+------+---------+
| ...  |     | file_count | word  | link | sublink |       | file_count | word  | link | sublink |
+------+     +------------+-------+------+---------+       +------------+-------+------+---------+
| [7]  |---->|     2      | hello |  *   |    *    |------>|     1      | how   | NULL |    *    |
+------+     +------------+-------+------+---------+       +------------+-------+------+---------+
| ...  |                                      |                                             |
+------+                                      v                                             v
| [26] |---> NULL           +------------+-----------+------+             +------------+-----------+------+
+------+                    | word_count | file      | link |             | word_count | file      | link |
                            +------------+-----------+------+             +------------+-----------+------+
                            |     2      | file1.txt |  *   |             |     1      | file1.txt | NULL |
                            +------------+-----------+------+             +------------+-----------+------+
                                                        |
                                                        v
                            +------------+-----------+------+
                            | word_count | file      | link |
                            +------------+-----------+------+
                            |     2      | file2.txt | NULL |
                            +------------+-----------+------+
```

- **`hash_table`** – a vertical array of 27 `hash_t` entries; each entry only holds `link`, the head of that bucket's word list (or `NULL`).
- **`mainnode_t`** – one per distinct word, laid out horizontally. Members: `file_count`, `word`, `link` (next word in the same bucket), `sublink` (first file of this word).
- **`subnode_t`** – hangs vertically below its `mainnode_t`, one per file containing the word. Members: `word_count`, `file`, `link` (next file for the same word).
- The example above shows bucket `[7]` (words starting with `h`): `hello` is in 2 files (2 times each), `how` is in 1 file.

| Structure | Fields | Purpose |
|---|---|---|
| `file_list_t` | `name[256]`, `link` | list of file names to index |
| `mainnode_t` | `file_count`, `word[256]`, `sublink`, `link` | one node per distinct word; `link` chains words in the same bucket |
| `subnode_t` | `word_count`, `file[256]`, `link` | one node per (word, file) pair |
| `hash_t` | `link` | head of a bucket's word list |

**Hash index:** first letter of the word, `'a'..'z'` (case-insensitive) → `0..25`; anything else → `26`.

---

## 3. Overall flow (`main`)

```mermaid
flowchart TD
    A([Start]) --> B{"Load an existing<br/>database? y/n"}
    B -->|yes| C["Read database file name"]
    C --> D["update_database()"]
    D -->|failed| X1["print error, cleanup, exit"]
    D -->|ok| E["print: loaded successfully"]
    B -->|no| F
    E --> F["For each command-line file"]
    F --> G{"ends with .txt?"}
    G -->|no| X1
    G -->|yes| H{"file exists?"}
    H -->|no| I["print: file not exist, skip"] --> F
    H -->|yes| J{"already in loaded list<br/>or new list?"}
    J -->|yes| K["print: ignoring, skip"] --> F
    J -->|no| L["append to new_files list"] --> F
    F -->|all processed| M{"Create the<br/>database? y/n"}
    M -->|yes| N["create_database(new_files)"]
    N -->|failed| X1
    N -->|ok| O["print: created successfully"]
    M -->|no| P
    O --> P["Menu"]
    P --> Q{"option"}
    Q -->|1| R["display_database()"] --> P
    Q -->|2| S["read word → search_database()"] --> P
    Q -->|3| T["read file name → save_database()"]
    Q -->|other| U["print: invalid option"] --> P
    T -->|failed| X1
    T -->|ok| V["print: saved successfully<br/>cleanup, exit"]
    X1 --> Z([End])
    V --> Z
```

Every exit after allocation goes through `cleanup()` → `free_database()` + `free_file_list()` ×2.

---

## 4. Function flows

### 4.1 `create_database(hash_table, head)`

```mermaid
flowchart TD
    A(["for each file in list"]) --> B{"fopen ok?"}
    B -->|no| B1["print error, skip file"] --> A
    B -->|yes| C["read next word<br/>fscanf"]
    C -->|none left| C1["fclose, next file"] --> A
    C --> D["index = first letter → 0..26"]
    D --> E{"bucket empty?"}
    E -->|yes| F["create_main_node()<br/>set as bucket head"] --> C
    E -->|no| G["search bucket for word"]
    G --> H{"word found?"}
    H -->|no| I["create_main_node()<br/>append to bucket"] --> C
    H -->|yes| J["search word's sub list<br/>for this file"]
    J --> K{"file found?"}
    K -->|yes| L["word_count++"] --> C
    K -->|no| M["create_sub_node()<br/>append, file_count++"] --> C
```

Allocation failure at any point: `fclose`, return `FAILURE`. Otherwise returns `SUCCESS`.

### 4.2 `display_database(hash_table)`

```mermaid
flowchart TD
    A(["start"]) --> B{"any bucket<br/>non-empty?"}
    B -->|no| C["print: database is empty<br/>return FAILURE"]
    B -->|yes| D["print border + header + border"]
    D --> E["for index 0..26"]
    E --> F["for each main node"]
    F --> G["for each sub node"]
    G --> H["first row: index, file_count, word<br/>other rows: blank columns<br/>always: word_count, file"]
    H --> I["after the word's rows: print border"]
    I --> F
```

Word and file columns are `COL_W` (30) characters wide; longer text is cut.

### 4.3 `search_database(hash_table, word)`

```mermaid
flowchart TD
    A(["start"]) --> B["index = first letter → 0..26"]
    B --> C["walk bucket's word list"]
    C --> D{"strcmp == 0?"}
    D -->|yes| E["print: present in N files<br/>print each file => count times<br/>return SUCCESS"]
    D -->|no, more nodes| C
    D -->|end of list| F["print: not found<br/>return FAILURE"]
```

### 4.4 `save_database(hash_table, file_name)`

```mermaid
flowchart TD
    A(["start"]) --> B{"name contains .txt?"}
    B -->|no| B1["print: invalid, ask again"] --> B
    B -->|yes| C{"fopen for write ok?"}
    C -->|no| C1["print error<br/>return FAILURE"]
    C -->|yes| D["for every bucket and word"]
    D --> E["write one line per word"]
    E --> D
    D -->|done| F["fclose, return SUCCESS"]
```

Saved line format (one per word):

```
#index;word;file_count;file1;count1;file2;count2;#
#7;hello;2;file1.txt;3;file2.txt;1;#
```

### 4.5 `update_database(hash_table, head, file_name)`  – load a saved database

```mermaid
flowchart TD
    A(["start"]) --> B{"fopen ok?"}
    B -->|no| B1["return FAILURE"]
    B -->|yes| C["read next line"]
    C -->|EOF| Z["fclose, return SUCCESS"]
    C --> D{"starts with '#'?"}
    D -->|no| C
    D -->|yes| E["split by ';' → index, word, file_count"]
    E --> F{"index 0..26 and<br/>fields present?"}
    F -->|no| C
    F -->|yes| G["create main node"]
    G --> H["repeat file_count times:<br/>read file + count, create sub node,<br/>append to sub list"]
    H --> I["add_unique_file(file)<br/>to the loaded-files list"]
    I --> J["append main node to<br/>bucket's list"] --> C
```

The loaded-files list is what lets `main` ignore command-line files that are already in the database.

### 4.6 Helper & cleanup functions

| Function | What it does |
|---|---|
| `create_sub_node(file)` | allocates a sub node with `word_count = 1` |
| `create_main_node(word, file)` | allocates a main node (`file_count = 1`) plus its first sub node; frees the main node if the sub node fails |
| `add_unique_file(head, name)` | appends a file name to a list only if it isn't already there |
| `print_border()` | prints one table border line |
| `in_list(head, name)` (main.c) | returns 1 if a name is already in a list |
| `free_file_list(head)` | frees a file-name list |
| `free_database(hash_table)` | frees all main and sub nodes, resets every bucket to `NULL` |
| `cleanup(...)` (main.c) | calls the three free functions above |

---

## 5. Example

`file1.txt`: `hello how are you`  `file2.txt`: `hello i am fine`

```
./inverted_search file1.txt file2.txt
```

| Index | File_count | Word | Word_count | File_name |
|---|---|---|---|---|
| 7 | 2 | hello | 1 | file1.txt |
|   |   |       | 1 | file2.txt |
| 7 | 1 | how   | 1 | file1.txt |
| 0 | 1 | are   | 1 | file1.txt |

(Words appear grouped by bucket index, in the order they were first seen.)
