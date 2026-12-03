#ifndef TEXTO_H
#define TEXTO_H

#include <stddef.h>

/* Duplica a string com malloc. NULL em falha. */
char *texto_duplicar(const char *s);

/* Dobra UTF-8: minuscula e sem acento. Aloca *saida. 0 ok, -1 sem memoria. */
int texto_dobrar(const char *entrada, char **saida);

/* Minuscula UTF-8 mantendo acentos (identidade da palavra). 0 ok, -1 sem memoria. */
int texto_minusculizar(const char *entrada, char **saida);

/* Remove \n e \r do fim da linha. */
void texto_limpar_fim_de_linha(char *s);

/* Apara espacos e tabs nas pontas, in place. Retorna s. */
char *texto_aparar(char *s);

/* 1 se a string e vazia ou so espacos. */
int texto_vazio(const char *s);

#endif
