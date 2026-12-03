#ifndef LISTA_H
#define LISTA_H

#include <stddef.h>

/* Um verbete do dicionario. */
typedef struct {
    char *palavra;     /* forma original, com acento */
    char *chave;       /* forma dobrada: minuscula, sem acento (busca) */
    char *exata;       /* forma minuscula com acento (identidade) */
    char *classe;      /* substantivo, verbo, ... */
    char *significado;
} Verbete;

/* No da lista duplamente encadeada. */
typedef struct NoLista {
    Verbete dados;
    struct NoLista *ant;
    struct NoLista *prox;
} NoLista;

typedef struct {
    NoLista *inicio;
    NoLista *fim;
    size_t tamanho;
} Lista;

void lista_iniciar(Lista *l);

/* Libera os textos de um verbete. */
void verbete_liberar(Verbete *v);

/* Copia os textos e insere no fim. Devolve o no criado, ou NULL sem memoria. */
NoLista *lista_inserir_fim(Lista *l, const char *palavra, const char *chave,
                           const char *exata, const char *classe, const char *significado);

/* Busca pela chave dobrada. NULL se nao houver. */
NoLista *lista_buscar(const Lista *l, const char *chave);

/* Primeiro no com a chave dobrada cuja forma exata coincide. NULL se nao houver. */
NoLista *lista_buscar_exata(const Lista *l, const char *chave, const char *exata);

/* Desenlaca o no e libera. 0 ok, -1 no invalido. */
int lista_remover_no(Lista *l, NoLista *no);

void lista_liberar(Lista *l);

void lista_percorrer(const Lista *l, void (*cb)(const Verbete *, void *), void *ctx);

#endif
