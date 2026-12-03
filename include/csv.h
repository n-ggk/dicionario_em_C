#ifndef CSV_H
#define CSV_H

#include <stddef.h>
#include "dicionario.h"

/* Campos separados por ';'. Aspas duplas permitem ';' e quebra de linha.
   Ignora a linha de cabecalho. */
int csv_carregar(Dicionario *d, const char *caminho, size_t *lidas, size_t *ignoradas);

/* Grava cabecalho e um verbete por linha. Aspas duplas sao duplicadas. */
int csv_salvar(const Dicionario *d, const char *caminho);

#endif
