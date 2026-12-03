#ifndef TRIE_H
#define TRIE_H

#include <stddef.h>
#include "lista.h"

/* Verbetes que terminam no mesmo no. Palavras que so diferem por acento
   compartilham a chave dobrada, entao o no guarda uma corrente delas. */
typedef struct NoTrieValor {
    NoLista *no;
    struct NoTrieValor *prox;
} NoTrieValor;

/* No da trie. Filhos em vetor ordenado pelo rotulo (ASCII dobrado). */
typedef struct NoTrie {
    struct NoTrie *pai;
    char rotulo;             /* caractere que levou a este no */
    NoTrieValor *valores;    /* verbetes que terminam aqui */
    struct NoTrie **filhos;
    size_t nfilhos;
    size_t capacidade;
} NoTrie;

typedef struct {
    NoTrie *raiz;
    size_t palavras;
    size_t nos;
} Trie;

int trie_iniciar(Trie *t);
void trie_liberar(Trie *t);

/* Insere a chave apontando para o no. 0 ok, -1 sem memoria. */
int trie_inserir(Trie *t, const char *chave, NoLista *no);

/* Primeiro verbete da chave. NULL se nao houver. */
NoLista *trie_buscar(const Trie *t, const char *chave);

/* 1 se o no especifico esta sob a chave. */
int trie_contem(const Trie *t, const char *chave, const NoLista *no);

/* Remove o no da chave e poda nos orfaos. 0 ok, -1 nao encontrado. */
int trie_remover(Trie *t, const char *chave, const NoLista *no);

/* Palavras com o prefixo, em ordem lexicografica.
   Aloca *saida (NULL quando vazio). 0 ok, -1 sem memoria. */
int trie_prefixo(const Trie *t, const char *prefixo, NoLista ***saida, size_t *quantidade);

size_t trie_tamanho(const Trie *t);
size_t trie_nos(const Trie *t);

#endif
