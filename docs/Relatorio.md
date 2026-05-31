# Relatório Técnico — Park Out

**Unidade curricular:** Paradigmas de Programação
**Projeto:** Cross-Platform Qt Game — *Park Out*
**Repositório:** `ppLab`
**Tecnologias:** C++17, Qt 6 (Qt Quick / QML), CMake

**Equipa (grupo de 3 — inclui módulo extra de resolução/otimização automática):**

| Estudante | Número |
|-----------|--------|
| Diogo Forte | 30014529 |
| Martim Mello | 30015349 |
| Gustavo Caetano | 30015026 |

---

## 1. Introdução

*Park Out* é um jogo de puzzle inspirado nos jogos de "desencravar"
(*unblock / traffic jam*) combinados com uma mecânica de embarque por cor.
Autocarros de várias cores e capacidades estão estacionados num parque em
grelha, cada um com uma **direção fixa**. O jogador toca num autocarro: se o
corredor à sua frente estiver livre, o autocarro sai do tabuleiro para uma
**plataforma de embarque**, onde os passageiros da mesma cor embarcam. Quando o
autocarro enche, parte e liberta a plataforma. O nível é resolvido quando todos
os autocarros saem e todos os passageiros embarcam, no menor número de
movimentos e tempo possível.

O projeto cumpre os requisitos obrigatórios: motor de jogo e regras, sistema de
níveis (JSON **e** geração procedural com *seed*), persistência local, execução
**multi-plataforma** (Desktop + Mobile) e os três paradigmas exigidos — **POO**,
**estilo funcional** e **concorrência/assíncrono**. Por ser um grupo de três
elementos, inclui ainda o **módulo extra** de resolução automática: solver
BFS/A\*, **dicas**, **resolução automática completa** (autopilot), **deteção de
níveis sem solução** e comparação de estratégias com discussão de complexidade.

## 2. Arquitetura

A aplicação está organizada em três camadas com dependências unidirecionais
(`qml → app → core`), o que garante separação clara entre lógica e interface.

```
┌─────────────────────────────┐
│            qml/             │  Apresentação (Qt Quick): tabuleiro, autocarros,
│  Main, GamePage, BoardView, │  plataformas, fila, seleção de níveis, HUD,
│  BusItem, OptionsToggles... │  animações e input (rato/teclado + toque).
└──────────────┬──────────────┘
               │ context properties + sinais/slots
┌──────────────▼──────────────┐
│            app/             │  Camada de serviços Qt (sem UI):
│  GameController, BusModel,   │  orquestra o estado, undo, relógio, solver
│  LevelManager, Persistence   │  assíncrono, persistência e modelos para QML.
└──────────────┬──────────────┘
               │ chamadas a funções puras
┌──────────────▼──────────────┐
│            core/            │  Domínio puro C++17 (sem Qt): modelo, regras
│  Bus, GameState, Level,     │  (funções puras), solver e gerador procedural.
│  rules::*, Solver, ...      │  100% testável isoladamente.
└─────────────────────────────┘
```

Esta separação é também física no `CMakeLists.txt`:

- `parkout_core` — biblioteca estática **sem dependências Qt** (apenas STL);
- `parkout_app` — biblioteca estática que liga `Qt6::Core` e `Qt6::Concurrent`;
- `appParkOut` — executável QML que liga `Qt6::Quick/Qml/Gui`;
- `tests/` — quatro executáveis de teste reutilizando `parkout_core`/`parkout_app`.

A vantagem prática é que o núcleo e a lógica são compilados e testados sem
arrancar qualquer interface gráfica, o que torna os testes rápidos e
determinísticos.

### 2.1 Modelo de domínio (POO)

