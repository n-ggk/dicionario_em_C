#include "menu.h"
#include "texto.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAM_LINHA 1024
#define LIMITE_SUGESTOES 100

/* Le uma linha do teclado. 0 ok, -1 fim de entrada ou linha longa demais. */
static int ler_linha(char *destino, size_t tamanho)
{
    if (fgets(destino, (int)tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return -1;
    }
    if (strchr(destino, '\n') == NULL && strlen(destino) == tamanho - 1) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
            /* descarta o resto da linha */
        }
        texto_limpar_fim_de_linha(destino);
        return -1;
    }
    texto_limpar_fim_de_linha(destino);
    return 0;
}

static void imprimir_verbete(const Verbete *v)
{
    printf("  %s (%s)\n", v->palavra, v->classe);
    printf("     %s\n", v->significado);
}

/* Coletor usado para ordenar as palavras antes de listar. */
typedef struct {
    const Verbete **itens;
    size_t quantidade;
    size_t capacidade;
} Coletor;

static int coletor_juntar(Coletor *c, const Verbete *v)
{
    if (c->quantidade == c->capacidade) {
        size_t nova = c->capacidade == 0 ? 32 : c->capacidade * 2;
        const Verbete **novos = realloc(c->itens, nova * sizeof(Verbete *));
        if (novos == NULL) {
            return -1;
        }
        c->itens = novos;
        c->capacidade = nova;
    }
    c->itens[c->quantidade++] = v;
    return 0;
}

static void coletor_cb(const Verbete *v, void *ctx)
{
    Coletor *c = ctx;

    if (coletor_juntar(c, v) != 0) {
        c->quantidade = 0;      /* sem memoria: lista vazia */
    }
}

static int comparar_verbetes(const void *a, const void *b)
{
    const Verbete *va = *(const Verbete *const *)a;
    const Verbete *vb = *(const Verbete *const *)b;

    return strcoll(va->palavra, vb->palavra);
}

static void operacao_inserir(Dicionario *d)
{
    char palavra[TAM_LINHA];
    char classe[TAM_LINHA];
    char significado[TAM_LINHA];
    int codigo;

    printf("Palavra: ");
    if (ler_linha(palavra, sizeof(palavra)) != 0) {
        printf("Entrada invalida.\n");
        return;
    }
    if (texto_vazio(palavra)) {
        printf("Palavra vazia. Nada foi inserido.\n");
        return;
    }
    printf("Classe (substantivo, verbo, ...): ");
    if (ler_linha(classe, sizeof(classe)) != 0) {
        return;
    }
    printf("Significado: ");
    if (ler_linha(significado, sizeof(significado)) != 0) {
        return;
    }

    codigo = dic_inserir(d, texto_aparar(palavra), texto_aparar(classe),
                         texto_aparar(significado));
    if (codigo == DIC_OK) {
        printf("Verbele inserido.\n");
    } else if (codigo == DIC_ERRO_DUPLICADA) {
        NoLista *no = dic_buscar(d, palavra);
        printf("A palavra ja existe.\n");
        if (no != NULL) {
            imprimir_verbete(&no->dados);
        }
    } else if (codigo == DIC_ERRO_INVALIDO) {
        printf("Palavra invalida.\n");
    } else {
        printf("Falha de memoria.\n");
    }
}

static void sugerir_por_prefixo(const Dicionario *d, const char *prefixo, size_t limite)
{
    NoLista **achados = NULL;
    size_t quantidade = 0;
    size_t i;

    if (dic_por_prefixo(d, prefixo, &achados, &quantidade) != 0) {
        printf("Falha de memoria ao buscar sugestoes.\n");
        return;
    }
    if (quantidade == 0) {
        printf("Nenhuma palavra comeca com \"%s\".\n", prefixo);
        free(achados);
        return;
    }
    printf("%zu sugestao(oes) por prefixo:\n", quantidade);
    for (i = 0; i < quantidade && i < limite; i++) {
        printf("  %s\n", achados[i]->dados.palavra);
    }
    if (quantidade > limite) {
        printf("  ... (%zu omitidas)\n", quantidade - limite);
    }
    free(achados);
}

static void operacao_buscar(const Dicionario *d)
{
    char palavra[TAM_LINHA];
    NoLista *no;
    const char *entrada;

    printf("Palavra: ");
    if (ler_linha(palavra, sizeof(palavra)) != 0) {
        return;
    }
    entrada = texto_aparar(palavra);
    no = dic_buscar(d, entrada);
    if (no != NULL) {
        imprimir_verbete(&no->dados);
        printf("(busca exata na tabela hash)\n");
        return;
    }

    printf("Palavra nao encontrada.\n");
    no = dic_buscar_tolerante(d, entrada);
    if (no != NULL) {
        printf("Sem considerar o acento, existe:\n");
        imprimir_verbete(&no->dados);
    }
    sugerir_por_prefixo(d, entrada, LIMITE_SUGESTOES);
}

