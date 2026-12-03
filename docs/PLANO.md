# Plano do projeto — Dicionário em C

> Atividade Prática de Estruturas de Dados (prof. Lídio CAMPOS).
> Aplicação: dicionário de português (palavras + significados) em C puro, interativo no terminal.
> Estrutura obrigatória: lista encadeada. Estruturas auxiliares: tabela hash e trie.

## 1. Problema, contexto e objetivos

**Problema.** Consultar e manter um dicionário de português exige três operações com custos
diferentes: verificar se uma palavra existe, obter o significado e encontrar palavras por
prefixo (autocomplete/correção). Uma varredura linear em todas as palavras é lenta e não
escala quando o léxico cresce.

**Público/contexto de uso.** Estudantes e qualquer usuário de terminal que precise consultar
ou montar um léxico próprio. É também material didático: demonstra como escolher estruturas
adequadas a cada padrão de acesso do mesmo problema.

**Objetivos.**
1. Armazenar verbetes (palavra, classe gramatical, significado) com a lista encadeada.
2. Buscar palavra exata em tempo médio constante com a tabela hash.
3. Listar palavras por prefixo com a trie (operação que hash e lista não fazem bem).
4. Carregar e salvar o léxico em arquivo CSV.
5. Tratar casos-limite (léxico vazio, palavra inexistente, duplicada, entrada inválida, arquivo ausente).

## 2. Estruturas de dados e justificativa

Três estruturas, cada uma com papel distinto. Justificativa baseada em projetos reais.

### 2.1 Lista encadeada (obrigatória) — armazenamento

Guarda os verbetes na ordem de inserção. É a dona dos dados (as demais estruturas apenas
apontam para os nós). Permite percorrer todos os verbetes (`listar`), ponto de partida da
varredura completa e da escrita do CSV.

