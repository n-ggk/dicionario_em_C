/* Testes de unidade e integracao. Sem framework externo. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "csv.h"
#include "dicionario.h"
#include "hash.h"
#include "lista.h"
#include "texto.h"
#include "trie.h"

static int falhas = 0;
static int total = 0;

#define VERIFICAR(condicao, nome)                                        \
    do {                                                                 \
        total++;                                                         \
        if (condicao) {                                                  \
            printf("[ok]    %s\n", nome);                                \
        } else {                                                         \
            printf("[FALHA] %s  (linha %d)\n", nome, __LINE__);           \
            falhas++;                                                    \
        }                                                                \
    } while (0)

/* ------------------------------------------------------------------ */
/* Dobra de acentos e caixa                                            */
/* ------------------------------------------------------------------ */

static void teste_texto(void)
{
    char *a = NULL;
    char *b = NULL;
    char *c = NULL;

    printf("\n-- texto --\n");

    texto_dobrar("AÇÃO", &a);
    VERIFICAR(a != NULL && strcmp(a, "acao") == 0, "dobra: AÇÃO vira acao");
    free(a);

    /* A dobra ignora acento: avo cobre as duas formas. */
    texto_dobrar("avô", &a);
    texto_dobrar("avó", &b);
    VERIFICAR(strcmp(a, b) == 0, "dobra: avô e avó tem a mesma chave");
    free(a);
    free(b);

    /* A forma exata distingue: e a identidade da palavra. */
    texto_minusculizar("AVÔ", &a);
    texto_minusculizar("AVÓ", &b);
    VERIFICAR(strcmp(a, "avô") == 0, "exata: AVÔ vira avô");
    VERIFICAR(strcmp(b, "avó") == 0, "exata: AVÓ vira avó");
    VERIFICAR(strcmp(a, b) != 0, "exata: avô e avó continuam diferentes");
    free(a);
    free(b);

    texto_dobrar("Maçã", &c);
    VERIFICAR(c != NULL && strcmp(c, "maca") == 0, "dobra: Maçã vira maca");
    free(c);

    /* "ação" em NFD: a, c, cedilha combinante, a, til combinante, o */
    texto_dobrar("a" "c" "\xCC" "\xA7" "a" "\xCC" "\x83" "o", &c);
    VERIFICAR(c != NULL && strcmp(c, "acao") == 0, "dobra: forma NFD vira acao");
    free(c);

    texto_dobrar("PÊSSEGO", &a);
    VERIFICAR(a != NULL && strcmp(a, "pessego") == 0, "dobra: PÊSSEGO vira pessego");
    free(a);
}

/* ------------------------------------------------------------------ */
/* Lista duplamente encadeada                                          */
/* ------------------------------------------------------------------ */

static void contar_cb(const Verbete *v, void *ctx)
{
    size_t *contador = ctx;

    (void)v;
    (*contador)++;
}

static void teste_lista(void)
{
    Lista l;
    NoLista *n1;
    NoLista *n2;
    NoLista *n3;
    size_t contador = 0;

    printf("\n-- lista --\n");

    lista_iniciar(&l);
    VERIFICAR(l.tamanho == 0, "lista: comeca vazia");
    VERIFICAR(lista_buscar(&l, "casa") == NULL, "lista: busca em lista vazia devolve NULL");

    n1 = lista_inserir_fim(&l, "casa", "casa", "casa", "substantivo", "Moradia.");
    n2 = lista_inserir_fim(&l, "carro", "carro", "carro", "substantivo", "Veiculo.");
    n3 = lista_inserir_fim(&l, "zebra", "zebra", "zebra", "substantivo", "Animal listrado.");
    VERIFICAR(n1 != NULL && n2 != NULL && n3 != NULL, "lista: insere no fim");
    VERIFICAR(l.tamanho == 3, "lista: tamanho 3");
    VERIFICAR(l.inicio == n1 && l.fim == n3, "lista: ponteiros de inicio e fim");
    VERIFICAR(n1->prox == n2 && n2->ant == n1 && n2->prox == n3,
              "lista: encadeamento nos dois sentidos");
    VERIFICAR(strcmp(lista_buscar(&l, "carro")->dados.palavra, "carro") == 0,
              "lista: busca encontra pelo meio");
    VERIFICAR(lista_buscar(&l, "ausente") == NULL, "lista: busca ausente devolve NULL");

    lista_percorrer(&l, contar_cb, &contador);
    VERIFICAR(contador == 3, "lista: percurso visita os 3 nos");

    VERIFICAR(lista_remover_no(&l, n1) == 0, "lista: remove o primeiro");
    VERIFICAR(l.tamanho == 2 && l.inicio == n2, "lista: primeiro removido");
    VERIFICAR(lista_remover_no(&l, n2) == 0, "lista: remove o do meio");
    VERIFICAR(l.tamanho == 1 && l.inicio == n3 && l.fim == n3, "lista: meio removido");
    VERIFICAR(lista_remover_no(&l, n3) == 0, "lista: remove o ultimo");
    VERIFICAR(l.tamanho == 0 && l.inicio == NULL && l.fim == NULL, "lista: volta a vazia");

    lista_liberar(&l);
}

