# mypas — Compilador para um subconjunto de Pascal (em desenvolvimento)

Compilador didático em C, construído de forma incremental, para um subconjunto da
linguagem Pascal (léxico, sintático e geração de código em assembly x86). Projeto
de estudo de disciplina de Compiladores — ainda incompleto.

## Estrutura do projeto

```
include/        headers públicos usados pelo build (único local de verdade dos .h)
*.c (raiz)      fontes do compilador: main.c, lexer.c, parser.c, symtab.c, keywords.c
Makefile        build do executável "mypas"
*.pas           programas Pascal de teste/entrada
test-as*.c,
math-cases.c,
test_float_as.c,
*.s             experimentos avulsos de assembly (não fazem parte do build do
                compilador; usados para estudar saída do gcc -S)
```

## Build

```
make
```

Gera o executável `mypas`.

## Uso

```
./mypas arquivo_entrada [arquivo_saida]
```

- `arquivo_entrada` (obrigatório): caminho do programa Pascal de entrada. Se
  omitido, o `mypas` imprime uma mensagem de uso em `stderr` e encerra com
  status de falha.
- `arquivo_saida` (opcional): nome do arquivo onde o assembly gerado será
  gravado. Se omitido, usa `a.out` (esse nome **não** é um executável — é só
  texto assembly, apesar do nome; veja a seção abaixo para montar/ligar).
- O compilador nunca lê de stdin nem escreve o código gerado em stdout:
  diagnósticos, mensagens de erro e o resumo de erros sempre vão para
  `stderr`. Falhas ao abrir o arquivo de entrada ou ao gravar o de saída são
  reportadas em `stderr` e o programa encerra com status de falha.
- **O arquivo de saída só é criado se a compilação terminar sem erros.** O
  código gerado vai primeiro para um arquivo temporário; se houver qualquer
  erro sintático ou semântico, o resumo (`N erro(s) sintático(s), M
  semântico(s)`) é impresso em `stderr`, o programa encerra com status de
  falha, e **o caminho de `arquivo_saida` nunca é sequer aberto** — ou seja,
  um arquivo preexistente nesse caminho (de uma compilação anterior
  bem-sucedida, por exemplo) não é apagado nem sobrescrito.

### Montagem, ligação e execução dos exemplos

O arquivo gerado é assembly x86-64 textual, sintaxe AT&T, para o GNU
assembler (GAS). Para transformar em um executável e rodar:

```
./mypas test-pas.pas saida.s
as --64 -o saida.o saida.s
gcc -o saida_exec saida.o
./saida_exec; echo "codigo de saida: $?"
```

- `as --64 -o saida.o saida.s` monta o texto gerado em um objeto ELF de
  64 bits.
- `gcc -o saida_exec saida.o` liga o objeto usando o `gcc` só como driver de
  ligação (ele resolve a inicialização do runtime C em torno de `main`, que é
  o símbolo que o código gerado exporta) — não é usado para compilar nada,
  só para ligar.
- O programa gerado sempre retorna `0` ao final de `main` (ver limitações
  conhecidas abaixo sobre o que ainda não é traduzido dentro do corpo).

Exemplos documentados:

- `test-pas.pas`: programa simples, sem subprogramas aninhados. Deve montar e
  rodar, retornando `0`.
- `test-pas-procedures.pas`: usa procedimentos aninhados com parâmetros
  (`VAR` e por valor) e variáveis de escopos externos — exercita a ligação
  estática (ver seção "Convenção de chamada" abaixo). Deve montar e rodar,
  retornando `0`.
- `test-pas-error-1.pas`: teste de erro proposital (comentário sem
  fechamento, que consome o resto do arquivo incluindo o `end.` final). Rodar
  `./mypas test-pas-error-1.pas saida.s` deve **falhar** (status diferente de
  zero), imprimir pelo menos um diagnóstico de erro sintático em `stderr`, e
  **não criar** `saida.s`.

Há também uma bateria maior de testes em `Bateria de testes/` (5 "correto",
5 "erro"), com o script `run-tests.sh` para rodar todos de uma vez (requer
`make`/`gcc`/`as` — ver a seção de montagem acima):

```
./run-tests.sh
```

---

## Convenção de chamada adotada

Como o material de aula não definia uma convenção de registro de ativação
pronta para reaproveitar (só prólogo/epílogo de uma função isolada, sem
parâmetros nem aninhamento — ver a entrada de changelog abaixo para a
investigação), esta é a convenção projetada e documentada para os
subprogramas (`procedure`/`function`) e para o acesso a variáveis de escopos
externos:

- **Ligação estática (static link)**, não display — escolha permitida pelo
  enunciado; combina com o "nível léxico" (`lexlvl`) que o projeto já usa.
- **Registro de ativação** (cresce para baixo a partir de `%rbp`):
  - `0(%rbp)`: `%rbp` salvo · `8(%rbp)`: endereço de retorno (prólogo/epílogo padrão)
  - `16(%rbp)`: ligação estática — ponteiro para o registro de ativação do
    escopo léxico que contém a **declaração** do subprograma chamado
  - `24(%rbp)`, `32(%rbp)`, ...: parâmetros, na ordem declarada (1º parâmetro
    sempre no offset mais baixo, independente da aridade)
  - `-8(%rbp)`, `-16(%rbp)`, ...: variáveis locais, na ordem declarada
  - Todo slot (parâmetro ou local) tem **8 bytes**, inteiro ou real — mais
    simples que empacotar por tamanho e evita bugs de alinhamento (um
    `double`/ponteiro de 8 bytes no meio de inteiros de 4 bytes exige
    padding; com slots uniformes essa classe de bug não existe).
