#ifndef HASH_H
#define HASH_H

#include <stddef.h>
#include "lista.h"

/* Entrada da corrente de um balde. Apenas aponta para o no da lista.
   A chave de posicionamento e a dobrada; entradas vizinhas podem ser
   palavras que so diferem por acento. */
typedef struct EntradaHash {
    const char *chave;      /* aponta para no->dados.chave */
    NoLista *no;
    struct EntradaHash *prox;
} EntradaHash;

typedef struct {
    EntradaHash **baldes;
    size_t capacidade;
    size_t tamanho;
} TabelaHash;

#define HASH_CAPACIDADE_INICIAL 16

/* FNV-1a de 64 bits sobre a chave dobrada. */
unsigned long long hash_fnv1a(const char *texto);

int hash_iniciar(TabelaHash *h, size_t capacidade_inicial);
void hash_liberar(TabelaHash *h);

/* Insere sem checar duplicata. 0 ok, -1 sem memoria. */
int hash_inserir(TabelaHash *h, const char *chave, NoLista *no);

/* Qualquer verbete com a chave (tolerante a acento). NULL se nao houver. */
NoLista *hash_buscar(const TabelaHash *h, const char *chave);

/* Verbete com a chave e a forma exata (identidade da palavra). */
NoLista *hash_buscar_exata(const TabelaHash *h, const char *chave, const char *exata);

/* Remove o no indicado. 0 ok, -1 nao encontrado. */
int hash_remover(TabelaHash *h, const NoLista *no);

size_t hash_tamanho(const TabelaHash *h);
size_t hash_capacidade(const TabelaHash *h);

/* Quantos baldes tem pelo menos uma entrada. */
size_t hash_baldes_usados(const TabelaHash *h);

#endif
