# Dicionário em C

Dicionário de português (palavra, classe gramatical e significado) escrito em **C puro**, com
menu interativo no terminal. O trabalho é uma aplicação prática de **Estruturas de Dados**:
o léxico é guardado por uma **lista duplamente encadeada**, indexado por uma **tabela hash**
para busca exata e por uma **trie** para busca por prefixo.

> Compila com `gcc -std=c11 -Wall -Wextra -pedantic`. Sem bibliotecas externas além da libc.

---

## 1. Problema, contexto e objetivos

**Problema.** Consultar e manter um dicionário gera três padrões de acesso com custos
diferentes: verificar se uma palavra existe, obter o significado e listar palavras por prefixo
(autocomplete/correção). Percorrer todas as palavras em cada consulta é lento e piora conforme
o léxico cresce. Além disso, o português tem acentos: o usuário digita `coracao` e espera
encontrar `coração`.

**Público e contexto de uso.** Estudantes e qualquer pessoa que use o terminal para consultar
ou montar um léxico próprio. Também serve como material didático: o mesmo problema exige
estruturas diferentes para padrões de acesso diferentes.

**Objetivos.**

1. Guardar os verbetes (palavra, classe, significado) em uma lista encadeada.
2. Responder à busca exata em tempo médio constante com uma tabela hash.
3. Listar e sugerir palavras por prefixo com uma trie.
4. Persistir o léxico em arquivo CSV (carregar ao iniciar, salvar ao sair).
5. Tratar os casos-limite: léxico vazio, palavra inexistente, palavra duplicada, entrada
   inválida, arquivo ausente ou corrompido.

---

## 2. Estruturas de dados escolhidas

Três estruturas, cada uma com um papel distinto. A lista é a **dona dos dados**; a hash e a
trie apenas guardam ponteiros para os nós dela.

```c
typedef struct {
    char *palavra;     /* forma original, como foi digitada */
    char *chave;       /* forma dobrada: minúscula, sem acento (busca) */
    char *exata;       /* forma minúscula com acento (identidade) */
    char *classe;      /* substantivo, verbo, ... */
    char *significado;
} Verbete;

typedef struct NoLista {
    Verbete dados;
    struct NoLista *ant;
    struct NoLista *prox;
} NoLista;
```

### 2.1 Lista duplamente encadeada — armazenamento

Guarda os verbetes na ordem de inserção e é o ponto de partida do percurso completo, usado para
listar tudo e para escrever o CSV. Os ponteiros `ant` e `prox` permitem desenlacar um nó em
O(1) quando a hash já apontou qual é o nó.

| Operação | Custo |
|---|---|
| Inserir no fim (ponteiro de cauda) | O(1) |
| Percurso completo | O(n) |
| Remover um nó conhecido | O(1) |

### 2.2 Tabela hash com encadeamento — busca exata

Índice sobre os nós da lista: cada balde é uma corrente de `EntradaHash`. Posiciona pela chave
dobrada (FNV-1a de 64 bits) e desempata pela forma exata, o que mantém `avô` e `avó` como
entradas distintas.

| Operação | Custo |
|---|---|
| Inserir / buscar / remover | O(1) médio |
| Fator de carga | 0,75, com redimensionamento e redistribuição |

### 2.3 Trie — busca por prefixo

Árvore de caracteres sobre a chave dobrada. Cada nó guarda um vetor **ordenado** de filhos
(busca binária pelo rótulo) em vez de 256 ponteiros fixos, o que evita o custo de uma trie
ingênua. Como a chave é dobrada, palavras que só diferem por acento terminam no mesmo nó, que
mantém uma corrente de verbetes.

| Operação | Custo |
|---|---|
| Inserir / buscar palavra | O(k), k = tamanho da chave |
| Listar por prefixo | O(k + m), m = palavras do prefixo |

### 2.4 Comparação e justificativa

| Estrutura | Busca exata | Prefixo | Inserir | Remover | Papel |
|---|---|---|---|---|---|
| Lista encadeada | O(n) | O(n) | O(1) | O(n) O(1)* | dona dos dados e percurso |
| Hash encadeado | O(1) médio | O(n) | O(1) médio | O(1) médio | busca exata |
| Trie de prefixos | O(k) | O(k + m) | O(k) | O(k) | sugestões por prefixo |

