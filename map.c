#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <stdint.h>

#define LOAD_FACTOR 6.5

struct node {
    uint64_t hashcode;
    char* key;
    char* value;
    struct node* next;
    struct node* prev;
};

typedef struct {
    uint n_entries;
    struct node* nodes_head;
    struct node* nodes_tail;
}bucket;

typedef struct {
    uint64_t hash_seed;
    uint_fast32_t length;
    uint8_t log_num_buckets;
    bucket* buckets;
} map_header;

typedef map_header Hashmap;

uint64_t hash(const char *str, uint64_t seed) {
    uint64_t hash = 14695981039346656037ULL ^ seed;
    
    while (*str) {
        hash ^= (unsigned char)(*str++);
        hash *= 1099511628211ULL;
    }
    return hash;
}

Hashmap* make() {
    map_header* m = malloc(sizeof(Hashmap));
    if (m == NULL) return NULL;
    
    m->buckets = malloc(sizeof(bucket));
    if (m->buckets == NULL) return NULL;

    m->buckets[0].n_entries = 0;
    m->buckets[0].nodes_head = NULL;
    m->buckets[0].nodes_tail = NULL;
    
    m->hash_seed = 0;
    m->length = 0;
    m->log_num_buckets = 0;
    
    return m;
}

char* malloc_and_get(char* str) {
    int len = strlen(str) + 1;
    char* m_str = malloc(len);
    if (m_str == NULL) return NULL;
    memcpy(m_str, str, len);
    return m_str;
}

void init_new_buckets(Hashmap* m, int oldnb, int newnb) {
    for (int i = oldnb; i < newnb; i++) {
        m->buckets[i].nodes_head = NULL;
        m->buckets[i].nodes_tail = NULL;
        m->buckets[i].n_entries = 0;
    }
}

struct node* find_node(bucket b, uint64_t hashcode) {
    struct node* curr = b.nodes_head;

    while (curr != NULL) {
        if (curr->hashcode == hashcode) break;
        curr = curr->next;
    }

    return curr;
}

struct node* initialise_node(uint64_t h, char* k, char* v) {
    struct node* new = malloc(sizeof(struct node));
    if (!new) return NULL;
    
    new->hashcode = h;
    new->key = k;
    new->value = v;
    new->next = NULL;
    new->prev = NULL;
    
    return new;
}

void append_node(bucket* b, struct node* node) {
    node->prev = b->nodes_tail;
    node->next = NULL;

    if (b->n_entries == 0) {
        b->nodes_head = node;
    } else {
        b->nodes_tail->next = node;
    }

    b->nodes_tail = node;
    b->n_entries++;
}

// only call this if there are more than one node in the bucket
void remove_node_from_bucket(bucket* b, struct node* node) {
    if (node->prev) node->prev->next = node->next;
    else b->nodes_head = node->next;

    if (node->next) node->next->prev = node->prev;
    else b->nodes_tail = node->prev;

    b->n_entries--;

    node->prev = NULL;
    node->next = NULL;
}


int resize_and_reassign(map_header* m){
    int oldnb = 1 << m->log_num_buckets;
    int newnb = 1 << (m->log_num_buckets+1);

    bucket* tmp = reallocarray(m->buckets, newnb, sizeof(bucket));
    if (!tmp) return -1;
    m->buckets = tmp;
    m->log_num_buckets++;
    
    init_new_buckets(m, oldnb, newnb);
    
    for (int bi=0; bi<oldnb; bi++) {
        struct node* curr = m->buckets[bi].nodes_head;

        while (curr) {
            struct node* next = curr->next;
        
            uint64_t h = curr->hashcode;
            int new_bi = h % newnb;
        
            if (new_bi != bi) {
                remove_node_from_bucket(&(m->buckets[bi]), curr);
                append_node(&(m->buckets[new_bi]), curr);
            }
        
            curr = next;
        }
    }
    
    return 0;
}

int put(Hashmap* m, char* key, char* value) {
    uint64_t hashcode = hash(key, m->hash_seed);
    int nb = 1 << m->log_num_buckets;
    int bi = hashcode % nb;

    struct node* node = find_node(m->buckets[bi], hashcode);

    if (node != NULL) {
        char* v = malloc_and_get(value);
        if (v == NULL) return -1;
    
        free(node->value);
        node->value = v;
        return 0;
    } else {
        bucket* b = m->buckets + bi;
        if (b->n_entries + 1 < LOAD_FACTOR) {
            char* k = malloc_and_get(key);
            if(!k) return -1;
            char* v = malloc_and_get(value);
            if (!v) {
                free(k);
                return 01;
            }
            struct node* new = initialise_node(hashcode, k, v);
            if (!new) return -1;
            append_node(b, new);
            return 0;
        } else {
            // resize buckets
            if(resize_and_reassign(m) < 0) return -1;
            return put(m, key, value);
        }     
    }
}

char* get(Hashmap* m, char* key) {
    int hashcode = hash(key, m->hash_seed);
    int nb = 1 << m->log_num_buckets;
    int bi = hashcode % nb;
   
    bucket b = m->buckets[bi];

    struct node* node = find_node(b, hashcode);
    if (!node) return NULL;
    return node->value;
}

void free_bucket(bucket* bucket) {
    struct node* curr = bucket->nodes_head;

    while (curr != NULL) {
        struct node* next = curr->next;

        free(curr->key);
        free(curr->value);
        free(curr);

        curr = next;
    }

    bucket->nodes_head = NULL;
    bucket->nodes_tail = NULL;
    bucket->n_entries = 0;
}

void free_buckets(Hashmap* m) {
    int n = 1 << m->log_num_buckets;
    
    for (int i = 0; i < n; i++) {
        free_bucket(&m->buckets[i]);
    }

    free(m->buckets);
    m->buckets = NULL;
}

void close(Hashmap* m) {
    free_buckets(m);
    free(m);
}

void print(Hashmap* m, char* key) {
    char* v = get(m, key);
    if (v == NULL) printf("%s doesnt exist in map\n", key);
    else printf("%s : %s\n", key, v);
}

int main () {
    Hashmap* m = make();
    put(m, "foo", "bar");
    put(m, "hello", "world");
    put(m, "goat", "me");
    put(m, "cr7", "siuu");
    put(m, "bar", "bar");
    put(m, "messi", "10");
    printf("no of buckets : %d\n", 1 << m->log_num_buckets);
    put(m, "son", "goku");
    printf("no of buckets : %d\n", 1 << m->log_num_buckets);

    
    print(m, "foo");
    print(m, "hello");
    print(m, "goat");
    print(m, "cr7");
    
    close(m);
    
    return 0;
}