- **Convenção de chamada**: o chamador avalia e empilha cada argumento **na
  ordem em que aparece** (`pushq %rax`, ou duas instruções equivalentes para
  um valor real em `%xmm0`), empilha a ligação estática computada, e só
  então executa `call`. Quem limpa a pilha depois é o **chamador**
  (`addq`). Como a pilha cresce para baixo, o último argumento empilhado fica
  mais perto da ligação estática: o último parâmetro declarado recebe `24`, e
  o primeiro recebe `24 + 8 * (aridade - 1)`. A atribuição dos offsets é feita
  depois que `parmlist()` termina e a aridade total é conhecida.
  - **Cálculo da ligação estática**: seja `D` o nível léxico declarado do
    subprograma chamado (nível em que roda o seu corpo) e `C` o nível do
    ponto de chamada. `hops = C - (D-1)`. Se `hops == 0`, passa o `%rbp`
    atual; senão, anda `hops` vezes pela cadeia de ligação estática
    (`16(%rbp)` repetidamente) a partir do `%rbp` atual.
  - **Acesso a uma variável** declarada no nível `D` a partir de um ponto de
    uso no nível `C`: `hops = C - D`; se `0`, acesso direto `offset(%rbp)`;
    senão, anda `hops` vezes pela cadeia e acessa `offset(%reg)` no registro
    temporário resultante. A mesma fórmula de saltos vale tanto para
    variáveis quanto para a ligação estática passada numa chamada, porque o
    nível registrado para o **nome** de um subprograma já é o nível que
    **contém** seu corpo (um a menos que o nível em que o corpo roda).
- **Parâmetros `VAR`** (por referência): o chamador empilha o **endereço** do
  argumento (`leaq`) em vez do valor; o acesso dentro do corpo soma uma
  indireção extra (carrega o ponteiro, depois acessa `(%reg)`).
- **Retorno de função**: convenção clássica de Pascal — atribuir ao nome da
  própria função (`nomefuncao := expr`) dentro do seu próprio corpo grava o
  resultado em `%eax`/`%xmm0`, exatamente como uma atribuição normal; não há
  slot de retorno separado no registro de ativação.
- **Sem reserva explícita de pilha para locais** (`subq` no prólogo): os
- **Variáveis locais**: cada bloco reserva com `subq` o espaço dos slots
  declarados antes de emitir suas chamadas e seu corpo. Assim, chamadas
  subsequentes não sobrescrevem locais que estejam abaixo de `%rbp`.

---

## Histórico de alterações

> Convenção deste projeto: **toda alteração relevante no código é registrada
> aqui**, nesta seção, no momento em que é feita — com o quê mudou, por quê, e
> em quais arquivos. Isso vale também para alterações futuras (não só as
> listadas abaixo). Novas entradas devem ser adicionadas no topo da lista.

### 2026-12-09 — Corrige montagem de reais e crashes na bateria

1. **Constantes reais**: o carregamento imediato via `movss` não é aceito pelo
  GAS. Agora os bits IEEE-754 são copiados para um inteiro e transferidos
  para `%xmm0` com `movd`.
2. **Offsets dos parâmetros**: argumentos empilhados em ordem de declaração
  apareciam no frame na ordem oposta. Os offsets agora são atribuídos de trás
  para frente, alinhados ao layout real da pilha; isso evita, por exemplo,
  tratar um valor inteiro como o endereço de um parâmetro `VAR`.
3. **Variáveis locais**: blocos agora reservam espaço de frame para seus
  locais antes de qualquer chamada. Isso evita que pushes de argumentos e
  ligações estáticas sobrescrevam dados que estavam sendo armazenados na
  red zone.

**Arquivos alterados:** `parser.c`, `symtab.c`, `include/symtab.h`, `README.md`.

### 2026-12-09 — Três bugs estruturais de geração de código, encontrados rodando `run-tests.sh` de verdade

O usuário rodou `run-tests.sh` numa máquina com toolchain C de verdade (algo
que eu não tinha neste ambiente) e trouxe a saída real. Isso expôs três bugs
de geração de código que a leitura manual não conseguia pegar — só apareciam
na hora de montar/ligar/rodar:

1. **`block()`: corpo de subprograma "vazava" para quem o cerca**
   Nenhum `jmp` pulava por cima do rótulo + prólogo + epílogo de cada
   `procedure`/`function` — a execução simplesmente cai sequencialmente
   dentro deles (já que não existe desvio nenhum ali), rodando o corpo do
   subprograma como se fosse parte do código de quem o declara, toda vez que
   a execução passa por aquele ponto (e não só quando de fato chamado).
   Causava o segfault (status 139) no `05_correto_escopos.pas` (a ordem real
   de execução era: prólogo de `main` → corpo de `interna` (sem nunca ter
   sido chamada) → `ret` de volta pra quem quer que tenha chamado `main`,
   nunca chegando ao corpo verdadeiro de `main`). Corrigido emitindo
   `jmp .Lskip` antes de cada rótulo de subprograma, com `.Lskip:` logo
   depois do seu `ret` — a única forma de entrar no corpo passa a ser um
   `call` de verdade (de `emit_call()`).

