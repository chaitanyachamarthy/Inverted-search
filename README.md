# Inverted Search

A command-line inverted index written in C. It reads text files and, for every word, records **which files contain it and how many times**. You can then display the index, search for a word, and save the index to a file so it can be loaded again later.

## How it works

The index is a hash table of 27 buckets (one per starting letter `a`–`z`, plus one for everything else). Each bucket holds a linked list of words, and each word holds a linked list of the files it appears in.

For the full data-structure diagrams and a flowchart of every operation, see [DESIGN.md](DESIGN.md).

## Project structure

| File | Purpose |
|---|---|
| `main.c` | command-line handling, prompts, menu loop, cleanup |
| `data_base.c` | create, display, search, save, load and free operations |
| `data_base.h` | constants, structures and prototypes |
| `file1.txt`, `file2.txt` | sample input files |
| `Makefile` | build rules |
| `DESIGN.md` | design notes and flowcharts |

## Build

```bash
make
```

Or without make:

```bash
gcc -Wall -Wextra main.c data_base.c -o inverted_search
```

## Usage

```bash
./inverted_search file1.txt file2.txt
```

1. You are asked whether to **load an existing database** (a file saved earlier). Files already in it are ignored on the command line.
2. Command-line files must be `.txt` and must exist. Invalid names stop the program, missing files are skipped, duplicates are ignored.
3. You are asked whether to **create the database** from the new files.
4. A menu is shown:

| Option | Action |
|---|---|
| 1 | display the whole index as a table |
| 2 | search for a word |
| 3 | save the database to a `.txt` file and exit |

### Example

```
$ ./inverted_search file1.txt file2.txt
Do you want to load an existing database? (y/n): n
Do you want to create the database? (y/n): y
database created successfully
1. display
2. search
3. save & exit
Enter the operation: 2
Enter the word to search: hello
word hello is present in 2 files
In file1.txt => 2 times
In file2.txt => 2 times
```

### Saved file format

One line per word:

```
#index;word;file_count;file1;count1;file2;count2;#
```

## Known limitations

- Search and word matching are case-sensitive (`Hello` and `hello` are different words).
- Words are split on whitespace only, so punctuation stays attached (`fine!` is a word).
- Loading a database that overlaps with data already loaded does not merge duplicate words.
