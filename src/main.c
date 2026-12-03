#include "dicionario.h"
#include "menu.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

#define CAMINHO_PADRAO "data/dicionario.csv"
#define CAMINHO_ALTERNATIVO "../data/dicionario.csv"

int main(int argc, char **argv)
{
    const char *caminho = (argc > 1) ? argv[1] : CAMINHO_PADRAO;
    Dicionario d;
    size_t lidas = 0;
    size_t ignoradas = 0;

    /* Ordenacao alfabetica de acentos quando o locale existir. */
    if (setlocale(LC_ALL, "") == NULL) {
        setlocale(LC_ALL, "C");
    }

    if (dic_iniciar(&d, caminho) != 0) {
        fprintf(stderr, "Erro: memoria insuficiente.\n");
        return 1;
    }

    if (dic_carregar(&d, &lidas, &ignoradas) == DIC_ERRO_ARQUIVO && argc == 1) {
        dic_limpar(&d);
        free(d.arquivo);
        d.arquivo = NULL;
        if (dic_iniciar(&d, CAMINHO_ALTERNATIVO) == 0) {
            dic_carregar(&d, &lidas, &ignoradas);
        }
    }
    printf("Dicionario: %zu verbetes carregados de %s", lidas, d.arquivo);
    if (ignoradas > 0) {
        printf(" (%zu linhas ignoradas)", ignoradas);
    }
    printf("\n");
    if (lidas == 0) {
        printf("Nenhum verbete carregado: use a opcao 1 para cadastrar.\n");
    }

    menu_executar(&d);
    dic_liberar(&d);
    return 0;
}