2. **Descritores de parâmetro ficavam inválidos depois que o escopo do
   subprograma fechava**
   `symtab[descritor].paramfirst`/`paramlast` apontavam direto para índices
   da tabela de símbolos principal — que são truncados e **reaproveitados**
   assim que o escopo daquele subprograma fecha (`symtab_exit_scope`). Uma
   declaração posterior que reusa esses mesmos índices corrompe silenciosamente
   a descrição dos parâmetros de um subprograma já encerrado. Era exatamente
   o caso do `04_correto_subprogramas.pas`: o parâmetro `x` de `dobro` ficava
   nos índices 2..3; ao sair do escopo de `dobro`, esses índices voltavam a
   ficar livres, e `acrescenta` (declarada logo em seguida) acabava sendo
   registrada bem ali — então, ao chamar `dobro(20)` de dentro do corpo
   principal, `emit_call` lia os dados de `acrescenta` como se fossem o
   parâmetro de `dobro`, gerando um erro semântico de tipo incompatível
   totalmente espúrio.
   Corrigido com uma tabela nova e permanente, `paramdescs[]`
   (`include/symtab.h`/`symtab.c`), que nunca é truncada: `symtab_commit_params()`
   copia `type`/`byref` de cada parâmetro pra lá assim que `parmlist()`
   termina (antes do escopo correspondente poder ser reaproveitado), e
   `paramfirst`/`paramlast` passam a indexar essa tabela nova, não mais a
   `symtab[]` principal. `emit_call()` atualizado para ler de `paramdescs[]`.

3. **Geração de código do `IF` estava com três problemas ao mesmo tempo**
   - Texto placeholder (`<stmt¹.as>`, `<stmt².as>`) era literalmente escrito
     no arquivo `.s` gerado — não é sintaxe de assembly nenhuma, quebra a
     montagem na hora.
   - Os rótulos `.Lx` eram definidos **sem o dois-pontos** (`".L%d\n"` em vez
     de `".L%d:\n"`) — sintaxe inválida em GAS (sem o `:`, o montador lê
     `.Lx` como token solto, não como definição de rótulo).
   - A estrutura de desvio em si estava errada: os dois `stmt()` (then/else)
     eram chamados um atrás do outro **sem nenhum desvio entre eles**, então
     mesmo corrigindo só o `:`, os dois ramos sempre executariam
     sequencialmente, incondicionalmente — o `jz` inicial não pulava por
     cima de nada de fato.
   Reescrito o `case IF` em `stmt()` com a estrutura clássica correta:
   `jz .L1` (pula pro `else`/fim se falso) → `then` → `jmp .L2` (só se há
   `else`, pula o `else`) → `.L1:` → `else` → `.L2:`. Quebrava a montagem de
   `02_correto_controle.pas` e `03_correto_reais.pas` (ambos usam
   `if...then...else`).

**Arquivos alterados:** `parser.c`, `include/symtab.h`, `symtab.c`.

**Ainda não resolvido** (mesmo item já registrado na entrada anterior,
continua de pé): nenhum operador binário emite instrução de combinação de
verdade (`+ - * / div mod` e os relacionais só carregam o último fator em
`%eax`/`%xmm0`) — então mesmo com estes três bugs corrigidos, os valores
calculados em tempo de execução ainda não são os certos, e `while`/`repeat`
ainda não geram nenhum desvio de controle (rodam o corpo no máximo uma vez,
sem laço de verdade). Resolver isso continua pendente de uma rodada própria.

### 2026-12-08 (5) — Script de teste automatizado (`run-tests.sh`)

O usuário pediu instruções para testar o compilador numa máquina com
toolchain C de verdade (este ambiente de desenvolvimento não tem
`gcc`/`as`/`make` disponíveis). Criado `run-tests.sh` na raiz do projeto:
builda com `make`, roda `mypas` em cada `.pas` de `Bateria de testes/`, e
para os que compilam com sucesso, monta (`as`), liga (`gcc`) e executa,
reportando o status de saída de cada um numa tabela. Documentado na seção
"Montagem, ligação e execução dos exemplos" do README.

**Arquivos criados:** `run-tests.sh`.

### 2026-12-08 (4) — Verificação contra a "Bateria de testes" e correção de bugs críticos

O usuário adicionou uma pasta `Bateria de testes/` com 10 programas Pascal
(5 "correto", 5 "erro") e pediu para verificar se o compilador passava
neles. Sem compilador C disponível neste ambiente, a verificação foi feita
rastreando manualmente, instrução a instrução, o comportamento de `parser.c`
contra cada arquivo. Isso encontrou dois bugs críticos (um loop infinito, uma
recursão infinita/estouro de pilha) introduzidos nas rodadas anteriores, mais
um bug de ordenação e duas lacunas pequenas — todos corrigidos aqui. Ver a
mensagem de resposta ao usuário para o veredito detalhado de cada um dos 10
arquivos de teste.

1. **`match()`: sentinela de fim de arquivo errado (`0` em vez de `EOF`) —
   causava loop infinito**
   O laço de recuperação em modo pânico checava `lookahead != 0` para saber
   quando parar de pedir mais tokens, mas `gettoken()` (via `lexer.c`) nunca
   retorna `0` no fim do arquivo — o `getc()` de fallback retorna o `EOF`
   padrão (`-1`). Num arquivo onde um comentário `{` sem fechamento consome o
   resto do arquivo (exatamente o caso de `06_erro_comentario.pas`), o laço
   de recuperação nunca via sua condição de parada ficar verdadeira e
   chamava `gettoken()` para sempre. Corrigido para checar `lookahead !=
   EOF`.

2. **`smpexpr()`: fator ausente causava recursão infinita (estouro de
   pilha)**
   O `switch` de fatores tinha só `UINT`/`FLT`/`ID`/`default` — qualquer
   token que não fosse nenhum desses (inclusive um `(` ausente de verdade,
   tipo `2 + ;`) caía no `default`, que fazia `match('('); ...; expr(...)`
   incondicionalmente. Quando não havia `(` nenhum ali (nada a recuperar) e
   o token atual já era um ponto de sincronização (ex.: `;`), `match('(')`
   não consumia nada, e o código recursava em `expr()`/`smpexpr()` de novo,
   caindo exatamente no mesmo estado — recursão sem fim. Corrigido separando
   `case '(':` (único caso que deve de fato recursar) de um `default:` novo,
   que só reporta o erro e retorna, sem chamar `expr()`. Causado por
   `07_erro_sintaxe_recuperacao.pas` (`2 + ;`) e por `08_erro_tipos.pas`
   (`true`/`false`, não suportados antes desta rodada — ver item 4).