| Classe / struct | Responsabilidade |
|-----------------|------------------|
| `core::Bus` | Peça do tabuleiro: cor, capacidade, direção fixa, posição; geometria derivada (comprimento, células ocupadas). |
| `core::GameState` | Fotografia **imutável** de uma sessão: autocarros, fila de passageiros, plataformas e nº de movimentos. |
| `core::Level` | Descrição de um nível e respetiva validação estrutural; produz o `GameState` inicial. |
| `core::Solver` | Resolução automática (BFS/A\*), dicas e deteção de insolubilidade. |
| `core::LevelGenerator` | Geração procedural de níveis resolúveis a partir de uma *seed*. |
| `app::GameController` | Controlador entre QML e o núcleo: aplica jogadas, gere undo, relógio, pontuação, solver assíncrono e o modo autopilot. |
| `app::BusModel` | `QAbstractListModel` que expõe os autocarros ao QML. |
| `app::LevelManager` | Carrega/valida os níveis JSON (de forma assíncrona) e fornece o catálogo. |
| `app::Persistence` | Lê/escreve o progresso (JSON) no armazenamento local. |

O encapsulamento é respeitado: os campos de estado são privados nas classes
`QObject` e expostos por `Q_PROPERTY`/`Q_INVOKABLE`; o `GameController` é o único
ponto que coordena as transições, evitando que a UI manipule o estado
diretamente.

## 3. Motor de jogo e regras

As regras vivem em `core/Rules.{h,cpp}`. As funções centrais são:

- `pathClear(state, bus)` — verifica se todas as células entre a frente do
  autocarro e a borda do tabuleiro (na sua direção) estão livres;
- `canExit(state, busId)` — `pathClear` **e** existência de plataforma livre;
- `applyMove(state, busId)` — devolve um **novo** `GameState` com o autocarro
  removido, colocado numa plataforma e com o embarque já resolvido (ou
  `std::nullopt` se a jogada for ilegal);
- `resolveBoarding(state)` — itera até estabilizar: autocarros cheios partem
  (libertando a plataforma) e o passageiro da frente embarca num autocarro
  compatível;
- `status(state)` — `Playing` / `Won` / `Stuck`.

### 3.1 Estados e condições de vitória/derrota

- **Vitória** (`isWon`): não há autocarros no tabuleiro, a fila está vazia e
  todas as plataformas estão livres.
- **Bloqueio** (`isStuck`): com autocarros ainda em jogo, ou não há nenhuma
  plataforma livre, ou nenhum autocarro consegue sair (encravamento). Nesse caso
  o jogador pode usar **Undo** ou **Restart**.

Como cada jogada válida remove exatamente um autocarro, o número mínimo de
movimentos (o *par*) é igual ao número de autocarros — o desafio é a *ordem*
correta que evita encravar plataformas e respeita as cores. As capacidades
suportadas são **4, 6, 8 e 12** passageiros, e o comprimento visual do autocarro
é proporcional à capacidade (`comprimento = capacidade / 2` células).

## 4. Paradigma funcional

O módulo `core::rules` é escrito em **estilo funcional**: todas as funções são
**puras** (sem efeitos colaterais, sem mutação dos argumentos) e
**referencialmente transparentes**. A decisão de design mais importante é que
`applyMove` **não altera** o estado recebido — devolve um `GameState` novo:

```cpp
std::optional<GameState> applyMove(const GameState &state, int busId);
```

Consequências diretas desta imutabilidade:

1. **Undo trivial e seguro** — o `GameController` mantém uma pilha
   (`std::vector<GameState>`) de estados anteriores; desfazer é apenas repor o
   topo. Não há risco de estados parcialmente modificados.
2. **Solver seguro** — a pesquisa explora milhares de estados derivados sem
   nunca corromper o estado de jogo, porque cada expansão produz cópias
   independentes.
3. **Testabilidade** — funções puras testam-se com simples `QCOMPARE` sobre o
   valor devolvido (ver `tests/tst_rules.cpp`).

`resolveBoarding` recebe o estado **por valor** e devolve a versão estabilizada,
reforçando o padrão "transformar e devolver" em vez de "mutar". A pontuação
(`computeScore`) é igualmente uma função pura de `(movimentos, tempo, par)`.

## 5. Concorrência / Assíncrono