/* ------------------------------------------------------------------ */
/* Tabela hash                                                         */
/* ------------------------------------------------------------------ */

#define HASH_TESTE 50

static void teste_hash(void)
{
    Lista l;
    TabelaHash h;
    NoLista *nos[HASH_TESTE];
    char nomes[HASH_TESTE][32];
    size_t i;
    size_t encontrados = 0;

    printf("\n-- hash --\n");

    lista_iniciar(&l);
    hash_iniciar(&h, 4);        /* capacidade minima: forca colisoes */

    for (i = 0; i < HASH_TESTE; i++) {
        snprintf(nomes[i], sizeof(nomes[i]), "palavra%02zu", i);
        nos[i] = lista_inserir_fim(&l, nomes[i], nomes[i], nomes[i], "teste", "teste");
        hash_inserir(&h, nos[i]->dados.chave, nos[i]);
    }
    VERIFICAR(hash_tamanho(&h) == HASH_TESTE, "hash: 50 entradas");

    for (i = 0; i < HASH_TESTE; i++) {
        NoLista *achado = hash_buscar(&h, nomes[i]);
        if (achado == nos[i]) {
            encontrados++;
        }
    }
    VERIFICAR(encontrados == HASH_TESTE, "hash: encontra as 50 palavras");
    VERIFICAR(hash_buscar(&h, "inexistente") == NULL, "hash: chave ausente devolve NULL");
    VERIFICAR(hash_capacidade(&h) > 4, "hash: redimensionou acima da carga 0,75");
    VERIFICAR(hash_baldes_usados(&h) > 0, "hash: ha baldes ocupados");

    for (i = 0; i < HASH_TESTE; i += 2) {
        if (hash_remover(&h, nos[i]) != 0) {
            VERIFICAR(0, "hash: remocao de par falhou");
            break;
        }
    }
    VERIFICAR(hash_tamanho(&h) == HASH_TESTE / 2, "hash: tamanho apos remocoes");
    VERIFICAR(hash_buscar(&h, nomes[0]) == NULL, "hash: removida nao e encontrada");
    VERIFICAR(hash_buscar(&h, nomes[1]) != NULL, "hash: nao removida continua la");
    VERIFICAR(hash_remover(&h, nos[0]) == -1, "hash: remover duas vezes falha");

    hash_liberar(&h);
    lista_liberar(&l);
}

/* ------------------------------------------------------------------ */
/* Trie                                                                */
/* ------------------------------------------------------------------ */

