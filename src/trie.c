#include "trie.h"

#include <stdlib.h>
#include <string.h>

static NoTrie *no_criar(NoTrie *pai, char rotulo)
{
    NoTrie *no = malloc(sizeof(NoTrie));

    if (no == NULL) {
        return NULL;
    }
    no->pai = pai;
    no->rotulo = rotulo;
    no->valores = NULL;
    no->filhos = NULL;
    no->nfilhos = 0;
    no->capacidade = 0;
    return no;
}

int trie_iniciar(Trie *t)
{
    t->raiz = no_criar(NULL, '\0');
    if (t->raiz == NULL) {
        return -1;
    }
    t->palavras = 0;
    t->nos = 1;
    return 0;
}

static void no_liberar_recursivo(NoTrie *no)
{
    size_t i;

    if (no == NULL) {
        return;
    }
    for (i = 0; i < no->nfilhos; i++) {
        no_liberar_recursivo(no->filhos[i]);
    }
    while (no->valores != NULL) {
        NoTrieValor *seguinte = no->valores->prox;
        free(no->valores);
        no->valores = seguinte;
    }
    free(no->filhos);
    free(no);
}

void trie_liberar(Trie *t)
{
    no_liberar_recursivo(t->raiz);
    t->raiz = NULL;
    t->palavras = 0;
    t->nos = 0;
}

/* Busca binaria do filho pelo rotulo. Devolve posicao; *achou diz se existe. */
static size_t posicao_filho(const NoTrie *no, char rotulo, int *achou)
{
    size_t inicio = 0;
    size_t fim = no->nfilhos;

    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        if (no->filhos[meio]->rotulo < rotulo) {
            inicio = meio + 1;
        } else {
            fim = meio;
        }
    }
    *achou = (inicio < no->nfilhos && no->filhos[inicio]->rotulo == rotulo);
    return inicio;
}

/* Cria o filho na posicao indicada, mantendo o vetor ordenado. */
static NoTrie *filho_criar(NoTrie *pai, size_t posicao, char rotulo)
{
    NoTrie *filho;
    size_t i;

    if (pai->nfilhos == pai->capacidade) {
        size_t nova = pai->capacidade == 0 ? 4 : pai->capacidade * 2;
        NoTrie **novos = realloc(pai->filhos, nova * sizeof(NoTrie *));
        if (novos == NULL) {
            return NULL;
        }
        pai->filhos = novos;
        pai->capacidade = nova;
    }
    filho = no_criar(pai, rotulo);
    if (filho == NULL) {
        return NULL;
    }
    for (i = pai->nfilhos; i > posicao; i--) {
        pai->filhos[i] = pai->filhos[i - 1];
    }
    pai->filhos[posicao] = filho;
    pai->nfilhos++;
    return filho;
}

/* Desce pela chave, criando os nos que faltarem. NULL sem memoria. */
static NoTrie *caminho_criar(Trie *t, const char *chave)
{
    NoTrie *atual = t->raiz;
    const char *p;

    for (p = chave; *p != '\0'; p++) {
        int achou = 0;
        size_t posicao = posicao_filho(atual, *p, &achou);

        if (!achou) {
            NoTrie *filho = filho_criar(atual, posicao, *p);
            if (filho == NULL) {
                return NULL;
            }
            t->nos++;
            atual = filho;
        } else {
            atual = atual->filhos[posicao];
        }
    }
    return atual;
}

int trie_inserir(Trie *t, const char *chave, NoLista *no)
{
    NoTrie *final = caminho_criar(t, chave);
    NoTrieValor *valor;

    if (final == NULL) {
        return -1;
    }
    valor = malloc(sizeof(NoTrieValor));
    if (valor == NULL) {
        return -1;
    }
    valor->no = no;
    valor->prox = NULL;
    /* Insere no fim da corrente: mantem a ordem de insercao. */
    if (final->valores == NULL) {
        final->valores = valor;
    } else {
        NoTrieValor *ultimo = final->valores;
        while (ultimo->prox != NULL) {
            ultimo = ultimo->prox;
        }
        ultimo->prox = valor;
    }
    t->palavras++;
    return 0;
}