- Inserir no fim (com ponteiro de cauda): O(1).
- Buscar/remover por varredura: O(n).
- Memória: ~40 B por palavra além do texto.
- Precedente: é a estrutura base de listas de palavras e de encadeamento da hash ("chained
  scatter table", `ltable.c` do Lua).

### 2.2 Tabela hash com encadeamento — busca exata O(1)

Índice sobre os nós da lista. Cada balde é uma lista encadeada de nós, o que reaproveita a
prática de encadeamento e mantém o código pequeno.

- Inserir/buscar/remover: O(1) médio.
- Função de hash: FNV-1a de 64 bits sobre a chave dobrada.
- Desempate pela forma exata, para `avô` e `avó` continuarem distintas.
- Fator de carga alvo 0,75, com redimensionamento (dobra tamanho, rehash dos nós).
- Não resolve prefixo: continua O(n).
- Precedente: Hunspell monta "a hash table from a munched word list" e faz `lookup` em
  `tableptr[hash(word,len)]` (`src/hunspell/hashmgr.cxx`); Aspell descreve "Aspell's main word
  list is laid out as follows: ... hash table ..." (`modules/speller/default/readonly_ws.cpp`).

### 2.3 Trie (árvore de prefixos) — busca por prefixo O(k+m)

Árvore de caracteres sobre a chave dobrada. Cada nó tem ponteiro para o pai e mantém uma
**corrente de verbetes**: palavras que só diferem por acento compartilham o caminho e terminam no
mesmo nó, que guarda todas elas. O vetor de filhos é ordenado, então a listagem sai em ordem
lexicográfica sem ordenação extra.

- Inserir/buscar palavra: O(k), k = tamanho da chave.
- Listar por prefixo: O(k + m), m = palavras do prefixo.
- Filhos: vetor ordenado de caracteres ASCII com busca binária, em vez de 256 ponteiros fixos,
  o que evita ~2 KB por nó de uma trie ingênua.
- Precedente: Lucene indexa termos em FST ("requires far less RAM than other SortedMap
  implementations, but has a higher CPU cost during lookup"); o completion suggester do
  Elasticsearch existe para type-ahead; DAWG/double-array/MARISA são tries comprimidos
  estáticos (MARISA: ~5,2 B/chave em 9,8 M de títulos da Wikipédia).

### 2.4 Comparação

| Estrutura | Busca exata | Prefixo | Inserir | Remover | Papel no projeto |
|---|---|---|---|---|---|
| Lista encadeada | O(n) | O(n) | O(1) cauda | O(n) | dona dos dados, percurso total |
| Hash encadeado | O(1) médio | O(n) | O(1) médio | O(1) médio | validação rápida, sem duplicatas |
| Trie | O(k) | O(k+m) | O(k) | O(k) | autocomplete/prefixo |

A escolha segue o padrão dos spell-checkers de produção (hash para exatidão) somado ao padrão
das ferramentas de busca (trie para prefixo). Nenhum dos dois substitui a lista: ela é a
coleção canônica e ordena a escrita em disco.

## 3. Organização do código

```
dicionario_em_C/
├── Makefile
├── README.md            # apresentação do projeto (GitHub)
├── docs/
│   ├── PLANO.md         # este documento
│   └── TAREFA_2_ED.pdf  # enunciado
├── data/
│   └── dicionario.csv   # dataset de teste (léxico inicial)
├── include/
│   ├── lista.h
│   ├── hash.h
│   ├── trie.h
│   ├── texto.h          # normalização de acentos/caixa (UTF-8)
│   ├── csv.h
│   ├── dicionario.h     # operações de domínio
│   └── menu.h
├── src/
│   ├── lista.c
│   ├── hash.c
│   ├── trie.c
│   ├── texto.c
│   ├── csv.c
│   ├── dicionario.c
│   ├── menu.c
│   └── main.c
└── tests/
    └── test.c
```

Compilação: `gcc -std=c11 -Wall -Wextra -pedantic`. Sem bibliotecas externas além da libc.

### Contrato entre os módulos

`dicionario.c` é a única camada que conhece as três estruturas juntas. Ela mantém a invariante
central: **todo verbete existe nas três estruturas ao mesmo tempo**; inserir/remover opera as
três de forma atômica (remove primeiro para não deixar ponteiro pendurado).

```c
typedef struct Verbete {
    char *palavra;      // forma original, com acento
    char *chave;        // forma dobrada: minúscula, sem acento (busca)
    char *exata;        // forma minúscula com acento (identidade)
    char *classe;       // "substantivo", "verbo", ...
    char *significado;
} Verbete;
```

A dupla `chave`/`exata` é o que permite ter busca tolerante a acento sem fundir `avô` e `avó`.

## 4. Interface (menu interativo)

```
==== Dicionário ====
 1. Inserir verbete
 2. Buscar palavra exata
 3. Buscar por prefixo (sugestões)
 4. Listar todos
 5. Remover verbete
 6. Estatísticas
 7. Salvar em arquivo
 8. Recarregar arquivo
 0. Sair
Opção:
```

- Leitura de linha com `fgets` + remoção de `\n`; jamais `gets`.
- Opção inválida e entrada vazia não encerram o programa.
- "Recarregar" libera tudo antes de ler de novo (nenhum vazamento).

## 5. Dados e persistência

Formato CSV: `palavra;classe;significado`. Ponto e vírgula como separador porque significados
contêm vírgulas. Uma linha de cabeçalho é ignorada se presente.

```
palavra;classe;significado
abacaxi;substantivo;Fruto tropical de casca espinhosa.
```

- Aspas duplas permitem `;` e quebra de linha dentro do campo.
- `data/dicionario.csv` é o dataset de teste (≈60–120 verbetes cobrindo acentos: `ação`,
  `coração`, `avô`, `avó`, `pêssego`, `álcool`, `exceção`).
- Salvar escreve em arquivo temporário e renomeia (`rename`), evitando corromper o léxico se
  a escrita falhar.

## 6. Normalização de acentos e caixa (UTF-8)

Cada verbete guarda duas formas derivadas da entrada, e toda comparação usa uma delas:

1. **Chave dobrada** (`texto_dobrar`): decodifica UTF-8 em pontos de código, passa para minúscula
   e remove diacríticos (tabela Latin-1 e Latin Extended-A; marcas combinantes de formas NFD são
   descartadas). Posiciona na hash e no caminho da trie. É o que faz `AÇÃO`, `ação` e `acao`
   caírem no mesmo lugar.
2. **Forma exata** (`texto_minusculizar`): minúscula mantendo o acento. É a identidade da palavra
   e o desempate na hash, o que mantém `avô` e `avó` como entradas distintas.

Com isso existem duas buscas: `dic_buscar` (exata, caixa indiferente e acento significativo) e
`dic_buscar_tolerante` (aceita qualquer variante de acento da mesma chave, usada para sugerir).

Armadilhas tratadas: `strcmp` ordena acentuadas depois de `z` e `tolower` de `<ctype.h>` opera em
byte e depende de locale — por isso a dobra usa tabela própria, e a ordenação de exibição usa
`strcoll` com `pt_BR.UTF-8` quando disponível.

## 7. Casos-limite tratados

| Caso | Comportamento |
|---|---|
| Léxico vazio | "Dicionário vazio." sem erro |
| Palavra inexistente | "Palavra não encontrada." + sugestão por prefixo mais próximo |
| Palavra duplicada | Rejeita, mostra que já existe e permite ver o verbete atual |
| Prefixo sem resultados | "Nenhuma palavra com o prefixo X." |
| Arquivo ausente/corrompido | Avisa e inicia com léxico vazio; não aborta |
| Linha CSV inválida | Descarta a linha, conta e reporta quantas foram ignoradas |
| Campo faltando | Preenche com vazio e sinaliza |
| Entrada longa demais | Trunca e avisa |
| Memória esgotada | `malloc` checado; erro claro e rollback da inserção |

## 8. Testes (`make test`)

`tests/test.c` usa um contador próprio de verificações (sem framework externo) e devolve código de
saída diferente de zero se algo falhar. Hoje são **99 verificações**, todas passando. Cobre:

- **texto:** dobra de acentos, formas NFD, minúsculas com acento mantido.
- **lista:** inserir no fim, encadeamento nos dois sentidos, busca presente/ausente, remover
  primeiro/meio/último, percurso, lista vazia.
- **hash:** 50 chaves com capacidade mínima (colisão forçada), busca de todas, remoção de metade,
  remoção inexistente, redimensionamento acima do fator 0,75.
- **trie:** inserir, busca exata, prefixo ausente, prefixo vazio, ordem lexicográfica, corrente de
  variantes acentuadas, remoção com poda de nós órfãos.
- **dicionário:** léxico vazio, palavra só com espaços, duplicata por caixa (`CASA`), convivência
  de `avô` e `avó`, busca exata x tolerante, contagem das três estruturas.
- **csv:** ida e volta com campos contendo `;` e aspas, acento preservado, cabeçalho ignorado.
- **integração:** 100 inserções e 30 remoções pseudoaleatórias; ao final as três estruturas
  concordam e todo nó da lista está na hash e na trie.

`make test` retorna exit code 0 só se todos os testes passarem. `make memcheck` roda os mesmos
testes com ASan e UBSan (execução limpa, sem vazamentos).

## 9. Cronograma sugerido (duas semanas)

| Dia | Entrega |
|---|---|
| 1 | `lista.c/h`, `texto.c/h`, testes das duas |
| 2 | `hash.c/h`, testes de colisão e resize |
| 3 | `trie.c/h`, testes de prefixo |
| 4 | `csv.c/h` + `data/dicionario.csv` |
| 5 | `dicionario.c/h` (integração das três) |
| 6 | `menu.c` + `main.c`, sessão de demonstração |
| 7 | Casos-limite e validação de entrada |
| 8 | `make test` completo + valgrind limpo |
| 9 | README (apresentação) e slides |
| 10 | Ensaio da demonstração ao vivo |

## 10. Riscos

- **Trié com muitos filhos por nó:** resolvido com vetor ordenado de filhos e busca binária.
- **Acentos e UTF-8 em C:** resolvido com a dobra central em `texto.c`; é o módulo mais testado.
- **Ponteiro pendurado entre estruturas:** resolvido removendo sempre na ordem hash → trie → lista.
- **Escopo:** se o prazo apertar, a trie sai e a opção 3 do menu passa a varrer a lista
  (perde-se a justificativa de prefixo, não a aplicação).

## 11. Fontes consultadas

- Hunspell — `hashmgr.cxx`, `suggestmgr.cxx`: https://github.com/hunspell/hunspell
- GNU Aspell — `readonly_ws.cpp`, `suggest.cpp`, `phonetic.cpp`: https://github.com/GNUAspell/aspell
- darts-clone (double-array/DAWG): https://github.com/s-yata/darts-clone
- MARISA trie (prefixo/preditivo, memória): https://github.com/s-yata/marisa-trie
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