\* O(1) quando o nó já é conhecido, que é o caso da remoção feita pela hash.

A escolha segue o que os dicionários e corretores reais fazem:

- **Hash é o padrão para busca exata.** O Hunspell monta "a hash table from a munched word list"
  e resolve `lookup` com `tableptr[hash(word,len)]`; o GNU Aspell descreve a lista principal de
  palavras como "... hash table ...". Nenhum corretor ortográfico conhecido usa trie para busca
  exata.
- **Trie é o padrão para prefixo.** O Lucene indexa termos em FST ("requires far less RAM than
  other SortedMap implementations"); o completion suggester do Elasticsearch existe para
  type-ahead; DAWG, darts-clone e MARISA são tries comprimidos usados em busca preditiva.
- **A lista encadeada cumpre o papel de coleção canônica**, dá a ordem de inserção e é a única
  estrutura que percorre tudo sem custo de ordenação.

---

## 3. Compilação e execução

```bash
make            # compila e gera o binário ./dicionario
make run        # compila e executa
make test       # executa os testes (99 verificações)
make memcheck   # executa os testes com AddressSanitizer e UBSan
make clean      # remove os artefatos
```

Para usar outro arquivo de dados:

```bash
./dicionario caminho/para/dicionario.csv
```

O programa abre o menu:

```
==== Dicionario ====
 1. Inserir verbete
 2. Buscar palavra exata
 3. Buscar por prefixo (sugestoes)
 4. Listar todos
 5. Remover verbete
 6. Estatisticas
 7. Salvar em arquivo
 8. Recarregar arquivo
 0. Sair
Opcao:
```

---

## 4. Demonstração

Conjunto de dados de teste: `data/dicionario.csv`, com **93 verbetes** cobrindo acentos
(`ação`, `coração`, `avô`, `avó`, `pêssego`, `álcool`, `exceção`).

**Busca por prefixo (opção 3)** — a trie responde em O(k + m):

```
Opcao: 3
Prefixo: cora
1 sugestao(oes) por prefixo:
  coração
```

**Busca exata (opção 2)** — a hash responde em O(1) médio:

```
Opcao: 2
Palavra: casa
  casa (substantivo)
     Construção destinada à moradia.
(busca exata na tabela hash)
```

**Busca sem acento (opção 2)** — a hash não acha forma exata, o programa cai na busca tolerante
e ainda sugere pelo prefixo:

```
Opcao: 2
Palavra: coracao
Palavra nao encontrada.
Sem considerar o acento, existe:
  coração (substantivo)
     Órgão que bombeia o sangue pelo corpo.
1 sugestao(oes) por prefixo:
  coração
```

**Palavra duplicada (opção 1)** — a hash detecta antes de inserir; o verbete atual é mostrado:

```
Opcao: 1
Palavra: ZEBRA
Classe (substantivo, verbo, ...): x
Significado: y
A palavra ja existe.
  zebra (substantivo)
     Animal equídeo de listras pretas e brancas.
```

**Remoção (opção 5)** — sai das três estruturas:

```
Opcao: 5
Palavra: zebra
Verbete removido das tres estruturas.
```

**Estatísticas (opção 6)** — permite comparar o comportamento das estruturas:

```
Opcao: 6
Arquivo          : data/dicionario.csv
Verbetes         : 92
Lista            : 92 nos
Hash             : 92 entradas, 128 baldes, 65 ocupados, carga 0,72
Trie             : 92 palavras, 453 nos
Memoria estimada : 40538 bytes
```

---

## 5. Como as estruturas aparecem no código

| Arquivo | Estrutura | Operações principais |
|---|---|---|
| `src/lista.c` | lista duplamente encadeada | `lista_inserir_fim`, `lista_buscar`, `lista_buscar_exata`, `lista_remover_no`, `lista_percorrer` |
| `src/hash.c` | tabela hash com encadeamento | `hash_fnv1a`, `hash_inserir`, `hash_buscar`, `hash_buscar_exata`, `hash_remover`, `redimensionar` |
| `src/trie.c` | trie de prefixos | `trie_inserir`, `trie_buscar`, `trie_contem`, `trie_remover`, `trie_prefixo`, `podar`, `coletar` |
| `src/dicionario.c` | integra as três | `dic_inserir`, `dic_buscar`, `dic_buscar_tolerante`, `dic_remover`, `dic_por_prefixo` |
| `src/texto.c` | chaves de busca | `texto_dobrar` (minúscula sem acento), `texto_minusculizar` (identidade) |
| `src/csv.c` | persistência | `csv_carregar`, `csv_salvar` |
| `src/menu.c` | interface | `menu_executar` e uma função por opção |

A invariante central fica em `dic_inserir` e `dic_remover`: **todo verbete existe nas três
estruturas ao mesmo tempo**. A inserção só é confirmada se as três aceitarem o verbete; se a
trie falhar, a hash e a lista são desfeitas. A remoção sempre acontece na ordem
**hash → trie → lista**, para que nenhuma estrutura fique apontando para um nó já liberado.

---

## 6. Formato do arquivo de dados

CSV com ponto e vírgula (significados contêm vírgulas):

```
palavra;classe;significado
coração;substantivo;Órgão que bombeia o sangue pelo corpo.
```

- A primeira linha de cabeçalho é ignorada.
- Aspas duplas permitem `;` e quebra de linha dentro de um campo, e são escapadas como `""`.
- Linhas inválidas são descartadas e contadas no carregamento.
- O salvamento grava em arquivo temporário e usa `rename`, para não corromper o léxico se a
  escrita falhar.

---

## 7. Acentos e caixa: modelo de duas chaves

Cada verbete guarda duas formas derivadas da palavra digitada:

| Campo | Exemplo (`Ação`) | Uso |
|---|---|---|
| `palavra` | `Ação` | exibição e gravação |
| `chave` | `acao` | posição na hash e caminho na trie |
| `exata` | `ação` | identidade da palavra (desempate) |

- A **chave dobrada** remove acentos (inclusive formas NFD, com marcas combinantes) e passa para
  minúsculas. É o que permite buscar `coracao` e achar `coração`, e o que faz `AÇÃO`, `ação` e
  `Acao` caírem no mesmo lugar.
- A **forma exata** mantém o acento e só ajusta a caixa. É o que distingue `avô` de `avó`:
  as duas coexistem e cada uma é encontrada pela sua escrita correta.
- `dic_buscar` usa as duas (busca exata); `dic_buscar_tolerante` cai para qualquer variante de
  acento da mesma chave e é usada para sugerir quando a busca exata falha.

Armadilhas tratadas: `strcmp` ordena palavras acentuadas depois de `z` (por isso a exibição usa
`strcoll`, quando o locale `pt_BR.UTF-8` existe); `tolower` de `<ctype.h>` opera em byte e
depende de locale, então a dobra usa tabela própria sobre pontos de código UTF-8.

---

## 8. Casos-limite tratados

| Caso | Comportamento |
|---|---|
| Léxico vazio | "Dicionario vazio." na listagem; busca devolve "nao encontrada" |
| Palavra inexistente | "Palavra nao encontrada." + variante sem acento + sugestões por prefixo |
| Palavra duplicada | Rejeitada, com o verbete atual exibido |
| Prefixo sem resultados | "Nenhuma palavra comeca com X." |
| Arquivo ausente | Avisa e inicia vazio; se não for o caminho padrão, tenta `../data/dicionario.csv` |
| Linha CSV inválida | Descartada e contada; o carregamento continua |
| Campo vazio | Preenchido com vazio; palavra vazia é recusada |
| Colunas a mais | Linha descartada, sem travar o parser |
| Entrada longa demais | Truncada com aviso, resto da linha descartado |
| Memória esgotada | `malloc` verificado; a inserção é desfeita nas três estruturas |

---

## 9. Testes

`tests/test.c` usa um contador próprio de verificações (sem framework externo) e retorna código
de saída diferente de zero se algo falhar.

```
make test
...
============================
Verificacoes: 99, falhas: 0
TODOS OS TESTES PASSARAM
```

Cobertura:

- **texto** — dobra de acentos, formas NFD, minúsculas com acento mantido.
- **lista** — inserção no fim, encadeamento nos dois sentidos, busca, remoção do primeiro, do
  meio e do último, percurso.
- **hash** — 50 chaves com capacidade mínima (colisões forçadas), busca de todos, remoção de
  metade, remoção inexistente, redimensionamento acima do fator 0,75.
- **trie** — inserção, busca exata, prefixo ausente, prefixo vazio, ordem lexicográfica, corrente
  de variantes acentuadas, remoção com poda dos nós órfãos.
- **dicionário** — estrutura vazia, palavra só com espaços, duplicata por caixa (`CASA`),
  convivência de `avô` e `avó`, busca exata x tolerante, contagem das três estruturas.
- **CSV** — ida e volta com campos contendo `;` e aspas, acento preservado, cabeçalho ignorado.
- **integração** — 100 inserções e 30 remoções pseudoaleatórias; ao final, lista, hash e trie
  concordam, e todo nó da lista está na hash e na trie.

`make memcheck` roda os mesmos testes com **AddressSanitizer** e **UBSan**; a execução termina
com `exit=0` e nenhum erro ou vazamento de memória.

---

## 10. Organização do repositório

```
.
├── Makefile
├── README.md
├── data/dicionario.csv      # conjunto de dados de teste
├── docs/
│   ├── PLANO.md             # plano do projeto
│   └── TAREFA_2_ED.pdf      # enunciado da atividade
├── include/                 # cabeçalhos (interfaces das estruturas)
├── src/                     # implementação
└── tests/test.c             # testes
```

---

## 11. Limitações e melhorias

- A trie usa a chave dobrada, então palavras que só diferem por acento compartilham o nó: a
  ordenação exata dentro de um prefixo segue a ordem de inserção, não a colação do português.
- `dic_buscar_tolerante` devolve a primeira variante de acento da chave; com vários homógrafos,
  o critério de desempate é a ordem de inserção.
- Sem ordenação alfabética persistente: a listagem ordena em memória a cada chamada, com
  `qsort` + `strcoll`.
- Melhorias naturais: ranking de sugestões por distância de edição, árvore balanceada para manter
  o léxico ordenado em disco e um painel de desempenho medindo as três estruturas com léxicos
  de tamanhos diferentes.

---

## 12. Fontes consultadas

- Hunspell — `hashmgr.cxx` (hash do léxico) e `suggestmgr.cxx`: https://github.com/hunspell/hunspell
- GNU Aspell — `readonly_ws.cpp`, `suggest.cpp`, `phonetic.cpp`: https://github.com/GNUAspell/aspell
- darts-clone (double-array trie, DAWG): https://github.com/s-yata/darts-clone
- MARISA trie (busca por prefixo e preditiva, memória por chave): https://github.com/s-yata/marisa-trie
- Aoe, J. *An Efficient Digital Search Algorithm by Using a Double-Array Structure*, IEEE TSE 15(9), 1989.
- Appel & Jacobson. *The World's Fastest Scrabble Program*, CACM, 1988.
- Bentley & Sedgewick. *Fast Algorithms for Sorting and Searching Strings*, SODA 1997.
- Lucene FST: https://blog.mikemccandless.com/2010/12/using-finite-state-transducers-in.html
- Elasticsearch completion suggester: https://www.elastic.co/guide/en/elasticsearch/reference/current/search-suggesters.html
- Lua `ltable.c` (hash com encadeamento): https://github.com/lua/lua/blob/master/ltable.c
- CPython `dictobject.c`: https://github.com/python/cpython/blob/main/Objects/dictobject.c
- glibc `hsearch(3)`: https://man7.org/linux/man-pages/man3/hsearch.3.html
- gperf: https://www.gnu.org/software/gperf/manual/gperf.html
- UAX #15 (normalização Unicode): https://unicode.org/reports/tr15/
- UTS #10 (colação): https://unicode.org/reports/tr10/
- `strcoll(3)`: https://man7.org/linux/man-pages/man3/strcoll.3.html