static void teste_trie(void)
{
    Trie t;
    Lista l;
    NoLista *casa;
    NoLista *casa_acentuada;
    NoLista *casaco;
    NoLista *caso;
    NoLista *cama;
    NoLista **achados = NULL;
    size_t quantidade = 0;
    size_t nos_antes;

    printf("\n-- trie --\n");

    trie_iniciar(&t);
    lista_iniciar(&l);
    casa = lista_inserir_fim(&l, "casa", "casa", "casa", "s", "s");
    casaco = lista_inserir_fim(&l, "casaco", "casaco", "casaco", "s", "s");
    caso = lista_inserir_fim(&l, "caso", "caso", "caso", "s", "s");
    cama = lista_inserir_fim(&l, "cama", "cama", "cama", "s", "s");
    casa_acentuada = lista_inserir_fim(&l, "cása", "casa", "cása", "s", "s");

    VERIFICAR(trie_inserir(&t, "casa", casa) == 0, "trie: insere casa");
    VERIFICAR(trie_inserir(&t, "casaco", casaco) == 0, "trie: insere casaco");
    VERIFICAR(trie_inserir(&t, "caso", caso) == 0, "trie: insere caso");
    VERIFICAR(trie_inserir(&t, "cama", cama) == 0, "trie: insere cama");
    VERIFICAR(trie_inserir(&t, "casa", casa_acentuada) == 0,
              "trie: chave dobrada compartilhada entra na corrente");
    VERIFICAR(trie_tamanho(&t) == 5, "trie: 5 palavras");

    VERIFICAR(trie_buscar(&t, "caso") == caso, "trie: busca exata funciona");
    VERIFICAR(trie_buscar(&t, "casa") == casa, "trie: busca exata da raiz");
    VERIFICAR(trie_buscar(&t, "cass") == NULL, "trie: busca de prefixo nao e palavra");
    VERIFICAR(trie_buscar(&t, "zebra") == NULL, "trie: palavra ausente devolve NULL");
    VERIFICAR(trie_contem(&t, "casa", casa) && trie_contem(&t, "casa", casa_acentuada),
              "trie: as duas variantes de casa estao na mesma chave");

    VERIFICAR(trie_prefixo(&t, "cas", &achados, &quantidade) == 0, "trie: prefixo cas");
    VERIFICAR(quantidade == 4, "trie: prefixo cas tem 4 palavras");
    VERIFICAR(quantidade == 4 && strcmp(achados[0]->dados.palavra, "casa") == 0 &&
              strcmp(achados[1]->dados.palavra, "cása") == 0 &&
              strcmp(achados[2]->dados.palavra, "casaco") == 0 &&
              strcmp(achados[3]->dados.palavra, "caso") == 0,
              "trie: prefixo em ordem lexicografica");
    free(achados);

    achados = NULL;
    quantidade = 0;
    trie_prefixo(&t, "", &achados, &quantidade);
    VERIFICAR(quantidade == 5, "trie: prefixo vazio devolve tudo");
    free(achados);

    achados = NULL;
    quantidade = 99;
    trie_prefixo(&t, "zzz", &achados, &quantidade);
    VERIFICAR(quantidade == 0 && achados == NULL, "trie: prefixo inexistente devolve nada");

    nos_antes = trie_nos(&t);
    VERIFICAR(trie_remover(&t, "casaco", casaco) == 0, "trie: remove casaco");
    VERIFICAR(trie_tamanho(&t) == 4, "trie: 4 palavras apos remocao");
    VERIFICAR(trie_nos(&t) < nos_antes, "trie: nos orfaos podados");
    VERIFICAR(trie_remover(&t, "casaco", casaco) == -1, "trie: remover duas vezes falha");

    achados = NULL;
    quantidade = 0;
    trie_prefixo(&t, "cas", &achados, &quantidade);
    VERIFICAR(quantidade == 3, "trie: prefixo cas com 3 palavras apos remocao");
    free(achados);

    VERIFICAR(trie_remover(&t, "casa", casa_acentuada) == 0,
              "trie: remove so a variante acentuada");
    VERIFICAR(trie_contem(&t, "casa", casa) && !trie_contem(&t, "casa", casa_acentuada),
              "trie: a outra variante continua");
    VERIFICAR(trie_buscar(&t, "casa") == casa, "trie: busca devolve a variante restante");

    trie_liberar(&t);
    lista_liberar(&l);
}

/* ------------------------------------------------------------------ */
/* Dicionario: casos-limite                                            */
/* ------------------------------------------------------------------ */

