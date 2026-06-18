#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define MAX_WORDS 2000
#define MAX_WORD_LEN 100
#define HASH_TABLE_SIZE 1009

const char *stop_words[] = {"the", "a", "an", "and", "or", "but", "in", "on", "at", "to", "for", "with", "is", "are", "it", "of", "this", "that"};
const int num_stop_words = 18;

int is_stop_word(const char *word) {
    for (int i = 0; i < num_stop_words; i++) {
        if (strcmp(word, stop_words[i]) == 0) return 1;
    }
    return 0;
}

typedef struct HashNode {
    char word[MAX_WORD_LEN];
    int freq1; 
    int freq2; 
    struct HashNode *next; 
} HashNode;

HashNode* hash_table[HASH_TABLE_SIZE];

unsigned int simple_hash(const char *str) {
    unsigned int hash = 0;
    while (*str) {
        hash = hash + *str;
        str++;
    }
    return hash % HASH_TABLE_SIZE;
}

void init_hash_table() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        hash_table[i] = NULL;
    }
}

void insert_hash(const char *word, int doc_id) {
    unsigned int index = simple_hash(word);

    HashNode *current = hash_table[index];
    while (current != NULL) {
        if (strcmp(current->word, word) == 0) {
            if (doc_id == 1) current->freq1++;
            else current->freq2++;
            return;
        }
        current = current->next;
    }
    
    HashNode *new_node = (HashNode*)malloc(sizeof(HashNode));
    strcpy(new_node->word, word);
    if (doc_id == 1) {
        new_node->freq1 = 1;
        new_node->freq2 = 0;
    } else {
        new_node->freq1 = 0;
        new_node->freq2 = 1;
    }
    
    new_node->next = hash_table[index];
    hash_table[index] = new_node;
}

typedef struct TrieNode {
    struct TrieNode *children[26];
    int is_end; 
} TrieNode;

TrieNode* create_trie_node() {
    TrieNode *node = (TrieNode*)malloc(sizeof(TrieNode));
    node->is_end = 0;
    for (int i = 0; i < 26; i++) {
        node->children[i] = NULL;
    }
    return node;
}

void insert_trie(TrieNode *root, const char *word) {
    TrieNode *current = root;
    for (int i = 0; word[i] != '\0'; i++) {
        int index = word[i] - 'a';
        if (index < 0 || index >= 26) continue; 
        if (current->children[index] == NULL) {
            current->children[index] = create_trie_node();
        }
        current = current->children[index];
    }
    current->is_end = 1;
}

int search_trie(TrieNode *root, const char *word) {
    TrieNode *current = root;
    for (int i = 0; word[i] != '\0'; i++) {
        int index = word[i] - 'a';
        if (index < 0 || index >= 26) return 0; 
        if (current->children[index] == NULL) return 0;
        current = current->children[index];
    }
    return current->is_end;
}

void preprocess(char *text) {
    for (int i = 0; text[i]; i++) {
        text[i] = tolower(text[i]);
        if (ispunct(text[i])) {
            text[i] = ' ';
        }
    }
}

char* read_file(const char* filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return NULL;
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *buffer = malloc(length + 1);
    if (!buffer) { fclose(file); return NULL; }
    size_t read_len = fread(buffer, 1, length, file);
    buffer[read_len] = '\0';
    fclose(file);
    return buffer;
}


int main() {
    char *text1 = read_file("doc1.txt");
    char *text2 = read_file("doc2.txt");
    
    if (!text1 || !text2) {
        printf("{\"error\": \"Could not read files\"}\n");
        if (text1) free(text1);
        if (text2) free(text2);
        return 1;
    }
    
    preprocess(text1);
    preprocess(text2);
    
    init_hash_table();
    TrieNode *trie_doc1 = create_trie_node();
    TrieNode *trie_doc2 = create_trie_node();
    
    int total_doc1 = 0;
    int total_doc2 = 0;
    int unique_doc1 = 0;
    int unique_doc2 = 0;
    
    char *token = strtok(text1, " \n\r\t");
    while (token != NULL) {
        if (!is_stop_word(token) && strlen(token) > 0) {
            total_doc1++;
            insert_hash(token, 1);
            if (!search_trie(trie_doc1, token)) {
                insert_trie(trie_doc1, token);
                unique_doc1++;
            }
        }
        token = strtok(NULL, " \n\r\t");
    }
    
    token = strtok(text2, " \n\r\t");
    while (token != NULL) {
        if (!is_stop_word(token) && strlen(token) > 0) {
            total_doc2++;
            insert_hash(token, 2);
            if (!search_trie(trie_doc2, token)) {
                insert_trie(trie_doc2, token);
                unique_doc2++;
            }
        }
        token = strtok(NULL, " \n\r\t");
    }

    int common_words = 0;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *current = hash_table[i];
        while (current != NULL) {
            if (search_trie(trie_doc1, current->word) && search_trie(trie_doc2, current->word)) {
                common_words++;
            }
            current = current->next;
        }
    }
    
    int union_words = unique_doc1 + unique_doc2 - common_words;
    int jaccard_similarity = 0;
    if (union_words > 0) {
        jaccard_similarity = (common_words * 100) / union_words;
    }

    long long dot_product = 0;
    long long mag1_sq = 0;
    long long mag2_sq = 0;
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *current = hash_table[i];
        while (current != NULL) {
            dot_product += (long long)(current->freq1 * current->freq2);
            mag1_sq += (long long)(current->freq1 * current->freq1);
            mag2_sq += (long long)(current->freq2 * current->freq2);
            current = current->next;
        }
    }
    
    int cosine_similarity = 0;
    if (mag1_sq > 0 && mag2_sq > 0) {
        double cosine_val = dot_product / (sqrt((double)mag1_sq) * sqrt((double)mag2_sq));
        cosine_similarity = (int)(cosine_val * 100);
    }

    printf("{\n");
    printf("  \"jaccard\": %d,\n", jaccard_similarity);
    printf("  \"cosine\": %d,\n", cosine_similarity);
    printf("  \"total_doc1\": %d,\n", total_doc1);
    printf("  \"total_doc2\": %d,\n", total_doc2);
    printf("  \"common_words\": %d\n", common_words);
    printf("}\n");
    free(text1);
    free(text2);
    return 0;
}