3. **`smpexpr()`, caso `ID`: `match(ID)` chamado depois da chamada de
   função, não antes**
   Para uma função usada dentro de uma expressão (`FUNCTYPE`), o código
   despachava para `emit_call()` **antes** de consumir o próprio nome da
   função — então `emit_call()` via o lookahead ainda em cima do nome (ex.:
   `dobro`), nunca no `(` que vem depois, e tratava a chamada como se não
   tivesse argumento nenhum (erro de aridade falso), e o `(20)` nunca era
   consumido por ninguém. Corrigido: `match(ID)` agora acontece logo após o
   `symtab_lookup`, antes do `switch` que decide o que fazer com o
   identificador. Encontrado rastreando `04_correto_subprogramas.pas`
   (`dobro(20)` usado dentro de `acrescenta(resultado, dobro(20))`).

4. **Suporte a literais `true`/`false` (ausente) e armazenamento de
   variável `BOOLEAN`**
   `smpexpr()` não tinha nenhum caso para os tokens `TRUE`/`FALSE` — caíam
   no bug do item 2. Adicionados como fatores que carregam `$1`/`$0` em
   `%eax` e sintetizam tipo `BOOL`. Também fechada a lacuna em que atribuir
   a, ou ler, uma variável `BOOLEAN` nunca emitia instrução nenhuma (o
   `switch` de carga/armazenamento só tinha casos para `INT32`/`FLT32`) —
   `BOOL` agora é tratado como `INT32` (0/1 em `%eax`) nesses dois pontos.

5. **`DIV`/`MOD` implementados**
   A entrada de changelog anterior dizia que `DIV`/`MOD`/`AND`/`OR`/`NOT`
   estavam fora de escopo (o enunciado explicitamente não exige). Só que
   `01_correto_aritmetica.pas` usa `div`/`mod` e espera compilar sem erro —
   então, para a bateria de testes do usuário fazer sentido, `DIV`/`MOD`
   foram implementados (exigem operandos inteiros, resultado inteiro, mesma
   precedência de `*`/`/`), no mesmo nível de completude dos demais
   operadores (ver limitação 6 abaixo). `AND`/`OR`/`NOT` continuam fora de
   escopo — nenhum teste da bateria os usa.

**Arquivos alterados:** `parser.c`.

#### Limitação sistêmica encontrada (pré-existente, não introduzida nesta
rodada, mas o achado mais importante da verificação)

6. **Nenhum operador binário (`+ - * / div mod` e os relacionais) emite
   instrução de combinação de verdade.** Rastreando os testes, percebi que
   `smpexpr()`/`expr()` sempre fizeram só a checagem de tipo e a carga do
   **fator mais recente** em `%eax`/`%xmm0` — nunca existiu um
   `addl`/`subl`/`imull`/`idivl`/`cmpl`+`setcc` combinando dois valores. Isso
   já vinha do material de aula original (um exemplo didático de ações
   semânticas, não um compilador funcional) e eu não tinha percebido o
   tamanho do buraco até rastrear os testes com valores concretos. Isso
   significa que mesmo os testes "corretos" que compilam sem nenhum erro
   (todos, exceto o 01 antes do item 5) **não calculam o resultado certo em
   tempo de execução** — cada operação simplesmente sobrescreve
   `%eax`/`%xmm0` com o próximo fator, descartando o anterior. Resolver isso
   de verdade exige um esquema de empilhar o operando esquerdo antes de
   avaliar o direito (ou alocar registradores) e emitir a instrução de
   combinação certa por tipo/operador — outra peça de arquitetura do
   tamanho da convenção de chamada da rodada anterior. **Não implementado
   aqui** — ver a mensagem de resposta ao usuário para a decisão de como
   proceder.

### 2026-12-08 (3) — Escopos, subprogramas e recuperação de erros (2ª parte do enunciado)

Segunda parte das exigências da versão final: tabela de símbolos com escopos
reais (seção 4), contadores de erro renomeados e recuperação de erro sem
travar (seção 5), e os ajustes de documentação/teste que isso exige (seção
6/8). Diferente da parte anterior (ajustes pontuais), esta exigiu **projetar
do zero uma convenção de chamada** (registro de ativação, ligação estática,
passagem de parâmetros, retorno de função) — documentada na seção "Convenção
de chamada adotada" acima. Investiguei os `.s` de apoio do projeto
(`math-cases.s`, `test-as.s`, `test-as-mix.s`, `teste-pas.s`) antes de
desenhar essa convenção: eles só mostram o prólogo/epílogo de uma função
isolada sem parâmetros/aninhamento, e `teste-pas.s` (saída antiga) usa um
estilo totalmente diferente do que `parser.c` já faz hoje (acumula em
`%eax`/`%xmm0`) — não havia nada pronto para reaproveitar.

