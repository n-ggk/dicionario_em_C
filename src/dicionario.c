#include "dicionario.h"
#include "csv.h"
#include "texto.h"

#include <stdlib.h>
#include <string.h>

int dic_iniciar(Dicionario *d, const char *arquivo)
{
    d->arquivo = NULL;
    lista_iniciar(&d->lista);
    d->hash.baldes = NULL;
    d->hash.capacidade = 0;
    d->hash.tamanho = 0;
    d->trie.raiz = NULL;
    d->trie.palavras = 0;
    d->trie.nos = 0;

    if (hash_iniciar(&d->hash, HASH_CAPACIDADE_INICIAL) != 0) {
        return -1;
    }
    if (trie_iniciar(&d->trie) != 0) {
        hash_liberar(&d->hash);
        return -1;
    }
    d->arquivo = texto_duplicar(arquivo != NULL ? arquivo : "");
    if (d->arquivo == NULL) {
        trie_liberar(&d->trie);
        hash_liberar(&d->hash);
        return -1;
    }
    return 0;
}

void dic_limpar(Dicionario *d)
{
    lista_liberar(&d->lista);
    hash_liberar(&d->hash);
    trie_liberar(&d->trie);
    hash_iniciar(&d->hash, HASH_CAPACIDADE_INICIAL);
    trie_iniciar(&d->trie);
}

void dic_liberar(Dicionario *d)
{
    lista_liberar(&d->lista);
    hash_liberar(&d->hash);
    trie_liberar(&d->trie);
    free(d->arquivo);
    d->arquivo = NULL;
}

int dic_inserir(Dicionario *d, const char *palavra, const char *classe, const char *significado)
{
    char *chave = NULL;
    char *exata = NULL;
    NoLista *no;

    if (texto_vazio(palavra)) {
        return DIC_ERRO_INVALIDO;
    }
    if (texto_dobrar(palavra, &chave) != 0) {
        return DIC_ERRO_MEMORIA;
    }
    if (texto_minusculizar(palavra, &exata) != 0) {
        free(chave);
        return DIC_ERRO_MEMORIA;
    }
    if (texto_vazio(chave) || texto_vazio(exata)) {
        free(chave);
        free(exata);
        return DIC_ERRO_INVALIDO;
    }
    /* Duplicata: mesma forma exata (caixa indiferente). "cása" nao e "casa". */
    if (hash_buscar_exata(&d->hash, chave, exata) != NULL) {
        free(chave);
        free(exata);
        return DIC_ERRO_DUPLICADA;
    }

    no = lista_inserir_fim(&d->lista, palavra, chave, exata,
                           classe != NULL ? classe : "",
                           significado != NULL ? significado : "");
    free(chave);
    free(exata);
    if (no == NULL) {
        return DIC_ERRO_MEMORIA;
    }

    /* A lista guarda as chaves: as outras duas apontam para ela. */
    if (hash_inserir(&d->hash, no->dados.chave, no) != 0) {
        lista_remover_no(&d->lista, no);
        return DIC_ERRO_MEMORIA;
    }
    if (trie_inserir(&d->trie, no->dados.chave, no) != 0) {
        hash_remover(&d->hash, no);
        lista_remover_no(&d->lista, no);
        return DIC_ERRO_MEMORIA;
    }
    return DIC_OK;
}

NoLista *dic_buscar(const Dicionario *d, const char *palavra)
{
    char *chave = NULL;
    char *exata = NULL;
    NoLista *no = NULL;

    if (texto_dobrar(palavra, &chave) != 0) {
        return NULL;
    }
    if (texto_minusculizar(palavra, &exata) == 0) {
        no = hash_buscar_exata(&d->hash, chave, exata);
        free(exata);
    }
    free(chave);
    return no;
}

NoLista *dic_buscar_tolerante(const Dicionario *d, const char *palavra)
{
    NoLista *no = dic_buscar(d, palavra);
    char *chave = NULL;

    if (no != NULL) {
        return no;
    }
    if (texto_dobrar(palavra, &chave) != 0) {
        return NULL;
    }
    no = hash_buscar(&d->hash, chave);
    free(chave);
    return no;
}

int dic_remover(Dicionario *d, const char *palavra)
{
    NoLista *no = dic_buscar(d, palavra);

    if (no == NULL) {
        return -1;
    }
    /* Ordem hash, trie, lista: nenhuma fica com ponteiro pendurado. */
    hash_remover(&d->hash, no);
    trie_remover(&d->trie, no->dados.chave, no);
    lista_remover_no(&d->lista, no);
    return 0;
}

int dic_por_prefixo(const Dicionario *d, const char *prefixo, NoLista ***saida, size_t *quantidade)
{
    char *dobrada = NULL;
    int resultado;

    if (texto_dobrar(prefixo, &dobrada) != 0) {
        *saida = NULL;
        *quantidade = 0;
        return -1;
    }
    resultado = trie_prefixo(&d->trie, dobrada, saida, quantidade);
    free(dobrada);
    return resultado;
}

size_t dic_tamanho(const Dicionario *d)
{
    return d->lista.tamanho;
}

void dic_percorrer(const Dicionario *d, void (*cb)(const Verbete *, void *), void *ctx)
{
    lista_percorrer(&d->lista, cb, ctx);
}

int dic_carregar(Dicionario *d, size_t *lidas, size_t *ignoradas)
{
    return csv_carregar(d, d->arquivo, lidas, ignoradas);
}

int dic_salvar(const Dicionario *d)
{
    return csv_salvar(d, d->arquivo);
}

size_t dic_memoria_estimada(const Dicionario *d)
{
    size_t total = sizeof(Dicionario);
    NoLista *atual;

    for (atual = d->lista.inicio; atual != NULL; atual = atual->prox) {
        total += sizeof(NoLista);
        total += strlen(atual->dados.palavra) + 1;
        total += strlen(atual->dados.chave) + 1;
        total += strlen(atual->dados.exata) + 1;
        total += strlen(atual->dados.classe) + 1;
        total += strlen(atual->dados.significado) + 1;
    }
    total += d->hash.capacidade * sizeof(EntradaHash *);
    total += d->hash.tamanho * sizeof(EntradaHash);
    total += d->trie.nos * sizeof(NoTrie);
    if (d->trie.nos > 0) {
        total += (d->trie.nos - 1) * sizeof(NoTrie *);
    }
    return total;
}
