#include "texto.h"

#include <stdlib.h>
#include <string.h>

char *texto_duplicar(const char *s)
{
    size_t n;
    char *copia;

    if (s == NULL) {
        return NULL;
    }
    n = strlen(s) + 1;
    copia = malloc(n);
    if (copia != NULL) {
        memcpy(copia, s, n);
    }
    return copia;
}

/* Le um ponto de codigo UTF-8. Devolve quantos bytes consumiu, 0 se invalido. */
static size_t utf8_ler(const unsigned char *s, unsigned int *cp)
{
    unsigned char c = s[0];

    if (c < 0x80) {
        *cp = c;
        return 1;
    }
    if ((c & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
        *cp = ((unsigned int)(c & 0x1F) << 6) | (s[1] & 0x3F);
        return (*cp >= 0x80) ? 2 : 0;
    }
    if ((c & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *cp = ((unsigned int)(c & 0x0F) << 12) |
              ((unsigned int)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        return (*cp >= 0x800) ? 3 : 0;
    }
    if ((c & 0xF8) == 0xF0 && (s[1] & 0xC0) == 0x80 &&
        (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        *cp = ((unsigned int)(c & 0x07) << 18) |
              ((unsigned int)(s[1] & 0x3F) << 12) |
              ((unsigned int)(s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        return (*cp >= 0x10000u && *cp <= 0x10FFFFu) ? 4 : 0;
    }
    return 0;
}

/* Escreve o ponto de codigo em UTF-8. Devolve quantos bytes gravou. */
static size_t utf8_escrever(unsigned int cp, char *destino)
{
    if (cp < 0x80) {
        destino[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        destino[0] = (char)(0xC0 | (cp >> 6));
        destino[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        destino[0] = (char)(0xE0 | (cp >> 12));
        destino[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        destino[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    destino[0] = (char)(0xF0 | (cp >> 18));
    destino[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    destino[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    destino[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

/* Ligaduras e letras que viram mais de um caractere. NULL se nao for o caso. */
static const char *substituicao_especial(unsigned int cp)
{
    switch (cp) {
    case 0x00C6: case 0x00E6: return "ae";   /* Æ æ */
    case 0x0152: case 0x0153: return "oe";   /* Œ œ */
    case 0x00DF: return "ss";                /* ß */
    case 0x00D0: case 0x00F0: return "d";    /* Ð ð */
    case 0x0110: case 0x0111: return "d";    /* Đ đ */
    case 0x00DE: case 0x00FE: return "th";   /* Þ þ */
    case 0x0141: case 0x0142: return "l";    /* Ł ł */
    case 0x00D8: case 0x00F8: return "o";    /* Ø ø */
    default: return NULL;
    }
}

/* Base minuscula sem acento. 0 significa "descartar". */
static unsigned int base_sem_acento(unsigned int cp)
{
    if (cp < 0x80) {
        return (cp >= 'A' && cp <= 'Z') ? cp - 'A' + 'a' : cp;
    }

    /* Latin-1 Supplement. */
    if (cp >= 0x00C0 && cp <= 0x00C5) return 'a';
    if (cp == 0x00C7) return 'c';
    if (cp >= 0x00C8 && cp <= 0x00CB) return 'e';
    if (cp >= 0x00CC && cp <= 0x00CF) return 'i';
    if (cp == 0x00D1) return 'n';
    if (cp >= 0x00D2 && cp <= 0x00D6) return 'o';
    if (cp >= 0x00D9 && cp <= 0x00DC) return 'u';
    if (cp == 0x00DD) return 'y';
    if (cp >= 0x00E0 && cp <= 0x00E5) return 'a';
    if (cp == 0x00E7) return 'c';
    if (cp >= 0x00E8 && cp <= 0x00EB) return 'e';
    if (cp >= 0x00EC && cp <= 0x00EF) return 'i';
    if (cp == 0x00F1) return 'n';
    if (cp >= 0x00F2 && cp <= 0x00F6) return 'o';
    if (cp >= 0x00F9 && cp <= 0x00FC) return 'u';
    if (cp == 0x00FD || cp == 0x00FF) return 'y';

    /* Latin Extended-A. */
    switch (cp) {
    case 0x0100: case 0x0101: case 0x0102: case 0x0103:
    case 0x0104: case 0x0105: return 'a';
    case 0x0106: case 0x0107: case 0x0108: case 0x0109:
    case 0x010A: case 0x010B: case 0x010C: case 0x010D: return 'c';
    case 0x010E: case 0x010F: return 'd';
    case 0x0112: case 0x0113: case 0x0114: case 0x0115:
    case 0x0116: case 0x0117: case 0x0118: case 0x0119:
    case 0x011A: case 0x011B: return 'e';
    case 0x011C: case 0x011D: case 0x011E: case 0x011F:
    case 0x0120: case 0x0121: case 0x0122: case 0x0123: return 'g';
    case 0x0124: case 0x0125: return 'h';
    case 0x0128: case 0x0129: case 0x012A: case 0x012B:
    case 0x012C: case 0x012D: case 0x012E: case 0x012F:
    case 0x0130: return 'i';
    case 0x0134: case 0x0135: return 'j';
    case 0x0136: case 0x0137: return 'k';
    case 0x0139: case 0x013A: case 0x013B: case 0x013C:
    case 0x013D: case 0x013E: return 'l';
    case 0x0143: case 0x0144: case 0x0145: case 0x0146:
    case 0x0147: case 0x0148: return 'n';
    case 0x014C: case 0x014D: case 0x014E: case 0x014F:
    case 0x0150: case 0x0151: return 'o';
    case 0x0154: case 0x0155: case 0x0156: case 0x0157:
    case 0x0158: case 0x0159: return 'r';
    case 0x015A: case 0x015B: case 0x015C: case 0x015D:
    case 0x015E: case 0x015F: case 0x0160: case 0x0161: return 's';
    case 0x0162: case 0x0163: case 0x0164: case 0x0165: return 't';
    case 0x0168: case 0x0169: case 0x016A: case 0x016B:
    case 0x016C: case 0x016D: case 0x016E: case 0x016F:
    case 0x0170: case 0x0171: case 0x0172: case 0x0173: return 'u';
    case 0x0174: case 0x0175: return 'w';
    case 0x0176: case 0x0177: case 0x0178: return 'y';
    case 0x0179: case 0x017A: case 0x017B: case 0x017C:
    case 0x017D: case 0x017E: case 0x017F: return 'z';
    default: break;
    }

    /* Marcas combinantes (formas NFD): descarta. */
    if (cp >= 0x0300 && cp <= 0x036F) {
        return 0;
    }
    return cp;
}

/* Garante espaco livre para mais "precisa" bytes. 0 ok, -1 sem memoria. */
static int crescer(char **buf, size_t *capacidade, size_t usado, size_t precisa)
{
    size_t nova;
    char *novo;

    if (usado + precisa <= *capacidade) {
        return 0;
    }
    nova = *capacidade * 2 + precisa + 16;
    novo = realloc(*buf, nova);
    if (novo == NULL) {
        return -1;
    }
    *buf = novo;
    *capacidade = nova;
    return 0;
}

int texto_dobrar(const char *entrada, char **saida)
{
    size_t i = 0;
    size_t usado = 0;
    size_t capacidade;
    char *buf;

    if (entrada == NULL || saida == NULL) {
        return -1;
    }
    capacidade = strlen(entrada) * 3 + 16;
    buf = malloc(capacidade);
    if (buf == NULL) {
        return -1;
    }

    while (entrada[i] != '\0') {
        unsigned int cp = 0;
        size_t n = utf8_ler((const unsigned char *)entrada + i, &cp);
        const char *especial;

        if (n == 0) {
            i++;            /* byte invalido: descarta */
            continue;
        }
        i += n;

        especial = substituicao_especial(cp);
        if (especial != NULL) {
            size_t m = strlen(especial);
            if (crescer(&buf, &capacidade, usado, m + 1) != 0) {
                free(buf);
                return -1;
            }
            memcpy(buf + usado, especial, m);
            usado += m;
            continue;
        }

        {
            unsigned int base = base_sem_acento(cp);
            if (base == 0) {
                continue;
            }
            if (crescer(&buf, &capacidade, usado, 5) != 0) {
                free(buf);
                return -1;
            }
            usado += utf8_escrever(base, buf + usado);
        }
    }

    buf[usado] = '\0';
    *saida = buf;
    return 0;
}

/* Minuscula de um ponto de codigo, mantendo o acento. */
static unsigned int minusculizar(unsigned int cp)
{
    if (cp >= 'A' && cp <= 'Z') {
        return cp + 32;
    }
    if (cp >= 0x00C0 && cp <= 0x00DE && cp != 0x00D7) {
        return cp + 0x20;           /* À..Þ, exceto × */
    }
    if (cp == 0x0130) {
        return 0x0069;              /* İ */
    }
    if (cp == 0x0178) {
        return 0x00FF;              /* Ÿ */
    }
    if (cp >= 0x0100 && cp <= 0x017E && cp % 2 == 0 && cp != 0x0138) {
        return cp + 1;              /* pares maiusculo/minusculo do Latin Extended-A */
    }
    return cp;
}

int texto_minusculizar(const char *entrada, char **saida)
{
    size_t i = 0;
    size_t usado = 0;
    size_t capacidade;
    char *buf;

    if (entrada == NULL || saida == NULL) {
        return -1;
    }
    capacidade = strlen(entrada) * 2 + 16;
    buf = malloc(capacidade);
    if (buf == NULL) {
        return -1;
    }
    while (entrada[i] != '\0') {
        unsigned int cp = 0;
        size_t n = utf8_ler((const unsigned char *)entrada + i, &cp);

        if (n == 0) {
            i++;
            continue;
        }
        i += n;
        if (crescer(&buf, &capacidade, usado, 5) != 0) {
            free(buf);
            return -1;
        }
        usado += utf8_escrever(minusculizar(cp), buf + usado);
    }
    buf[usado] = '\0';
    *saida = buf;
    return 0;
}

void texto_limpar_fim_de_linha(char *s)
{
    size_t n;

    if (s == NULL) {
        return;
    }
    n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

char *texto_aparar(char *s)
{
    size_t n;
    char *inicio = s;

    if (s == NULL) {
        return NULL;
    }
    while (*inicio == ' ' || *inicio == '\t') {
        inicio++;
    }
    n = strlen(inicio);
    while (n > 0 && (inicio[n - 1] == ' ' || inicio[n - 1] == '\t')) {
        inicio[--n] = '\0';
    }
    if (inicio != s) {
        memmove(s, inicio, n + 1);
    }
    return s;
}

int texto_vazio(const char *s)
{
    if (s == NULL) {
        return 1;
    }
    while (*s != '\0') {
        if (*s != ' ' && *s != '\t' && *s != '\n' && *s != '\r') {
            return 0;
        }
        s++;
    }
    return 1;
}
