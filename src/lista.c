#include "lista.h"
#include "texto.h"

#include <stdlib.h>
#include <string.h>

void lista_iniciar(Lista *l)
{
    l->inicio = NULL;
    l->fim = NULL;
    l->tamanho = 0;
}

void verbete_liberar(Verbete *v)
{
    free(v->palavra);
    free(v->chave);
    free(v->exata);
    free(v->classe);
    free(v->significado);
    v->palavra = NULL;
    v->chave = NULL;
    v->exata = NULL;
    v->classe = NULL;
    v->significado = NULL;
}

NoLista *lista_inserir_fim(Lista *l, const char *palavra, const char *chave,
                           const char *exata, const char *classe, const char *significado)
{
    NoLista *no = malloc(sizeof(NoLista));

    if (no == NULL) {
        return NULL;
    }
    no->dados.palavra = texto_duplicar(palavra);
    no->dados.chave = texto_duplicar(chave);
    no->dados.exata = texto_duplicar(exata);
    no->dados.classe = texto_duplicar(classe != NULL ? classe : "");
    no->dados.significado = texto_duplicar(significado != NULL ? significado : "");
    if (no->dados.palavra == NULL || no->dados.chave == NULL ||
        no->dados.exata == NULL || no->dados.classe == NULL ||
        no->dados.significado == NULL) {
        verbete_liberar(&no->dados);
        free(no);
        return NULL;
    }

    no->ant = l->fim;
    no->prox = NULL;
    if (l->fim != NULL) {
        l->fim->prox = no;
    } else {
        l->inicio = no;
    }
    l->fim = no;
    l->tamanho++;
    return no;
}

NoLista *lista_buscar(const Lista *l, const char *chave)
{
    NoLista *atual;

    for (atual = l->inicio; atual != NULL; atual = atual->prox) {
        if (strcmp(atual->dados.chave, chave) == 0) {
            return atual;
        }
    }
    return NULL;
}

NoLista *lista_buscar_exata(const Lista *l, const char *chave, const char *exata)
{
    NoLista *atual;

    for (atual = l->inicio; atual != NULL; atual = atual->prox) {
        if (strcmp(atual->dados.chave, chave) == 0 &&
            strcmp(atual->dados.exata, exata) == 0) {
            return atual;
        }
    }
    return NULL;
}

int lista_remover_no(Lista *l, NoLista *no)
{
    if (l == NULL || no == NULL) {
        return -1;
    }
    if (no->ant != NULL) {
        no->ant->prox = no->prox;
    } else {
        l->inicio = no->prox;
    }
    if (no->prox != NULL) {
        no->prox->ant = no->ant;
    } else {
        l->fim = no->ant;
    }
    l->tamanho--;
    verbete_liberar(&no->dados);
    free(no);
    return 0;
}

void lista_liberar(Lista *l)
{
    NoLista *atual = l->inicio;

    while (atual != NULL) {
        NoLista *seguinte = atual->prox;
        verbete_liberar(&atual->dados);
        free(atual);
        atual = seguinte;
    }
    lista_iniciar(l);
}

void lista_percorrer(const Lista *l, void (*cb)(const Verbete *, void *), void *ctx)
{
    NoLista *atual;

    for (atual = l->inicio; atual != NULL; atual = atual->prox) {
        cb(&atual->dados, ctx);
    }
}
