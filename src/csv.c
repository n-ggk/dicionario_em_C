#include "csv.h"
#include "texto.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_MAX_CAMPOS 8

/* Campo em construcao, com crescimento sob demanda. */
typedef struct {
    char *dados;
    size_t usado;
    size_t capacidade;
} Campo;

static void campo_iniciar(Campo *c)
{
    c->dados = NULL;
    c->usado = 0;
    c->capacidade = 0;
}

static int campo_adicionar(Campo *c, char ch)
{
    if (c->usado + 2 > c->capacidade) {
        size_t nova = c->capacidade == 0 ? 32 : c->capacidade * 2;
        char *novo = realloc(c->dados, nova);
        if (novo == NULL) {
            return -1;
        }
        c->dados = novo;
        c->capacidade = nova;
    }
    c->dados[c->usado++] = ch;
    c->dados[c->usado] = '\0';
    return 0;
}

static void campo_liberar(Campo *c)
{
    free(c->dados);
    campo_iniciar(c);
}

static char *campo_texto(const Campo *c)
{
    return c->dados != NULL ? c->dados : (char *)"";
}

/* Le o arquivo inteiro. 0 ok, -1 erro de E/S ou memoria. */
static int ler_arquivo(const char *caminho, char **buffer, size_t *tamanho)
{
    FILE *f = fopen(caminho, "rb");
    char *dados = NULL;
    size_t usado = 0;
    size_t capacidade = 0;

    if (f == NULL) {
        return -1;
    }
    for (;;) {
        size_t lidos;
        if (usado + 4096 + 1 > capacidade) {
            size_t nova = capacidade + 8192;
            char *novo = realloc(dados, nova);
            if (novo == NULL) {
                free(dados);
                fclose(f);
                return -1;
            }
            dados = novo;
            capacidade = nova;
        }
        lidos = fread(dados + usado, 1, 4096, f);
        usado += lidos;
        if (lidos < 4096) {
            break;
        }
    }
    if (ferror(f)) {
        free(dados);
        fclose(f);
        return -1;
    }
    fclose(f);
    if (dados == NULL) {
        dados = malloc(1);
        if (dados == NULL) {
            return -1;
        }
    }
    dados[usado] = '\0';
    *buffer = dados;
    *tamanho = usado;
    return 0;
}

/* Aspas so abrem campo no inicio dele. */
static int campo_comecou_vazio(const Campo *c)
{
    return c->usado == 0;
}

/* Consome um registro. Devolve 1 se leu, 0 no fim do arquivo, -1 sem memoria. */
static int ler_registro(const char *buffer, size_t tamanho, size_t *posicao,
                        Campo *campos, int *quantidade)
{
    int em_aspas = 0;
    int n = 0;
    size_t i = *posicao;

    *quantidade = 0;
    if (i >= tamanho) {
        return 0;
    }
    for (;;) {
        char c;

        if (i >= tamanho) {
            break;
        }
        c = buffer[i];

        if (em_aspas) {
            if (c == '"') {
                if (i + 1 < tamanho && buffer[i + 1] == '"') {
                    if (campo_adicionar(&campos[n], '"') != 0) return -1;
                    i += 2;
                } else {
                    em_aspas = 0;
                    i++;
                }
            } else {
                if (campo_adicionar(&campos[n], c) != 0) return -1;
                i++;
            }
            continue;
        }

        if (c == '"' && campo_comecou_vazio(&campos[n])) {
            em_aspas = 1;
            i++;
        } else if (c == ';') {
            if (n + 1 >= CSV_MAX_CAMPOS) {
                /* colunas demais: consome a linha e marca como invalida */
                n = CSV_MAX_CAMPOS;
                while (i < tamanho && buffer[i] != '\n') i++;
                break;
            }
            n++;
            i++;
        } else if (c == '\n') {
            i++;
            break;
        } else if (c == '\r') {
            i++;
        } else {
            if (campo_adicionar(&campos[n], c) != 0) return -1;
            i++;
        }
    }
    *posicao = i;
    *quantidade = n + 1;
    return 1;
}

/* Registro com todos os campos vazios: linha em branco. */
static int registro_vazio(Campo *campos, int quantidade)
{
    int i;

    for (i = 0; i < quantidade; i++) {
        if (!texto_vazio(campo_texto(&campos[i]))) {
            return 0;
        }
    }
    return 1;
}