1. **`include/symtab.h` / `symtab.c`: escopos de verdade, não só `lexlvl`**
   - O campo `char paddle[1024]` (reservado, nunca usado) foi substituído por
     campos concretos: `declvl` (nível léxico de declaração, usado no cálculo
     de saltos de ligação estática), `byref` (é um parâmetro por referência?)
     e `paramfirst`/`paramlast` (faixa de índices dos parâmetros de um
     `PROCTYPE`/`FUNCTYPE`).
   - Reintroduzida a truncagem de escopo ao sair de um bloco — removida numa
     rodada anterior por depender de um `upper_bound[]` que nunca tinha sido
     definido; agora volta a fazer sentido, com uma base corrigida:
     `symtab_enter_scope()`/`symtab_exit_scope()`, indexadas por `lexlvl`,
     tomam uma marca (`symtab_nextentry`) ao entrar num escopo e truncam a
     tabela de volta a ela ao sair. Isso resolve exatamente o aviso do
     enunciado de que "o nível léxico sozinho não identifica um escopo": como
     dois procedimentos irmãos no mesmo nível são sempre processados em
     sequência (um fecha completamente antes do outro começar), a marca
     resolve corretamente mesmo reaproveitando o mesmo índice `lexlvl` — eles
     nunca estão abertos ao mesmo tempo.
   - Nova `symtab_declare()` substitui `symtab_append()` em todo ponto de
     declaração (variável, parâmetro, nome de subprograma): verifica se o
     nome já existe **dentro do escopo atual** (`>= scope_mark[lexlvl]`) e
     diagnostica redeclaração (`sem_errors++`), mas sempre cria a entrada, pra
     nunca devolver um descritor inválido pro resto do parser usar.
   - Novas `symtab_assign_local_batch()` (locais, offset decrescente a partir
     de `-8(%rbp)`) e `symtab_assign_param_offsets()` (parâmetros, offset
     crescente a partir de `24(%rbp)`, numa passada só depois que a aridade
     total é conhecida — ver "Convenção de chamada" acima pro porquê) —
     substituem o "offset nunca atribuído" que era a principal limitação
     apontada na entrada de changelog anterior. **Essa limitação está
     resolvida.**

2. **`parser.c` (`block()`): declaração de subprograma movida pra antes do
   `lexlvl++`**
   O nome do próprio subprograma agora é declarado (`symtab_declare`) **antes**
   de entrar no seu próprio escopo — necessário pra (a) ficar visível no
   escopo que o cerca (irmãos e quem chama de fora), (b) permitir chamada
   recursiva (o nome já existe quando o corpo, que pode chamar a si mesmo, é
   parseado) e (c) fazer a checagem de redeclaração comparar contra o escopo
   certo (o que cerca o subprograma, não o escopo interno dele). Também
   passou a emitir rótulo + prólogo/epílogo (`proc_N:` ... `ret`) para cada
   subprograma aninhado — antes só `program()`/`main` tinha isso.

3. **`parser.c`: chamadas de subprograma (`emit_call`, novo, `static`)**
   `arguments()`/`exprlist()` não validavam nada contra o subprograma sendo
   chamado — foram **removidas** (e suas declarações tiradas de
   `include/parser.h`) e substituídas por uma única função `emit_call()`
   (interna a `parser.c`) que recebe o descritor do subprograma chamado e: (a)
   conta/tipa os argumentos contra `[paramfirst,paramlast)`, diagnosticando
   aridade e tipo incompatíveis; (b) para parâmetro `VAR`, exige que o
   argumento seja um identificador de variável e empilha seu **endereço**
   (`leaq`), em vez do valor; (c) empilha a ligação estática calculada; (d)
   emite o `call` e a limpeza de pilha pelo chamador. Usada tanto para
   comandos de chamada de procedimento (`stmt()`) quanto para função usada
   dentro de uma expressão (`smpexpr()`, caso `ID` com `FUNCTYPE` — antes
   tratava uma função só como leitura direta de variável, sem suportar
   `(args)` nenhum).

4. **`parser.c` (`stmt()`, atribuição): diferenciação entre variável, função
   e procedimento**
   - Atribuir a um `PROCTYPE` agora é erro ("cannot assign to procedure").
   - Atribuir a um `FUNCTYPE` só é aceito **dentro do próprio corpo** daquela
     função (convenção de retorno) — fora dele, é erro. Isso usa um novo
     array `current_func[lexlvl]`, atualizado em `block()` ao entrar no corpo
     de uma função, para saber "de qual função (se houver) o parser está
     dentro agora".
   - Usar uma `VARIABLE` sozinha como comando (sem `:=`, sem decididamente ser
     uma chamada) agora é erro ("cannot be used as a statement") — antes
     qualquer `ID` nessa posição caía em `arguments()` como se fosse sempre
     uma chamada de procedimento.
   - Atribuição a uma variável `FLT32` (`movss %%xmm0, offset`) agora
     realmente emite código — antes esse caso do `switch` só tinha `break;`,
     sem gerar nada.
   - Resolução de endereço de variável (`resolve_operand()`, novo, `static`,
     compartilhado por `stmt()` e `smpexpr()`) passou a percorrer a cadeia de
     ligação estática quando a variável é de um escopo externo ao ponto de
     uso, e a desreferenciar uma vez a mais quando é um parâmetro `VAR`.

5. **`parser.c` (`match()`): recuperação de erro sintático, sem `exit()`**
   Antes, qualquer erro sintático chamava `exit(-2)` — um único erro
   interrompia a análise inteira. Agora `match()` reporta o erro
   (`syn_errors++`) e entra em modo pânico: avança tokens até achar o token
   esperado (recuperação limpa) **ou** um token de sincronização do conjunto
   `{ ';', END, UNTIL, ELSE, '.', EOF }` — suficiente pra esta gramática (sem
   `FOR`/`CASE`). Se já estiver parado num token de sincronização diferente do
   esperado, não consome nada (deixa pro nível acima da gramática, que já
   checa esses mesmos tokens, decidir) — garante término (limitado por EOF,
   nunca trava) sem precisar calcular conjuntos FOLLOW completos por
   não-terminal, e evita que um erro único vire uma cascata de diagnósticos
   repetidos sobre o mesmo ponto.

6. **Contadores de erro renomeados**: `semantic_error_counter` → `sem_errors`
   (nome provisório adaptado, como pedido), mais o novo `syn_errors`. Ambos
   contam no mínimo o que o enunciado pede: identificador não declarado,
   redeclaração no mesmo escopo, e incompatibilidade de tipos em atribuições
   e operações.

