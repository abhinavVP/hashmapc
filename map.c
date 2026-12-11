#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define MAX_BUCKET_LENGTH 8
#define NO_OF_BUCKETS 8
#define LOAD_FACTOR 6.5

typedef struct {
    char* key;
    char* value;
} kvpair;

struct bucket {
    int hashcodes[MAX_BUCKET_LENGTH];
    uint n_entries;
    kvpair pairs[MAX_BUCKET_LENGTH];
};

typedef struct {
    uint64_t hash_seed;
    uint_fast32_t length;
    uint8_t log_num_buckets;
    struct bucket* buckets;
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
    
    m->buckets = malloc(sizeof(struct bucket));
    if (m->buckets == NULL) return NULL;

    m->buckets[0].n_entries = 0;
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

void init_new_buckets(map_header* m, int old, int new) {
    for (int i=old; i<new; i++) {
        m->buckets[i].n_entries = 0;
    }
}

int resize(map_header* m) {
    int old_nb = 1 << m->log_num_buckets;
    int new_nb = 1 << ++(m->log_num_buckets);
    m->buckets = reallocarray(m->buckets, new_nb, sizeof(struct bucket));
    if (m->buckets == NULL) return -1;
    init_new_buckets(m, old_nb, new_nb);
    
    for (int b=0; b<new_nb; b++) {
        for (int h=0; h<m->buckets[b].n_entries; h++) {
            int new_b = m->buckets[b].hashcodes[h] % new_nb;
            if (new_b != b) {
                struct bucket bkt = m->buckets[new_b];
                bkt.hashcodes[bkt.n_entries] = m->buckets[b].hashcodes[h];
                // TODO: CONVERT THE HASHCODE AND KVPAIR ARRAYS INTO A SINGLE LINKEDLIST
            }
        }
    }
}

int put(Hashmap* m, char* key, char* value) {
    int hashcode = hash(key, m->hash_seed);
    int nb = 1 << m->log_num_buckets;
    int bucket_i = hashcode % nb;

    if (m->buckets->n_entries == MAX_BUCKET_LENGTH) return -2; // impl buckets grow
    
    int i=0;
    while (i < m->buckets[bucket_i].n_entries) {
        if (m->buckets[bucket_i].hashcodes[i] == hashcode) break;
        i++;
    }

    // printf("put : i = %d; n_entries = %d; key = %s\n", i, m->buckets->n_entries, key);
    
    if (i < m->buckets[bucket_i].n_entries) {
        char* v = malloc_and_get(value);
        if (v == NULL) return -1;
        m->buckets[bucket_i].pairs[i].value = v;
        return 0;
    } else {
        char* v = malloc_and_get(value);
        char* k = malloc_and_get(key);
        if (k == NULL || v == NULL) return -1;
        m->buckets[bucket_i].hashcodes[i] = hashcode;
        m->buckets[bucket_i].pairs[i].key = k;
        m->buckets[bucket_i].pairs[i].value = v;
        m->buckets[bucket_i].n_entries++;
        m->length++;
        return 0;
    }    
}

char* get(Hashmap* m, char* key) {
    int hashcode = hash(key, m->hash_seed);
    int n_buckets = 1 << m->log_num_buckets;
    int bucket_i = hashcode % n_buckets;

    int i=0;
    while (i < m->buckets[bucket_i].n_entries) {
        if (m->buckets[bucket_i].hashcodes[i] == hashcode) break;
        i++;
    }

    // printf("get : i = %d; n_entries = %d; key = %s\n", i, m->buckets->n_entries, key);

    if (i >= m->buckets[bucket_i].n_entries) return NULL;
    else return m->buckets[bucket_i].pairs[i].value;
}

void free_buckets(struct bucket* buckets, int cap) {
    if (buckets == NULL) return;

    for (uint i = 0; i < cap; i++) {
        for (uint j = 0; j < buckets[i].n_entries; j++) {
            free(buckets[i].pairs[j].key);
            free(buckets[i].pairs[j].value);
        }
    }

    free(buckets);
}

void close(Hashmap* m) {
    free_buckets(m->buckets, 1 << m->log_num_buckets);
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
    
    print(m, "foo");
    print(m, "hello");
    print(m, "goat");
    print(m, "cr7");
    print(m, "404");

    put(m, "goat", "abhi");
    print(m, "goat");
    
    close(m);
    
    return 0;
}