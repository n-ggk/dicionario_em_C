#ifndef DICIONARIO_H
#define DICIONARIO_H

#include <stddef.h>
#include "lista.h"
#include "hash.h"
#include "trie.h"

/* As tres estruturas juntas. A lista e a dona dos dados. */
typedef struct {
    Lista lista;
    TabelaHash hash;
    Trie trie;
    char *arquivo;          /* caminho do arquivo CSV */
} Dicionario;

#define DIC_OK 0
#define DIC_ERRO_MEMORIA -1
#define DIC_ERRO_DUPLICADA -2
#define DIC_ERRO_INVALIDO -3
#define DIC_ERRO_ARQUIVO -4

int dic_iniciar(Dicionario *d, const char *arquivo);
void dic_liberar(Dicionario *d);

/* Insere nas tres estruturas. Codigos DIC_*. */
int dic_inserir(Dicionario *d, const char *palavra, const char *classe, const char *significado);

/* Busca pela chave e forma exata. Caixa indiferente, acento significativo. */
NoLista *dic_buscar(const Dicionario *d, const char *palavra);

/* Como dic_buscar, mas aceita qualquer variante de acento da mesma chave. */
NoLista *dic_buscar_tolerante(const Dicionario *d, const char *palavra);

/* 0 ok, -1 nao encontrada, -2 erro. */
int dic_remover(Dicionario *d, const char *palavra);

/* Sugestoes por prefixo, ordem lexicografica. 0 ok, -1 sem memoria. */
int dic_por_prefixo(const Dicionario *d, const char *prefixo, NoLista ***saida, size_t *quantidade);

size_t dic_tamanho(const Dicionario *d);
void dic_percorrer(const Dicionario *d, void (*cb)(const Verbete *, void *), void *ctx);

/* Esvazia as tres estruturas mantendo o caminho do arquivo. */
void dic_limpar(Dicionario *d);

/* Le o CSV. 0 ok, DIC_ERRO_ARQUIVO se nao abrir. */
int dic_carregar(Dicionario *d, size_t *lidas, size_t *ignoradas);

/* Grava em arquivo temporario e renomeia. 0 ok, -1 erro. */
int dic_salvar(const Dicionario *d);

/* Estimativa de memoria ocupada, em bytes. */
size_t dic_memoria_estimada(const Dicionario *d);

#endif