7. **`main.c`: saída em arquivo temporário, código de saída correto**
   `objfile` agora é `tmpfile()` durante toda a compilação. Ao final, se
   `syn_errors + sem_errors > 0`: imprime o resumo em `stderr`, descarta o
   temporário e retorna falha **sem nunca abrir/tocar** o arquivo de saída
   real (preserva um arquivo preexistente nesse caminho). Só copia o
   conteúdo do temporário pro arquivo de saída real quando a compilação
   termina sem nenhum erro.

**Arquivos alterados:** `include/symtab.h`, `symtab.c`, `include/parser.h`,
`parser.c`, `include/main.h`, `main.c`.

**Observação:** sem compilador C disponível neste ambiente (mesma limitação
das rodadas anteriores) — validado só por leitura manual de cada símbolo
novo contra sua definição, e por rastrear à mão o cálculo de saltos de
ligação estática em alguns cenários (chamada direta, recursiva e entre
irmãos) pra conferir a fórmula `hops = nivel_atual - declvl`. **Preciso que
você rode `make` e o fluxo de montagem/ligação de `test-pas.pas` e
`test-pas-procedures.pas` localmente para confirmar.**

#### Limitações conhecidas, deliberadamente fora do escopo desta parte

- Sem `subq` de reserva de pilha para locais (ver "Convenção de chamada"
  acima) — não escala para subprogramas com muitas variáveis locais.
- Push de argumento por valor usa sempre um slot de 8 bytes (`pushq %rax` ou
  duas instruções para `%xmm0`); não há empacotamento menor.
- A constante de ponto flutuante continua com sintaxe inválida (`movss
  $imm, %xmm0`) — limitação já registrada na entrada anterior, ainda não
  corrigida (depende de uma seção `.rodata`/constant pool, fora do escopo
  desta parte também).
- Sinal unário (`-x`) continua sem emitir negação (idem, já registrada).
- Funções que terminam sem nunca atribuir ao próprio nome retornam lixo em
  `%eax`/`%xmm0` — não há checagem de "toda função atribui seu retorno em
  todo caminho".
- Falta a seção de integrantes do grupo no README (pedida na seção 6 do
  enunciado) — **preciso que você me informe os nomes completos** para eu
  adicionar.

### 2026-12-08 (2) — CLI/E-S da versão final e regras de tipos (1ª parte do enunciado)

Primeira parte das exigências da versão final repassadas pelo usuário: formato
de entrada/saída do `mypas` e regras de tipo do subconjunto obrigatório da
linguagem (`INTEGER`/`REAL` → `INT32`/`FLT32`, promoção numérica, divisão
sempre real, atribuição real→inteiro proibida, condições exigindo resultado
lógico). Mudanças:

1. **`main.c`: CLI reescrita conforme o enunciado**
   - Interface agora é `mypas arquivo_entrada [arquivo_saida]`. Sem
     `argv[1]`: mensagem de uso em `stderr` e saída com status de falha (antes
     caía silenciosamente para ler de `stdin`).
   - `argv[2]` (opcional) define o arquivo de saída; na omissão usa `a.out`
     (antes a saída ia sempre para `stdout`).
   - Removido o uso de `stdin`/`stdout`: entrada e saída agora são sempre
     arquivos reais abertos explicitamente.
   - Falha ao abrir o arquivo de entrada, ao criar o arquivo de saída, ou ao
     gravá-lo (checada no `fclose` final) agora é diagnosticada em `stderr` e
     encerra o programa com status de falha (antes, falha ao abrir a entrada
     só imprimia uma mensagem e **continuava a execução** com o ponteiro de
     arquivo nulo, o que acabaria em acesso inválido).

2. **`parser.c` (`type()`): corrigida a correspondência
   palavra-reservada → código interno**
   `type()` retornava o próprio token da palavra reservada (`INTEGER`, `REAL`,
   `DOUBLE`, `BOOLEAN` — constantes de `include/keywords.h`) em vez do código
   interno de tipo (`INT32`, `FLT32`, `FLT64`, `BOOL` — constantes de
   `include/tokens.h`). Isso era armazenado direto em `symtab[i].type`, então
   nenhuma comparação posterior contra `INT32`/`FLT32`/etc. jamais seria
   verdadeira. Agora `INTEGER→INT32`, `REAL→FLT32`, `DOUBLE→FLT64`,
   `BOOLEAN→BOOL`.

3. **`parser.c` (`iscompat()`): reescrita com as regras de promoção
   exigidas**
   Antes, `iscompat` não fazia promoção nenhuma (só devolvia `newtype` sem
   checar `acctype` de verdade) e permitia misturar `BOOL` com tipo numérico
   sem erro. Agora: `VOID` é elemento neutro; `BOOL` só é compatível com
   `BOOL`; entre tipos numéricos, presença de `FLT32`/`FLT64` promove o
   resultado para real (nunca o contrário), seguindo a regra do enunciado
   ("havendo operando real, promovam o inteiro e produzam real").

4. **`parser.c` (`is_op_compat()`): restrita ao subconjunto exigido**
   A versão antiga tinha `switch` sem `break` (caía de `VOID` para `BOOL` para
   `INT32`... incondicionalmente) e cobria `NOT`/`AND`/`OR`/`DIV`/`MOD`, que o
   enunciado explicitamente não exige. Reescrita para validar apenas
   `+ - * /` sobre os quatro tipos numéricos (`INT32`, `INT64`, `FLT32`,
   `FLT64`), que é o que o subconjunto obrigatório precisa.