A interface nunca pode bloquear. Três funcionalidades correm fora da *thread* de
UI através de **`QtConcurrent`** e **`QFutureWatcher`** (sinais/slots):

1. **Carregamento de níveis** (`LevelManager::loadAsync`): ler, parsear e
   validar os ficheiros JSON é feito num `QtConcurrent::run`; quando termina, o
   `QFutureWatcher::finished` (na *thread* de UI) atualiza o modelo e emite
   `levelsChanged`. O ecrã de seleção mostra um `BusyIndicator` enquanto carrega.

2. **Solver / dicas / resolução automática** (`GameController`): a pesquisa
   BFS/A\* pode expandir milhares de estados; corre num `QtConcurrent::run` com
   uma *flag* de cancelamento `std::atomic_bool`. O resultado regressa via
   `QFutureWatcher`, atualizando o destaque da dica, o painel de análise ou a
   reprodução automática — tudo sem congelar o jogo.

3. **Geração procedural** (`GameController::generateLevel`): a geração de um
   nível por *seed* inclui uma fase de verificação com o próprio solver (ver
   secção 8.2), que também corre num `QtConcurrent::run`; o nível só é carregado
   quando estiver pronto e validado.

Além disso, as **animações temporizadas** (saída do autocarro, ritmo do
autopilot) usam `QTimer`, que é também assíncrono em relação ao código de jogo.

**Justificação da opção.** Escolhemos `QtConcurrent::run` + `QFutureWatcher` em
vez de `QThread` manual porque:

- a tarefa é "calcula e devolve um resultado" (sem necessidade de um *event
  loop* próprio nem de comunicação contínua);
- evita a gestão manual de criação/destruição de *threads* e de `moveToThread`;
- a entrega do resultado é automaticamente *marshalled* para a *thread* de UI
  pelo `QFutureWatcher`, eliminando *data races* na atualização dos modelos.

O núcleo do solver e do gerador é puro (sem Qt), por isso é seguro executá-lo
noutra *thread*; a única partilha é a *flag* atómica de cancelamento.

## 6. Sistema de níveis e persistência

### 6.1 Níveis manuais (JSON)

Os níveis são ficheiros JSON em `levels/`, embutidos via *Qt Resource System*
(`:/levels`). Exemplo (excerto):

```json
{
  "id": "level-02", "name": "Cross Traffic",
  "rows": 6, "cols": 6, "platforms": 4,
  "buses": [ { "id": 1, "color": "red", "capacity": 4,
               "direction": "right", "row": 0, "col": 0 } ],
  "queue": ["red", "red", "blue", "blue"]
}
```

São fornecidos **5 níveis** (acima do mínimo de 3), de dificuldade crescente
(6×6 → 10×10, 4 a 8 plataformas, até 6 cores). O `LevelManager::parseLevel`
valida cada nível (limites do tabuleiro, sobreposições, paridade de capacidades,
e **equilíbrio passageiros↔lugares**) antes de o disponibilizar.

Para garantir que **todos** os níveis publicados são válidos e resolúveis,
desenvolvemos uma ferramenta em Python (`tools/level_verifier.py`) que
**reimplementa fielmente as mesmas regras** e resolve cada nível por BFS. O
`tools/design_levels.py` só escreve o JSON quando o nível passa na validação e
tem solução — esta abordagem apanhou, durante o desenvolvimento, vários defeitos
reais (autocarros frente-a-frente na mesma coluna, ciclos de bloqueio, e pressão
excessiva sobre as plataformas).

### 6.2 Níveis procedurais (seed)

