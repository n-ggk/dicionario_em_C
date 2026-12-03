#include "hash.h"

#include <stdlib.h>
#include <string.h>

unsigned long long hash_fnv1a(const char *texto)
{
    unsigned long long h = 1469598103934665603ULL;
    const unsigned char *p = (const unsigned char *)texto;

    while (*p != '\0') {
        h ^= (unsigned long long)*p++;
        h *= 1099511628211ULL;
    }
    return h;
}

static size_t indice_de(const TabelaHash *h, const char *chave)
{
    return (size_t)(hash_fnv1a(chave) % (unsigned long long)h->capacidade);
}

int hash_iniciar(TabelaHash *h, size_t capacidade_inicial)
{
    if (capacidade_inicial == 0) {
        capacidade_inicial = HASH_CAPACIDADE_INICIAL;
    }
    h->baldes = calloc(capacidade_inicial, sizeof(EntradaHash *));
    if (h->baldes == NULL) {
        return -1;
    }
    h->capacidade = capacidade_inicial;
    h->tamanho = 0;
    return 0;
}

void hash_liberar(TabelaHash *h)
{
    size_t i;

    if (h->baldes != NULL) {
        for (i = 0; i < h->capacidade; i++) {
            EntradaHash *atual = h->baldes[i];
            while (atual != NULL) {
                EntradaHash *seguinte = atual->prox;
                free(atual);
                atual = seguinte;
            }
        }
    }
    free(h->baldes);
    h->baldes = NULL;
    h->capacidade = 0;
    h->tamanho = 0;
}

/* Dobra a capacidade e redistribui as entradas. 0 ok, -1 sem memoria. */
static int redimensionar(TabelaHash *h, size_t nova_capacidade)
{
    EntradaHash **novos;
    size_t i;

    novos = calloc(nova_capacidade, sizeof(EntradaHash *));
    if (novos == NULL) {
        return -1;
    }
    for (i = 0; i < h->capacidade; i++) {
        EntradaHash *atual = h->baldes[i];
        while (atual != NULL) {
            EntradaHash *seguinte = atual->prox;
            size_t destino = (size_t)(hash_fnv1a(atual->chave) %
                                      (unsigned long long)nova_capacidade);
            atual->prox = novos[destino];
            novos[destino] = atual;
            atual = seguinte;
        }
    }
    free(h->baldes);
    h->baldes = novos;
    h->capacidade = nova_capacidade;
    return 0;
}

int hash_inserir(TabelaHash *h, const char *chave, NoLista *no)
{
    size_t indice;
    EntradaHash *entrada;

    if (h->capacidade == 0) {
        if (hash_iniciar(h, HASH_CAPACIDADE_INICIAL) != 0) {
            return -1;
        }
    }
    /* Fator de carga 0,75: cresce antes de ficar cheia. */
    if ((h->tamanho + 1) * 4 > h->capacidade * 3) {
        if (redimensionar(h, h->capacidade * 2) != 0) {
            return -1;
        }
    }
    entrada = malloc(sizeof(EntradaHash));
    if (entrada == NULL) {
        return -1;
    }
    indice = indice_de(h, chave);
    entrada->chave = chave;
    entrada->no = no;
    entrada->prox = h->baldes[indice];
    h->baldes[indice] = entrada;
    h->tamanho++;
    return 0;
}

NoLista *hash_buscar(const TabelaHash *h, const char *chave)
{
    EntradaHash *atual;

    if (h == NULL || h->capacidade == 0) {
        return NULL;
    }
    for (atual = h->baldes[indice_de(h, chave)]; atual != NULL; atual = atual->prox) {
        if (strcmp(atual->chave, chave) == 0) {
            return atual->no;
        }
    }
    return NULL;
}

NoLista *hash_buscar_exata(const TabelaHash *h, const char *chave, const char *exata)
{
    EntradaHash *atual;

    if (h == NULL || h->capacidade == 0) {
        return NULL;
    }
    for (atual = h->baldes[indice_de(h, chave)]; atual != NULL; atual = atual->prox) {
        if (strcmp(atual->chave, chave) == 0 &&
            strcmp(atual->no->dados.exata, exata) == 0) {
            return atual->no;
        }
    }
    return NULL;
}

int hash_remover(TabelaHash *h, const NoLista *no)
{
    size_t indice;
    EntradaHash *atual;
    EntradaHash *anterior = NULL;

    if (h == NULL || h->capacidade == 0 || no == NULL) {
        return -1;
    }
    indice = indice_de(h, no->dados.chave);
    atual = h->baldes[indice];
    while (atual != NULL) {
        if (atual->no == no) {
            if (anterior == NULL) {
                h->baldes[indice] = atual->prox;
            } else {
                anterior->prox = atual->prox;
            }
            free(atual);
            h->tamanho--;
            return 0;
        }
        anterior = atual;
        atual = atual->prox;
    }
    return -1;
}

size_t hash_tamanho(const TabelaHash *h)
{
    return h->tamanho;
}

size_t hash_capacidade(const TabelaHash *h)
{
    return h->capacidade;
}

size_t hash_baldes_usados(const TabelaHash *h)
{
    size_t i;
    size_t usados = 0;

    for (i = 0; i < h->capacidade; i++) {
        if (h->baldes[i] != NULL) {
            usados++;
        }
    }
    return usados;
}