int csv_carregar(Dicionario *d, const char *caminho, size_t *lidas, size_t *ignoradas)
{
    char *buffer = NULL;
    size_t tamanho = 0;
    size_t posicao = 0;
    size_t total_lidas = 0;
    size_t total_ignoradas = 0;
    int primeiro = 1;
    int resultado = 0;

    if (lidas != NULL) *lidas = 0;
    if (ignoradas != NULL) *ignoradas = 0;

    if (ler_arquivo(caminho, &buffer, &tamanho) != 0) {
        return DIC_ERRO_ARQUIVO;
    }

    for (;;) {
        Campo campos[CSV_MAX_CAMPOS];
        int quantidade = 0;
        int i;
        int leu;

        for (i = 0; i < CSV_MAX_CAMPOS; i++) {
            campo_iniciar(&campos[i]);
        }
        leu = ler_registro(buffer, tamanho, &posicao, campos, &quantidade);
        if (leu <= 0) {
            for (i = 0; i < CSV_MAX_CAMPOS; i++) campo_liberar(&campos[i]);
            if (leu < 0) {
                resultado = DIC_ERRO_MEMORIA;
            }
            break;
        }

        if (registro_vazio(campos, quantidade)) {
            /* linha em branco no fim do arquivo */
        } else if (quantidade != 3) {
            total_ignoradas++;
        } else {
            char *campo0 = texto_aparar(campo_texto(&campos[0]));
            char *campo1 = texto_aparar(campo_texto(&campos[1]));
            char *campo2 = texto_aparar(campo_texto(&campos[2]));

            /* Cabecalho "palavra;classe;significado" na primeira linha. */
            if (primeiro) {
                char *chave = NULL;
                int cabecalho = 0;
                if (texto_dobrar(campo0, &chave) == 0) {
                    cabecalho = (strcmp(chave, "palavra") == 0 &&
                                 strcmp(campo1, "classe") == 0);
                    free(chave);
                }
                if (cabecalho) {
                    primeiro = 0;
                    for (i = 0; i < CSV_MAX_CAMPOS; i++) campo_liberar(&campos[i]);
                    continue;
                }
            }
            primeiro = 0;

            if (texto_vazio(campo0)) {
                total_ignoradas++;
            } else {
                int codigo = dic_inserir(d, campo0, campo1, campo2);
                if (codigo == DIC_OK) {
                    total_lidas++;
                } else if (codigo == DIC_ERRO_MEMORIA) {
                    resultado = DIC_ERRO_MEMORIA;
                } else {
                    total_ignoradas++;
                }
            }
        }

        for (i = 0; i < CSV_MAX_CAMPOS; i++) {
            campo_liberar(&campos[i]);
        }
        if (resultado == DIC_ERRO_MEMORIA) {
            break;
        }
    }

    free(buffer);
    if (lidas != NULL) *lidas = total_lidas;
    if (ignoradas != NULL) *ignoradas = total_ignoradas;
    return resultado;
}

static int campo_precisa_aspas(const char *s)
{
    for (; *s != '\0'; s++) {
        if (*s == ';' || *s == '"' || *s == '\n' || *s == '\r') {
            return 1;
        }
    }
    return 0;
}

static void escrever_campo(FILE *f, const char *s)
{
    if (!campo_precisa_aspas(s)) {
        fputs(s, f);
        return;
    }
    fputc('"', f);
    for (; *s != '\0'; s++) {
        if (*s == '"') {
            fputc('"', f);
        }
        fputc(*s, f);
    }
    fputc('"', f);
}

static void escrever_verbete(const Verbete *v, void *ctx)
{
    FILE *f = ctx;

    escrever_campo(f, v->palavra);
    fputc(';', f);
    escrever_campo(f, v->classe);
    fputc(';', f);
    escrever_campo(f, v->significado);
    fputc('\n', f);
}

int csv_salvar(const Dicionario *d, const char *caminho)
{
    size_t n = strlen(caminho) + 8;
    char *temporario = malloc(n);
    FILE *f;
    int erro = 0;

    if (temporario == NULL) {
        return -1;
    }
    snprintf(temporario, n, "%s.tmp", caminho);

    f = fopen(temporario, "wb");
    if (f == NULL) {
        free(temporario);
        return -1;
    }
    if (fputs("palavra;classe;significado\n", f) == EOF) {
        erro = 1;
    }
    dic_percorrer(d, escrever_verbete, f);
    if (ferror(f)) {
        erro = 1;
    }
    if (fclose(f) != 0) {
        erro = 1;
    }
    if (erro) {
        remove(temporario);
        free(temporario);
        return -1;
    }
    if (rename(temporario, caminho) != 0) {
        remove(temporario);
        free(temporario);
        return -1;
    }
    free(temporario);
    return 0;
}