static void teste_dicionario_limites(void)
{
    Dicionario d;
    NoLista **achados = NULL;
    size_t quantidade = 7;

    printf("\n-- dicionario: casos-limite --\n");

    dic_iniciar(&d, "/tmp/dicionario_teste_inexistente.csv");
    VERIFICAR(dic_tamanho(&d) == 0, "dicionario: comeca vazio");
    VERIFICAR(dic_buscar(&d, "casa") == NULL, "dicionario: busca em vazio devolve NULL");
    VERIFICAR(dic_por_prefixo(&d, "ca", &achados, &quantidade) == 0 && quantidade == 0,
              "dicionario: prefixo em vazio devolve nada");

    VERIFICAR(dic_inserir(&d, "   ", "x", "x") == DIC_ERRO_INVALIDO,
              "dicionario: palavra so com espacos e invalida");
    VERIFICAR(dic_inserir(&d, "casa", "substantivo", "Moradia.") == DIC_OK,
              "dicionario: insere casa");
    VERIFICAR(dic_inserir(&d, "CASA", "substantivo", "Outra.") == DIC_ERRO_DUPLICADA,
              "dicionario: CASA e duplicata de casa");
    VERIFICAR(dic_inserir(&d, "cása", "substantivo", "Com acento.") == DIC_OK,
              "dicionario: cása e entrada nova (identidade tem acento)");

    {
        NoLista *no = dic_buscar(&d, "CaSa");
        VERIFICAR(no != NULL && strcmp(no->dados.palavra, "casa") == 0,
                  "dicionario: busca exata ignora caixa");
    }
    {
        NoLista *no = dic_buscar(&d, "cása");
        VERIFICAR(no != NULL && strcmp(no->dados.palavra, "cása") == 0,
                  "dicionario: busca exata distingue acento");
    }
    VERIFICAR(dic_tamanho(&d) == 2, "dicionario: 2 verbetes");
    VERIFICAR(hash_tamanho(&d.hash) == 2 && trie_tamanho(&d.trie) == 2,
              "dicionario: hash e trie com a mesma contagem");

    VERIFICAR(dic_inserir(&d, "avô", "substantivo", "Pai do pai.") == DIC_OK,
              "dicionario: insere avô");
    VERIFICAR(dic_inserir(&d, "avó", "substantivo", "Mãe do pai.") == DIC_OK,
              "dicionario: avó coexiste com avô");
    {
        NoLista *no_a = dic_buscar(&d, "AVÔ");
        NoLista *no_b = dic_buscar(&d, "avó");
        NoLista *no_c = dic_buscar_tolerante(&d, "avo");
        VERIFICAR(no_a != NULL && strcmp(no_a->dados.palavra, "avô") == 0,
                  "dicionario: AVÔ acha avô");
        VERIFICAR(no_b != NULL && strcmp(no_b->dados.palavra, "avó") == 0,
                  "dicionario: avó acha avó");
        VERIFICAR(dic_buscar(&d, "avo") == NULL, "dicionario: busca exata exige o acento");
        VERIFICAR(no_c != NULL && no_c->dados.chave != NULL &&
                  strcmp(no_c->dados.chave, "avo") == 0,
                  "dicionario: busca tolerante acha uma variante sem acento");
    }

    VERIFICAR(dic_remover(&d, "casa") == 0, "dicionario: remove casa");
    VERIFICAR(dic_buscar(&d, "casa") == NULL, "dicionario: casa nao voltou");
    VERIFICAR(dic_buscar_tolerante(&d, "casa") != NULL,
              "dicionario: busca tolerante ainda ve cása");
    VERIFICAR(dic_buscar(&d, "cása") != NULL, "dicionario: cása continua");
    VERIFICAR(hash_tamanho(&d.hash) == 3 && trie_tamanho(&d.trie) == 3,
              "dicionario: hash e trie concordam apos remocao");
    VERIFICAR(dic_remover(&d, "cása") == 0, "dicionario: remove cása");
    VERIFICAR(dic_remover(&d, "avô") == 0, "dicionario: remove avô");
    VERIFICAR(dic_remover(&d, "avó") == 0, "dicionario: remove avó");
    VERIFICAR(dic_tamanho(&d) == 0 && hash_tamanho(&d.hash) == 0 &&
              trie_tamanho(&d.trie) == 0, "dicionario: as 3 estruturas vazias apos remover");
    VERIFICAR(dic_remover(&d, "casa") == -1, "dicionario: remover ausente falha");

    dic_liberar(&d);
}

/* ------------------------------------------------------------------ */
/* CSV: ida e volta                                                    */
/* ------------------------------------------------------------------ */

static void teste_csv(void)
{
    const char *caminho = "/tmp/dicionario_teste.csv";
    Dicionario origem;
    Dicionario destino;
    size_t lidas = 0;
    size_t ignoradas = 0;
    size_t total_origem = 0;
    NoLista *no;

    printf("\n-- csv --\n");

    dic_iniciar(&origem, caminho);
    dic_inserir(&origem, "casa", "substantivo", "Moradia.");
    dic_inserir(&origem, "caixa", "substantivo", "Recipiente; pode ter \"tampa\".");
    dic_inserir(&origem, "ação", "substantivo", "Atitude ou efeito de agir.");
    total_origem = dic_tamanho(&origem);
    VERIFICAR(dic_salvar(&origem) == 0, "csv: salvou o arquivo");

    dic_iniciar(&destino, caminho);
    VERIFICAR(dic_carregar(&destino, &lidas, &ignoradas) == DIC_OK, "csv: recarregou");
    VERIFICAR(lidas == total_origem, "csv: leu a mesma quantidade de verbetes");
    VERIFICAR(ignoradas == 0, "csv: nenhuma linha ignorada");

    no = dic_buscar(&destino, "caixa");
    VERIFICAR(no != NULL && strcmp(no->dados.significado,
                                    "Recipiente; pode ter \"tampa\".") == 0,
              "csv: campo com ; e aspas volta igual");
    no = dic_buscar_tolerante(&destino, "acao");
    VERIFICAR(no != NULL && strcmp(no->dados.palavra, "ação") == 0,
              "csv: acento preservado na forma original");

    dic_liberar(&origem);
    dic_liberar(&destino);
    remove(caminho);
}