5. **`parser.c` (`smpexpr()`): passou a sintetizar o tipo real da
   expressão, em vez de só o tipo do último fator**
   Cada fator (constante inteira, constante real, identificador,
   subexpressão entre parênteses) agora combina seu tipo com o acumulado via
   `iscompat`, em vez de simplesmente sobrescrevê-lo — então `a + b` com `a`
   real e `b` inteiro agora sintetiza real corretamente (antes, o tipo final
   era só o do último fator lido, perdendo a promoção). Antes de consumir `*`,
   `/`, `+` ou `-`, valida com `is_op_compat()` se o operador é aplicável ao
   tipo acumulado. **Divisão (`/`) força o resultado para `FLT32`
   imediatamente após validar o operador**, mesmo entre dois inteiros,
   conforme exigido ("a divisão `/` é divisão real, inclusive com operandos
   inteiros"). Identificadores do tipo `FLT32` agora também emitem a carga
   (`movss`) — antes só variáveis `INT32` geravam código ao serem lidas numa
   expressão.

6. **`parser.c` (`expr()`): comparação relacional corrigida**
   Antes, ao encontrar um operador relacional, a função comparava o tipo do
   operando direito contra o literal `BOOL` (`iscompat(righttype, BOOL)`), o
   que praticamente nunca era verdadeiro (o operando direito de uma
   comparação numérica nunca é `BOOL`) — ou seja, toda comparação seria
   reportada como erro de tipo. Agora: os dois operandos são combinados entre
   si via `iscompat` (precisam ser numericamente compatíveis um com o outro),
   e o resultado da comparação é sempre `BOOL` quando os operandos são
   compatíveis, conforme "comparações entre valores numéricos compatíveis
   produzem resultado lógico".

7. **`parser.c` (`stmt()`, atribuição): dois bugs corrigidos e checagem
   assimétrica de atribuição adicionada**
   - `symtab_lookup(name)` era chamado com `name` **ainda não inicializado**
     (o `strcpy(name, ...)` só acontecia depois, e com os dados errados — a
     partir do próprio símbolo já encontrado, não do texto lido). Toda
     atribuição estava, na prática, procurando a variável errada. Corrigido
     para copiar `lexeme` em `name` **antes** de consultar a tabela de
     símbolos (mesmo padrão já usado em `smpexpr`).
   - O `movl`/`movq` de atribuição estava com os operandos trocados
     (`movl offset, %eax` — carrega o valor antigo da variável para `%eax`,
     descartando o resultado calculado da expressão — em vez de
     `movl %eax, offset`, que grava o resultado na variável). Corrigida a
     direção.
   - Adicionada a checagem exigida pelo enunciado: atribuir um valor `FLT32`
     a uma variável `INT32`/`INT64` agora é diagnosticado como erro (sem
     truncamento implícito); o inverso (inteiro para variável real) continua
     permitido, via a promoção já feita por `iscompat`.
   - Geração de código da atribuição agora só roda se a variável foi
     encontrada na tabela de símbolos (`descriptor > -1`), evitando acessar
     `symtab[-1]` quando o identificador não foi declarado.

8. **`parser.c` (`program()`): esqueleto mínimo de assembly**
   Nenhum lugar do código emitia `.text`/rótulo de entrada/prólogo/epílogo —
   o arquivo gerado era só uma sequência de instruções soltas, que não monta
   como programa executável. Adicionado em volta da parte imperativa:
   `.text`, `.globl main`, rótulo `main:`, prólogo (`push %rbp`/
   `mov %rsp,%rbp`) e epílogo (restaura a pilha e retorna `0`). Isso é o
   mínimo para que a saída monte e ligue como um executável real (ver
   limitação sobre armazenamento de variáveis abaixo).

**Arquivos alterados:** `main.c`, `parser.c`.

#### Limitações conhecidas, deliberadamente fora do escopo desta parte

- **Offsets de variáveis nunca são atribuídos.** `symtab[i].offset` (onde o
  código gerado busca o endereço de memória de cada variável) nunca é escrito
  em lugar nenhum do projeto — por isso o `movl`/`movq`/`movss` de qualquer
  variável vai referenciar uma string vazia. Isso depende de um esquema de
  pilha/offsets que o enunciado ainda não especificou; não foi inventado por
  conta própria para não fugir da estrutura atual sem direção clara.
- **Constante de ponto flutuante usa sintaxe inválida.** `movss $%d, %%xmm0`
  não é uma forma válida em x86 (SSE não aceita imediato direto em registrador
  XMM); normalmente exige carregar de uma constante na memória (seção
  `.rodata`). Não implementado nesta parte.
- **Sinal unário (`-x`) não gera negação.** O sinal é consumido pelo parser
  mas nenhuma instrução de negação é emitida; o tipo da expressão continua
  correto (sinal não muda o tipo), só a geração de código do valor em si fica
  pendente.
- **Procedimentos/funções aninhados não têm rótulo/prólogo próprios** — só o
  `program()` externo ganhou o esqueleto desta vez; `test-pas-procedures.pas`
  ainda não gera código executável coerente para as chamadas de
  `proc_test_A`/`proc_test_B`.
- `DIV`, `MOD`, `AND`, `OR`, `NOT` continuam não implementados — o próprio
  enunciado diz que não são exigidos.
- A observação anterior do changelog de que `is_op_compat()` "ainda não é
  chamada de lugar nenhum" não vale mais: agora é chamada por `smpexpr()`
  antes de cada `*`, `/`, `+` ou `-`.

### 2026-12-08 — Correção de inconsistências que impediam a compilação/link

Diagnóstico: o projeto tinha dois arquivos `parser.h` (um na raiz, outro em
`include/`), divergentes entre si. O `Makefile` compila com `-I./include` e os
`.c` usam `#include <parser.h>` (colchetes), então **apenas `include/parser.h`
é realmente usado pelo build** — o da raiz era um resquício de uma versão
anterior, nunca incluído por ninguém. Só que `parser.c` tinha sido escrito
contra símbolos que só existiam nessa versão antiga (a da raiz), e vários nem
tinham definição em nenhum `.c`. Resultado: o build falhava.

Mudanças feitas para resolver isso:

1. **Removido `parser.h` da raiz do projeto (duplicata órfã).**
   Mantido apenas `include/parser.h`, que foi atualizado para conter tudo que
   `parser.c` realmente precisa.

2. **`include/parser.h`: declarações corrigidas/adicionadas**
   - `idlist()` agora é declarado como `int idlist(void)` (antes estava `void`,
     mas a função em `parser.c` sempre retornou `int` e seu retorno é usado
     pelos chamadores — conflito de tipos).
   - Adicionadas as declarações de `arguments()`, `exprlist()`,
     `is_op_compat()`, `iscompat()`, `isrelop()` — usadas por `parser.c` mas
     não declaradas em nenhum header, o que fazia o compilador assumir
     declaração implícita.
   - Removidas declarações mortas que nunca tiveram definição nem uso em
     lugar nenhum: `ifstmt()`, `whlstmt()`, `repstmt()`, `loopcount`,
     `upper_bound[]`, `MAXLEXLVL`.

3. **`parser.c`: variáveis globais inexistentes trocadas pelas reais**
   - `linenumber` → `line` (o contador de linha real é definido em `lexer.c`
     como `int line`; `linenumber` nunca existiu em nenhum `.c`, só era
     declarado `extern` no `parser.h` antigo).
   - `source` (usado dentro de `match()`) → `targetfile` (o ponteiro de
     arquivo de entrada real é definido em `main.c` como `targetfile`;
     `source` nunca existiu como variável global).

4. **`include/lexer.h`: adicionado `#define MAXIDLEN MAXSTRLEN`**
   `parser.c` usava `MAXIDLEN` (tamanho máximo de buffer para identificadores)
   sem que a macro existisse em lugar nenhum. Como os identificadores já são
   limitados por `MAXSTRLEN` (tamanho do buffer de `lexeme`), `MAXIDLEN` foi
   definido como sinônimo dele, em vez de criar um novo valor arbitrário.

5. **`include/symtab.h`: novo `enum _objtype_` com `VARIABLE`, `FUNCTYPE`,
   `PROCTYPE`**
   `parser.c` já usava esses três nomes (`VARIABLE`, `PROCTYPE`, `FUNCTYPE`)
   para marcar o tipo de entrada na tabela de símbolos (variável / função /
   procedimento), mas eles não existiam em nenhum enum do projeto. Foram
   definidos com os mesmos valores (0, 1, 2) que já estavam documentados em
   comentário na struct `SYMTAB` (`variable -> 0, function -> 1, procedure ->
   2`). Em `parser.c` (`smpexpr`), os números mágicos `case 0:` / `case 1:`
   que faziam a mesma verificação foram trocados pelos nomes `case VARIABLE:`
   / `case FUNCTYPE:` para ficar consistente com o resto do código.

6. **`symtab.c` / `include/symtab.h`: `symtab_batch_attrib` renomeada e
   corrigida para `symtab_update_symbols_type_batch`**
   `parser.c` chamava `symtab_update_symbols_type_batch(i1, i2, tipo,
   objtype)` (4 argumentos: faixa de índices, tipo e categoria do objeto) em
   dois pontos (`block()` e `parmlist()`), mas essa função não existia — só
   existia `symtab_batch_attrib(int type)`, com uma assinatura diferente (1
   argumento) e que dependia de um array global `upper_bound[]` que nunca foi
   definido em lugar nenhum (teria dado erro de *link*: "undefined
   reference"). A função foi reescrita para bater com a assinatura que
   `parser.c` já usa: recebe a faixa `[first, last)` de entradas da tabela de
   símbolos e aplica `type`/`objtype` a cada uma.

7. **`symtab.c` / `include/symtab.h`: removida `symtab_release()`**
   Dependia do mesmo `upper_bound[]` nunca definido, e não era chamada em
   nenhum lugar do projeto. Removida junto com o array e a constante
   `MAXLEXLVL` que só existiam para ela.

8. **`parser.c`: `smpexpr()` agora sempre tem `return`**
   A função é declarada retornando `int` (o tipo sintetizado da expressão),
   mas não tinha nenhum `return` — o fluxo podia chegar ao fim da função sem
   devolver valor (comportamento indefinido). Agora cada caso do `switch`
   (constante inteira, constante real, identificador, subexpressão entre
   parênteses) atribui o tipo correspondente a `newtype`, e a função retorna
   `newtype` ao final.

**Arquivos alterados:** `include/parser.h`, `include/symtab.h`,
`include/lexer.h`, `parser.c`, `symtab.c`. **Arquivo removido:** `parser.h`
(raiz).

**Observação:** não havia um compilador C disponível neste ambiente para
validar o build com `make` depois da correção; a análise foi feita lendo e
conferindo manualmente cada símbolo usado em `parser.c` contra sua definição
real nos `.c`/`.h`. Recomenda-se rodar `make` assim que possível para
confirmar.

#### Problemas conhecidos, não corrigidos nesta rodada (fora do escopo desta
correção, pois não impedem a compilação)

- `stmt()`, caso `WHILE` (`parser.c`): falta `break` após a chamada recursiva
  de `stmt()`; o fluxo cai no `default:` (vazio), então não quebra nada hoje,
  mas é frágil caso o `default` ganhe conteúdo no futuro.
- `isFIRST()` (`parser.c`): função definida mas nunca chamada em lugar
  nenhum (código morto).
- `is_op_compat()` (`parser.c`): função definida e agora devidamente
  declarada no header, mas ainda não é chamada de lugar nenhum — parece ser
  parte de uma verificação de compatibilidade de operadores ainda não
  integrada ao fluxo de `expr`/`smpexpr`.