/* Desce pela chave sem criar nada. NULL se o caminho nao existir. */
static NoTrie *caminho_buscar(const Trie *t, const char *chave)
{
    NoTrie *atual = t->raiz;
    const char *p;

    for (p = chave; *p != '\0'; p++) {
        int achou = 0;
        size_t posicao = posicao_filho(atual, *p, &achou);

        if (!achou) {
            return NULL;
        }
        atual = atual->filhos[posicao];
    }
    return atual;
}

NoLista *trie_buscar(const Trie *t, const char *chave)
{
    NoTrie *no = caminho_buscar(t, chave);

    return (no != NULL && no->valores != NULL) ? no->valores->no : NULL;
}

int trie_contem(const Trie *t, const char *chave, const NoLista *no)
{
    NoTrie *final = caminho_buscar(t, chave);
    NoTrieValor *valor;

    if (final == NULL) {
        return 0;
    }
    for (valor = final->valores; valor != NULL; valor = valor->prox) {
        if (valor->no == no) {
            return 1;
        }
    }
    return 0;
}

/* Remove o no do pai e sobe podando nos sem valor e sem filhos. */
static void podar(NoTrie *atual, size_t *removidos)
{
    while (atual != NULL && atual->pai != NULL && atual->valores == NULL &&
           atual->nfilhos == 0) {
        NoTrie *pai = atual->pai;
        int achou = 0;
        size_t posicao = posicao_filho(pai, atual->rotulo, &achou);
        size_t i;

        for (i = posicao; i + 1 < pai->nfilhos; i++) {
            pai->filhos[i] = pai->filhos[i + 1];
        }
        pai->nfilhos--;
        free(atual->filhos);
        free(atual);
        (*removidos)++;
        atual = pai;
    }
}

int trie_remover(Trie *t, const char *chave, const NoLista *no)
{
    NoTrie *final = caminho_buscar(t, chave);
    NoTrieValor *valor;
    NoTrieValor *anterior = NULL;
    size_t removidos = 0;

    if (final == NULL) {
        return -1;
    }
    for (valor = final->valores; valor != NULL; valor = valor->prox) {
        if (valor->no == no) {
            if (anterior == NULL) {
                final->valores = valor->prox;
            } else {
                anterior->prox = valor->prox;
            }
            free(valor);
            t->palavras--;
            if (final->valores == NULL) {
                podar(final, &removidos);
                t->nos -= removidos;
            }
            return 0;
        }
        anterior = valor;
    }
    return -1;
}

/* Guarda um no na lista de saida, crescendo quando necessario. */
static int juntar(NoLista ***saida, size_t *quantidade, size_t *capacidade, NoLista *no)
{
    if (*quantidade == *capacidade) {
        size_t nova = *capacidade == 0 ? 8 : *capacidade * 2;
        NoLista **novo = realloc(*saida, nova * sizeof(NoLista *));
        if (novo == NULL) {
            return -1;
        }
        *saida = novo;
        *capacidade = nova;
    }
    (*saida)[(*quantidade)++] = no;
    return 0;
}

/* Junta as palavras abaixo do no, em ordem lexicografica. */
static int coletar(NoTrie *no, NoLista ***saida, size_t *quantidade, size_t *capacidade)
{
    NoTrieValor *valor;
    size_t i;

    for (valor = no->valores; valor != NULL; valor = valor->prox) {
        if (juntar(saida, quantidade, capacidade, valor->no) != 0) {
            return -1;
        }
    }
    for (i = 0; i < no->nfilhos; i++) {
        if (coletar(no->filhos[i], saida, quantidade, capacidade) != 0) {
            return -1;
        }
    }
    return 0;
}

int trie_prefixo(const Trie *t, const char *prefixo, NoLista ***saida, size_t *quantidade)
{
    NoTrie *inicio = caminho_buscar(t, prefixo);
    size_t capacidade = 0;

    *saida = NULL;
    *quantidade = 0;
    if (inicio == NULL) {
        return 0;               /* prefixo inexistente: lista vazia */
    }
    if (coletar(inicio, saida, quantidade, &capacidade) != 0) {
        free(*saida);
        *saida = NULL;
        *quantidade = 0;
        return -1;
    }
    return 0;
}

size_t trie_tamanho(const Trie *t)
{
    return t->palavras;
}

size_t trie_nos(const Trie *t)
{
    return t->nos;
}