/* ------------------------------------------------------------------ */
/* Integracao: as 3 estruturas concordam                               */
/* ------------------------------------------------------------------ */

#define INT_TOTAL 100
#define INT_REMOVIDAS 30

typedef struct {
    const Dicionario *d;
    int divergencias;
} Checagem;

static void checar_estruturas_cb(const Verbete *v, void *ctx)
{
    Checagem *c = ctx;

    if (hash_buscar(&c->d->hash, v->chave) == NULL) {
        c->divergencias++;
    }
    if (trie_buscar(&c->d->trie, v->chave) == NULL) {
        c->divergencias++;
    }
}

static void teste_integracao(void)
{
    Dicionario d;
    char nomes[INT_TOTAL][16];
    int removida[INT_TOTAL];
    size_t i;
    size_t esperado = INT_TOTAL;
    Checagem c;

    printf("\n-- integracao --\n");

    dic_iniciar(&d, "/tmp/dicionario_teste_integracao.csv");
    for (i = 0; i < INT_TOTAL; i++) {
        snprintf(nomes[i], sizeof(nomes[i]), "verbete%03zu", i);
        removida[i] = 0;
        dic_inserir(&d, nomes[i], "substantivo", "Verbele de teste.");
    }
    VERIFICAR(dic_tamanho(&d) == INT_TOTAL, "integracao: 100 verbetes na lista");
    VERIFICAR(hash_tamanho(&d.hash) == INT_TOTAL, "integracao: 100 na hash");
    VERIFICAR(trie_tamanho(&d.trie) == INT_TOTAL, "integracao: 100 na trie");

    srand(42);
    for (i = 0; i < INT_REMOVIDAS; i++) {
        size_t alvo = (size_t)rand() % INT_TOTAL;
        while (removida[alvo]) {
            alvo = (alvo + 1) % INT_TOTAL;
        }
        removida[alvo] = 1;
        if (dic_remover(&d, nomes[alvo]) != 0) {
            VERIFICAR(0, "integracao: remocao valida rejeitada");
            break;
        }
    }
    VERIFICAR(i == INT_REMOVIDAS, "integracao: 30 remocoes aceitas");
    esperado = INT_TOTAL - INT_REMOVIDAS;

    VERIFICAR(dic_tamanho(&d) == esperado, "integracao: lista com 70 verbetes");
    VERIFICAR(hash_tamanho(&d.hash) == esperado, "integracao: hash com 70");
    VERIFICAR(trie_tamanho(&d.trie) == esperado, "integracao: trie com 70");

    for (i = 0; i < INT_TOTAL; i++) {
        NoLista *no = dic_buscar(&d, nomes[i]);
        if (removida[i]) {
            if (no != NULL) {
                VERIFICAR(0, "integracao: removida ainda encontrada");
                break;
            }
        } else if (no == NULL) {
            VERIFICAR(0, "integracao: palavra mantida nao encontrada");
            break;
        }
    }
    VERIFICAR(i == INT_TOTAL, "integracao: busca concorda com o historico de remocoes");

    c.d = &d;
    c.divergencias = 0;
    dic_percorrer(&d, checar_estruturas_cb, &c);
    VERIFICAR(c.divergencias == 0, "integracao: todo no da lista esta na hash e na trie");

    dic_limpar(&d);
    VERIFICAR(dic_tamanho(&d) == 0 && hash_tamanho(&d.hash) == 0 &&
              trie_tamanho(&d.trie) == 0, "integracao: limpar esvazia as tres");
    dic_liberar(&d);
}

int main(void)
{
    printf("Testes do dicionario em C\n");

    teste_texto();
    teste_lista();
    teste_hash();
    teste_trie();
    teste_dicionario_limites();
    teste_csv();
    teste_integracao();

    printf("\n============================\n");
    printf("Verificacoes: %d, falhas: %d\n", total, falhas);
    if (falhas == 0) {
        printf("TODOS OS TESTES PASSARAM\n");
        return 0;
    }
    printf("HOUVE FALHAS\n");
    return 1;
}