static void operacao_prefixo(const Dicionario *d)
{
    char prefixo[TAM_LINHA];

    printf("Prefixo: ");
    if (ler_linha(prefixo, sizeof(prefixo)) != 0) {
        return;
    }
    sugerir_por_prefixo(d, texto_aparar(prefixo), LIMITE_SUGESTOES);
}

static void operacao_listar(const Dicionario *d)
{
    Coletor c;
    size_t i;

    c.itens = NULL;
    c.quantidade = 0;
    c.capacidade = 0;
    dic_percorrer(d, coletor_cb, &c);

    if (c.quantidade == 0) {
        printf("Dicionario vazio.\n");
        free(c.itens);
        return;
    }
    qsort(c.itens, c.quantidade, sizeof(Verbete *), comparar_verbetes);
    printf("%zu verbete(s), em ordem alfabetica:\n", c.quantidade);
    for (i = 0; i < c.quantidade; i++) {
        imprimir_verbete(c.itens[i]);
    }
    free(c.itens);
}

static void operacao_remover(Dicionario *d)
{
    char palavra[TAM_LINHA];
    int codigo;

    printf("Palavra: ");
    if (ler_linha(palavra, sizeof(palavra)) != 0) {
        return;
    }
    codigo = dic_remover(d, texto_aparar(palavra));
    if (codigo == 0) {
        printf("Verbete removido das tres estruturas.\n");
    } else if (codigo == -1) {
        printf("Palavra nao encontrada. Nada foi removido.\n");
    } else {
        printf("Falha ao remover.\n");
    }
}

static void operacao_estatisticas(const Dicionario *d)
{
    size_t total = dic_tamanho(d);
    size_t capacidade = hash_capacidade(&d->hash);
    size_t usados = hash_baldes_usados(&d->hash);

    printf("Arquivo          : %s\n", d->arquivo);
    printf("Verbetes         : %zu\n", total);
    printf("Lista            : %zu nos\n", total);
    printf("Hash             : %zu entradas, %zu baldes, %zu ocupados, carga %.2f\n",
           hash_tamanho(&d->hash), capacidade, usados,
           capacidade > 0 ? (double)hash_tamanho(&d->hash) / (double)capacidade : 0.0);
    printf("Trie             : %zu palavras, %zu nos\n",
           trie_tamanho(&d->trie), trie_nos(&d->trie));
    printf("Memoria estimada : %zu bytes\n", dic_memoria_estimada(d));
}

static void operacao_salvar(const Dicionario *d)
{
    if (dic_salvar(d) == 0) {
        printf("Salvo em %s.\n", d->arquivo);
    } else {
        printf("Falha ao salvar em %s.\n", d->arquivo);
    }
}

static void operacao_recarregar(Dicionario *d)
{
    size_t lidas = 0;
    size_t ignoradas = 0;

    dic_limpar(d);
    if (dic_carregar(d, &lidas, &ignoradas) == DIC_OK) {
        printf("Recarregado: %zu verbetes, %zu linhas ignoradas.\n", lidas, ignoradas);
    } else {
        printf("Nao foi possivel ler %s. Dicionario vazio.\n", d->arquivo);
    }
}

static void imprimir_menu(void)
{
    printf("\n==== Dicionario ====\n");
    printf(" 1. Inserir verbete\n");
    printf(" 2. Buscar palavra exata\n");
    printf(" 3. Buscar por prefixo (sugestoes)\n");
    printf(" 4. Listar todos\n");
    printf(" 5. Remover verbete\n");
    printf(" 6. Estatisticas\n");
    printf(" 7. Salvar em arquivo\n");
    printf(" 8. Recarregar arquivo\n");
    printf(" 0. Sair\n");
    printf("Opcao: ");
}

int menu_executar(Dicionario *d)
{
    char linha[TAM_LINHA];

    for (;;) {
        char *fim = NULL;
        long opcao;

        imprimir_menu();
        if (ler_linha(linha, sizeof(linha)) != 0) {
            printf("\nEntrada encerrada. Salvando antes de sair.\n");
            dic_salvar(d);
            return 0;
        }
        texto_aparar(linha);
        opcao = strtol(linha, &fim, 10);
        if (fim == linha || *fim != '\0') {
            printf("Opcao invalida.\n");
            continue;
        }

        switch (opcao) {
        case 1: operacao_inserir(d); break;
        case 2: operacao_buscar(d); break;
        case 3: operacao_prefixo(d); break;
        case 4: operacao_listar(d); break;
        case 5: operacao_remover(d); break;
        case 6: operacao_estatisticas(d); break;
        case 7: operacao_salvar(d); break;
        case 8: operacao_recarregar(d); break;
        case 0: {
            char resposta[TAM_LINHA];
            printf("Salvar antes de sair? (s/N): ");
            if (ler_linha(resposta, sizeof(resposta)) == 0 &&
                (resposta[0] == 's' || resposta[0] == 'S')) {
                operacao_salvar(d);
            }
            printf("Ate logo.\n");
            return 0;
        }
        default:
            printf("Opcao invalida.\n");
            break;
        }
    }
}