Além do catálogo JSON, o ecrã de seleção permite **gerar níveis infinitos** a
partir de uma *seed* (número ou texto; *seed* igual ⇒ nível igual) ou de forma
aleatória. A geração é determinística (`std::mt19937`) e usa a estratégia
*generate-and-verify* descrita na secção 8.2, pelo que cada nível gerado é
**garantidamente resolúvel**. A opção (b) do enunciado ("gerados proceduralmente
com seed") fica assim cumprida em complemento aos níveis manuais.

### 6.3 Persistência

`Persistence` guarda o progresso num `progress.json` em
`QStandardPaths::AppDataLocation` (funciona em desktop e mobile). Por nível,
regista conclusão, melhor número de movimentos, melhor tempo e melhor pontuação,
mantendo sempre o melhor resultado. O ecrã de seleção mostra estes dados e
permite repor o progresso.

## 7. Interface e UX (Desktop + Mobile)

A UI em Qt Quick é **adaptativa**: `GamePage` deteta a orientação
(`width > height`) e usa um `Loader` para alternar entre dois *layouts*:

- **Desktop / paisagem** — tabuleiro à esquerda e painel lateral (fila,
  plataformas, análise, opções, controlos) à direita;
- **Mobile / retrato** — fila e plataformas no topo, tabuleiro ao centro,
  opções e controlos no rodapé.

O input usa `TapHandler`, funcionando de forma idêntica com **rato** e **toque**.
O tabuleiro escala mantendo células quadradas, e o tamanho dos autocarros
reflete a capacidade. Há animações coerentes: o autocarro **desliza para fora**
na sua direção ao sair, autocarros bloqueados **abanam**, a dica **pulsa**, e há
transições nas plataformas e na fila. As cores e métricas centralizam-se no
*singleton* `Theme.qml`.

### 7.1 Autopilot (toggles)

Dois interruptores no ecrã de jogo controlam um modo automático: **Auto-solve**
(o solver resolve cada nível carregado, reproduzindo as jogadas passo a passo) e
**Auto-advance** (avança para o nível seguinte pouco depois de cada vitória).
Ativando os dois, o jogo percorre o catálogo sozinho — útil para demonstração e
para validar visualmente que o solver produz soluções corretas.

## 8. Módulo extra — Resolução automática e geração

### 8.1 Solver: estratégias e funcionalidades

`core::Solver` implementa duas estratégias sobre o espaço de estados:

- **BFS** — explora por número crescente de movimentos; completo e ótimo em
  número de jogadas.
- **A\*** — usa a heurística *número de autocarros ainda no tabuleiro*, que é
  **admissível e consistente** (é necessária pelo menos uma jogada por
  autocarro). Logo, o A\* também devolve uma solução ótima, expandindo
  tipicamente menos nós.

Funcionalidades expostas na UI (todas assíncronas):

- **Dica** (`requestHint` → `Solver::hint`): destaca a primeira jogada de uma
  solução ótima.
- **Resolução automática** (`autoSolve`): calcula a sequência **completa** de
  jogadas por A\* e reproduz o nível passo a passo (com botão *Stop*). É o
  requisito "encontrar a sequência de movimentos" em ação.
- **Deteção de níveis sem solução**: se a pesquisa esgota o espaço sem atingir o
  objetivo, a dica/resolução emite `noSolution()` e a UI mostra um aviso; o
  painel *Analyze* indica explicitamente "No solution from this position".

O painel *Analyze* executa **ambas** as estratégias sobre o mesmo estado e
mostra solubilidade, comprimento da solução e nós expandidos por cada uma, mais
um veredito de qual expandiu menos nós. Como cada jogada remove um autocarro, o
comprimento da solução é igual para BFS e A\*; a diferença observável está no
**esforço de pesquisa** (nós expandidos), em que o A\* beneficia da heurística.

### 8.2 Gerador procedural (generate-and-verify)

`core::LevelGenerator` produz níveis a partir de uma *seed*: coloca autocarros
aleatórios (sem sobreposição), atribui cores e constrói uma fila equilibrada, e
só **aceita** a configuração se o `core::Solver` a conseguir resolver. Reutiliza
assim exatamente as regras que o jogador tem de cumprir, garantindo que todo o
nível gerado é resolúvel. Se uma *seed* falhar, tenta *seeds* vizinhas
(`generateResilient`), pelo que na prática há sempre um nível.

### 8.3 Complexidade e comparação

Seja *b* o fator de ramificação (autocarros que podem sair) e *d* a profundidade
(≈ nº de autocarros). No pior caso a pesquisa é *O(b^d)* em tempo e espaço. Duas
medidas reduzem drasticamente o custo efetivo:

- **Deduplicação de estados** via chave canónica de `GameState` (autocarros
  ordenados por id), num `unordered_set` — evita reexpandir estados equivalentes;
- **Heurística do A\***, que concentra a pesquisa nos ramos promissores.

Empiricamente (painel *Analyze*), em níveis pequenos BFS e A\* expandem números
de nós semelhantes; à medida que o nível cresce (ex.: `level-05`, que a
ferramenta Python resolve expandindo ~11 000 estados em BFS), o A\* tende a
expandir menos nós para a mesma solução ótima. A chave de estado é construída
diretamente numa `std::string` (sem `ostringstream`), por ser a alocação mais
frequente da pesquisa.

## 9. Testes e qualidade

Os testes usam **Qt Test** (`tests/`) e estão registados no CTest:

- `tst_rules` — geometria dos autocarros, deteção de caminho livre/bloqueio,
  `applyMove` + embarque + vitória, deteção de encravamento, monotonia da
  pontuação e validação de níveis.
- `tst_solver` — solução por ordem correta, deteção de insolubilidade,
  concordância BFS/A\*, dica, e que a **sequência completa** devolvida realmente
  ganha o nível.
- `tst_generator` — níveis gerados são válidos e resolúveis, deterministas por
  *seed*, e *seeds* diferentes produzem níveis diferentes.
- `tst_app` — *round-trip* de persistência, manutenção do melhor resultado e
  *parsing*/validação de níveis a partir de JSON.

Resultado atual: **4/4 suites a passar** (`ctest --output-on-failure`). A
ferramenta Python adicional valida ainda o conteúdo dos níveis de forma
independente do binário.

## 10. Execução multi-plataforma — evidências

A aplicação foi compilada e executada em **1 Desktop + 1 Mobile**, conforme
exigido. Anexar os prints reais em `docs/img/`.

### 10.1 Desktop

| Campo | Valor |
|-------|-------|
| Sistema operativo | Windows 10/11 (64-bit) |
| Qt | Qt 6.11.1 |
| Kit / compilador | MinGW 64-bit (GCC 13) |
| Build | CMake + Ninja; 4/4 testes a passar |

Compilação/execução (Windows):

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.11.1/mingw_64"
cmake --build build
ctest --test-dir build --output-on-failure
./build/appParkOut.exe
```

### 10.2 Mobile

> A partir de um PC Windows, a opção exequível é **Android** (o iOS exige
> obrigatoriamente macOS + Xcode). Preencher com o ambiente realmente usado.

**Opção A — Android (emulador ou dispositivo):**

| Campo | Valor |
|-------|-------|
| Dispositivo / emulador | _ex.: Pixel 6 API 34 (emulador) ou telemóvel real_ |
| Android / API | _ex.: Android 14 (API 34)_ |
| Qt kit | _ex.: Qt 6.x android_arm64_v8a (Clang)_ |

Passos (Qt Creator): *Preferences → Devices → Android* instala JDK/SDK/NDK →
criar um AVD ou ligar o telemóvel com *USB debugging* → escolher o kit
**Android Qt 6.x Clang arm64-v8a** → *Build* → *Run*.

**Opção B — iOS (requer macOS + Xcode):**

| Campo | Valor |
|-------|-------|
| Dispositivo / simulador | _ex.: iPhone (iOS 17) ou iOS Simulator_ |
| Qt kit | _ex.: Qt 6.x for iOS_ |
| Xcode | _ex.: Xcode 15_ |

Passos (no Mac): instalar Xcode + componente **Qt for iOS** → abrir o
`CMakeLists.txt` no Qt Creator e escolher o kit *Qt for iOS* → o `CMakeLists.txt`
já define `PRODUCT_BUNDLE_IDENTIFIER` e *device family*.

### 10.3 Capturas

Prints sugeridos (Desktop em paisagem + Mobile em retrato): seleção de níveis,
geração procedural por *seed*, jogo a decorrer, overlay de vitória e painel
*Analyze*.

```
[ Inserir: docs/img/desktop_select.png, docs/img/desktop_game.png,
           docs/img/mobile_game.png, docs/img/mobile_win.png ]
```

## 11. Dificuldades e soluções

1. **Garantir níveis resolúveis.** Desenhar manualmente puzzles com bloqueios
   cruzados levava facilmente a *deadlocks*. **Solução:** ferramenta Python que
   replica as regras e resolve por BFS; só publicamos níveis que passam. A mesma
   ideia (*generate-and-verify*) foi depois aplicada ao gerador procedural em
   C++, reutilizando o solver para validar cada *seed*.
2. **Animação de saída sem partir a lógica.** Atualizar o estado de imediato
   destruiria o *delegate* antes da animação. **Solução:** o `GameController`
   marca o autocarro como "a sair", arranca um `QTimer` com a duração da
   animação e só depois aplica a transição de estado e remove a linha do modelo.
3. **Não bloquear a UI com o solver/gerador.** **Solução:** `QtConcurrent` +
   núcleo puro + *flag* atómica de cancelamento (secção 5).
4. **Layout único para desktop e mobile.** **Solução:** `Loader` que troca de
   *layout* conforme a orientação, reaproveitando os mesmos componentes (foi
   preciso envolver os `Layout` em `Item` para o `Loader` os dimensionar bem).
5. **Encadear o autopilot sem condições de corrida.** **Solução:** transições
   guiadas por sinais/`QTimer` no `GameController`, com paragem limpa em
   vitória, *undo*, *restart* ou mudança de nível.

## 12. Decisões técnicas (resumo)

- Núcleo **sem Qt** → testes rápidos, reutilização no solver, no gerador e na
  ferramenta Python.
- **Imutabilidade** do estado → Undo e solver simples e corretos.
- **QtConcurrent** em vez de `QThread` manual → menos código, sem *races*.
- **Generate-and-verify** para níveis (manuais e procedurais) → garantia de
  solubilidade usando as próprias regras do jogo.
- **JSON + Qt Resource** para níveis; **JSON em AppDataLocation** para progresso.
- **QML/Qt Quick** para uma única base de código adaptável a rato e toque.
- **Otimização do caminho quente** do solver (chave de estado em `std::string`,
  deduplicação com uma só procura no `unordered_set`).

## 13. Contribuição individual

A divisão seguiu as três grandes áreas do enunciado (POO/funcional, app+UI,
concorrência) mais o módulo extra, com revisão cruzada de código entre todos.

- **Diogo Forte (30014529)** — núcleo de domínio e regras (`core/`: `Types`,
  `Bus`, `GameState`, `Rules`, `Level`), paradigma **funcional**, testes de
  regras (`tst_rules`) e ferramentas Python de verificação/desenho de níveis.
- **Martim Mello (30015349)** — camada `app/` (`GameController`, `BusModel`,
  `LevelManager`, `Persistence`), **concorrência/assíncrono** (QtConcurrent) e
  toda a **interface QML** (UI/UX, *layouts* adaptativos, animações, autopilot).
- **Gustavo Caetano (30015026)** — **módulo extra**: `core::Solver` (BFS/A\*),
  dicas, resolução automática, deteção de insolubilidade, painel de análise e
  `core::LevelGenerator` (geração procedural), além da discussão de complexidade
  e dos testes `tst_solver`/`tst_generator`.

## 14. Instruções de build (resumo)

Ver `README.md` para detalhes. Em resumo (desktop):

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="<Qt>/6.x.y/<kit>"
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Mobile: usar Qt Creator com kit Android (NDK) ou iOS (Xcode) e correr o alvo
`appParkOut`.
