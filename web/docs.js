'use strict';
// Ant 2.1 ISA reference. Each example is a single instruction, not a full program.
const AntDocs = (() => {
  const groups=[
    ['Data and arithmetic',[
      ['mov','mov a -> d','mov food[0,0] -> r0','Copy a value. food[0,0] reads live ground energy here, even at radius 0. Read or write private memory with [address], e.g. mov r0 -> [0].'],
      ['add','add a, b -> d','add r0, 1 -> r0','Sum two values.'],
      ['sub','sub a, b -> d','sub energy, FEE_MOVE -> r0','Subtract b from a.'],
      ['mul','mul a, b -> d','mul r0, 2 -> r1','Multiply.'],
      ['div','div a, b -> d','div r0, 2 -> r1','Floating-point division; zero divisor faults.'],
      ['mod','mod a, b -> d','mod r0, 8 -> r1','Remainder; zero divisor faults.'],
      ['floor','floor a -> d','floor r0 -> r1','Round down. Use integer values for offsets and addresses.'],
      ['ceil','ceil a -> d','ceil r0 -> r1','Round up.'],
      ['abs','abs a -> d','abs r0 -> r1','Absolute value.'],
      ['sqrt','sqrt a -> d','sqrt 16 -> r0','Square root; negative input faults.'],
      ['sin','sin a -> d','sin r0 -> r1','Sine in radians.'],
      ['cos','cos a -> d','cos r0 -> r1','Cosine in radians.'],
      ['atan2','atan2 y, x -> d','atan2 r1, r0 -> r2','Angle of vector (x,y) in radians.'],
      ['clamp','clamp v, lo, hi -> d','clamp r0, -1, 1 -> r0','Bound to the interval; faults if lo > hi.'],
    ]],
    ['Control flow and randomness',[
      ['set','set d if CONDITION','set r0 if energy < 500','Writes 1 when true, 0 otherwise.'],
      ['and','and a, b -> d','and r0, r1 -> r2','1 iff both values are nonzero; both operands evaluated.'],
      ['or','or a, b -> d','or r0, r1 -> r2','1 iff either value is nonzero; both operands evaluated.'],
      ['goto','goto LABEL [if CONDITION]','goto loop if r0 == 0','Jump to a label, optionally on a true condition.'],
      ['rand','rand n -> d','rand 8 -> r0','Seeded integer in [0,n); n must be a positive integer.'],
      ['rand-dir','rand-dir -> dx, dy','rand-dir -> r0, r1','Uniform seeded adjacent offset, never (0,0); ignores terrain.'],
    ]],
    ['Perception',[
      ['argmax','argmax FIELD [where PREDICATE] [within R] -> dx, dy, value','argmax food where tags == GROUND within 1 -> r0, r1, r2','Find largest field value among matching sensed tiles. No match: (0,0,EMPTY).'],
      ['argmin','argmin FIELD [where PREDICATE] [within R] -> dx, dy, value','argmin food where tags == GROUND within 1 -> r0, r1, r2','Find smallest field value; same filtering and no-match convention.'],
      ['find','find PREDICATE [within R] -> dx, dy','find enemies within 1 -> r0, r1','Find first matching sensed tile; no match: (0,0).'],
      ['obstacle-count','obstacle-count -> d','obstacle-count -> r0','Count obstacles, including outside, excluding self.'],
      ['friend-count','friend-count -> d','friend-count -> r0','Count friends excluding self.'],
      ['enemy-count','enemy-count -> d','enemy-count -> r0','Count enemies excluding self.'],
      ['total-energy','total-energy -> d','total-energy -> r0','Sum ground energy over the sensing square, including self.'],
      ['total-marks','total-marks -> d','total-marks -> r0','Count marked tiles, including self.'],
      ['strongest-mark','strongest-mark -> dx, dy, value','strongest-mark -> r0, r1, r2','Locate the mark with longest remaining TTL, including here; returns its mark value. None: (0,0,EMPTY).'],
      ['weakest-mark','weakest-mark -> dx, dy, value','weakest-mark -> r0, r1, r2','Locate the mark with shortest remaining TTL; same outputs and no-mark convention.'],
    ]],
    ['Vectors',[
      ['dist','dist x1, y1, x2, y2 -> d','dist pos-x, pos-y, 0, 0 -> r0','Euclidean distance.'],
      ['inner','inner x1, y1, x2, y2 -> d','inner r0, r1, r2, r3 -> r4','Dot product.'],
      ['scale','scale x, y, k -> dx, dy','scale r0, r1, 2 -> r2, r3','Multiply both components by k.'],
      ['vecsum','vecsum x1, y1, x2, y2 -> dx, dy','vecSum r0, r1, 1, 0 -> r2, r3','Add vectors componentwise.'],
      ['vecsub','vecsub x1, y1, x2, y2 -> dx, dy','vecSub r0, r1, 1, 0 -> r2, r3','Subtract second vector from first.'],
      ['dirto','dirto x1, y1, x2, y2 -> dx, dy','dirTo pos-x, pos-y, 5, 5 -> r0, r1','Sign of target minus source, a one-tile step; not pathfinding.'],
      ['colinear','colinear x1, y1, x2, y2, tol -> d','colinear r0, r1, r2, r3, 0.1 -> r4','1 if absolute determinant ≤ nonnegative tolerance, otherwise 0.'],
    ]],
    ['Actions',[
      ['move','move dx, dy [-> d]','move r0, r1 -> r2','Move to an empty, unblocked adjacent tile. Optional result: 1 on actual movement, 0 on blocked, occupied, outside, self (0,0), or lost contest. No write on fault, unaffordability or removal. Destination can be a register or private memory. Default size-dependent fee: 2–20.'],
      ['harvest','harvest','harvest','Take ground energy under the ant, capped by free capacity and floor(0.30 × size). Default fee 5.'],
      ['deposit','deposit dx, dy, amount','deposit 1, 0, 50','Give nonnegative integer energy to an ant there, or to the ground if empty or here. Cap floor(0.70 × size); fee 5.'],
      ['attack','attack dx, dy','attack -1, 0','Steal up to floor(0.65 × size) from an adjacent ant, friend or foe, within free capacity; remove a comatose ant. Fee 15.'],
      ['spawn','spawn CLASS, dx, dy [-> d]','spawn worker, 1, 0 -> r0','Attempt birth on a free adjacent tile. Fee 50 even on failure; successful birth also pays construction cost. Optional output 1 on actual commit success, 0 on valid failed attempt; no write on fault, unaffordability or removed parent.'],
      ['build','build fx, fy, tx, ty','build 1, 0, 0, 1','Move nearby sand to an empty unblocked adjacent tile. Neither offset may be (0,0); size ≥ 2200 by default. Fee 30.'],
    ]],
    ['Communication',[
      ['mark','mark a, ttl','mark 42, 100','Write a value at the current tile for ttl cycles (default 1–1200). EMPTY clears; fee 1 + ceil(0.04 × TTL).'],
      ['read','read -> d [, t]','read -> r0, r1','Read current tile mark value and optionally remaining TTL; absent mark gives EMPTY, 0. Fee 1.'],
      ['send','send a','send energy','Broadcast a number other than EMPTY. Receivers must have the sender within their own radius after movement. Fee 1.'],
      ['recv','recv -> x, y, a','recv -> r0, r1, r2','Pop a FIFO message containing sender absolute position and value; empty gives (-1,-1,EMPTY). Fee 1.'],
    ]]
  ];
  const classExample=`.class scout
.size 250
.memory 4
.radius 1
.const LIMIT 100
.tune REFUEL 900 700 1100 100
.enum SEEK, RETURN
loop:
    goto refuel if energy &lt; LIMIT
    rand-dir -&gt; r1, r2
    goto loop if tags[r1,r2] != GROUND
    move r1, r2
    goto loop
refuel:
    harvest
    goto loop`;
  const intro=`<h2>Assembly language · Ant 2.1</h2>
<p>Every active ant evaluates one instruction per cycle against a start-of-cycle snapshot. Code is shared by class, but registers, private memory and instruction pointer belong to each ant. Actions compete at commit; a valid observation is not a reservation.</p>
<h3>Registers and operands</h3>
<table><tbody><tr><th>r0–r7</th><td>Eight read/write binary64 registers, initialized to zero.</td></tr><tr><th>energy</th><td>Read-only live energy at start of cycle.</td></tr><tr><th>pos-x, pos-y</th><td>Read-only absolute coordinates, x right, y down.</td></tr><tr><th>[address]</th><td>Private memory; address is an integer in [0, memory size). Use mov to transfer.</td></tr><tr><th>Literal / constant</th><td>Numeric read-only operand. Outputs must be r0–r7 or [address], and multiple outputs must be distinct.</td></tr></tbody></table>
<p>Example: <code>mov energy -&gt; r0</code> saves a sample; <code>mov r0 -&gt; energy</code> is invalid. Inputs and addresses are evaluated before writes. Conditions are one value (nonzero is true) or two values compared using ==, !=, &lt;, &lt;=, &gt;, &gt;=. No compound expressions.</p>
<h3>Class declarations</h3><pre>${classExample}</pre>
<p>One instruction per line; ; and # start comments. Labels and names are case-sensitive; registers and instruction names are not. Falling off the end wraps. .radius defaults to 0; .memory defines private cells; .tune is a colony-wide constant on a tuner grid; .enum assigns successive values from 0.</p>
<h3>Offsets and sensing</h3><p>Physical actions use integral relative offsets from −1 to 1. Sensing arrays use pairs within the class radius (0–8 by default), e.g. <code>food[r0,r1]</code>; (0,0) is here. Walls do not occlude. Arrays are read-only. Computed invalid offsets or addresses fault; nonfinite results fault.</p>
<h3>Spatial query FIELD names</h3><p>All seven case-insensitive fields below can be used bare (without indices) by argmax, argmin and as the left side of find/where predicates. The same fields can be read as arrays with two offsets.</p><table><tbody><tr><th>food</th><td>Ground energy (0 outside).</td></tr><tr><th>tags</th><td>GROUND=0, FRIEND=1, ENEMY=2, ROCK/OBSTACLE=3, OUTSIDE=4, SAND=5.</td></tr><tr><th>obstacles</th><td>0 for non-obstacles; ROCK=3, OUTSIDE=4, or SAND=5.</td></tr><tr><th>friends</th><td>1 if occupied by a friendly ant (including self); 0 otherwise.</td></tr><tr><th>enemies</th><td>1 if occupied by an enemy ant; 0 otherwise.</td></tr><tr><th>marks</th><td>Mark value (EMPTY = −2147483648 if absent).</td></tr><tr><th>ttls</th><td>Remaining mark lifetime; 0 if absent.</td></tr></tbody></table>
<p>Queries examine in-world tiles except self, using row-major tie breaks (dy, then dx). Within 0 always finds nothing; read food[0,0] for food here, even at radius 0. Outside tiles cannot match. PREDICATE is FIELD (nonzero) or FIELD comparison VALUE. Use ttls &gt; 0 or marks != EMPTY to find marks; a bare marks predicate also matches EMPTY. Example: <code>argmin ttls where ttls &gt; 0 -&gt; r0, r1, r2</code>. R defaults to the class radius, is integral and cannot exceed it. A query can return distant offsets: use dirTo before a physical action or search within 1. Summary operations use the full radius. Marks are not authenticated.</p>
<h3>Economy</h3><p>Construction = ceil(size + 0.03×memory² + 0.005×instructions² + 100×radius³) under default rules. Starting class cost must be ≤ 16,000 before spawn fee. Use CAPACITY, CAPACITY(CLASS), CONSTRUCTION_COST, CONSTRUCTION_COST(CLASS), SPAWN_COST(CLASS), FEE_MOVE, FEE_HARVEST, FEE_DEPOSIT, FEE_ATTACK, FEE_BUILD, FEE_SPAWN, FEE_SEND, FEE_RECV, FEE_READ, FEE_MARK_BASE, FEE_MARK_TTL_RATE and FEE_MARK(TTL) to obtain actual rule-specific values. Failed actions still pay; ants at zero energy stop executing until revived.</p>`;
  const tips=[
    'Start with a simple loop: harvest when there is food here, then look for nearby food. Reserve enough energy to move again.',
    'Check tags or obstacles before moving; move dx, dy -> r0 reports actual movement. Even failed moves consume energy. Use a radius of at least 1 to inspect neighbors.',
    'Sand blocks movement but can be relocated with build by a sufficiently large ant. Sometimes a detour is cheaper.',
    'You must outscore or eliminate the rival. Compare retained energy, not just total harvested energy.',
    'Food is scarce here. Avoid expensive failed actions and excessive spawns.',
    'Walls and corridors make direct headings unreliable. Check an adjacent tile before moving; consider remembering turns.',
    'A larger radius improves information but increases construction cost cubically. Choose radius intentionally.',
    'Only sand can be built; the destination must be free. Inspect terrain and consider an alternative route.',
    'Check the actual result of spawn using -> r0. Successful reproduction needs both energy and free tiles.',
    'In corridors, adjacent scans can avoid wasting cycles on blocked moves. Use within 1 for legal action offsets.',
    'Movement consumes energy. Keep a reserve, and compare the cost of chasing to the benefit of gathering food.',
    'Marks and messages are not authenticated. Inspect TTL and verify sensed terrain rather than trusting a signal blindly.',
    'If your colony loses at the cycle cap, inspect per-team retained energy, deaths, births, and fees in Stats.',
    'Select an ant on the map to inspect its registers and next instruction; test small policy changes rather than increasing complexity blindly.'
  ];
  // Each translated description is keyed by opcode. Syntax and examples are
  // pulled from the same reference above, so they cannot diverge by language.
  const descriptionsPt={
    mov:'Copia um valor. food[0,0] lê a energia atual do solo sob a formiga, mesmo com raio 0. É possível ler ou escrever na memória privada com [address], por exemplo mov r0 -> [0].',
    add:'Soma dois valores.',
    sub:'Subtrai b de a.',
    mul:'Multiplica.',
    div:'Divisão de ponto flutuante; divisor zero causa falha.',
    mod:'Resto da divisão; divisor zero causa falha.',
    floor:'Arredonda para baixo. Use inteiros para deslocamentos e endereços.',
    ceil:'Arredonda para cima.',
    abs:'Valor absoluto.',
    sqrt:'Raiz quadrada; entrada negativa causa falha.',
    sin:'Seno em radianos.',
    cos:'Cosseno em radianos.',
    atan2:'Ângulo do vetor (x,y) em radianos.',
    clamp:'Limita ao intervalo; causa falha se lo > hi.',
    set:'Escreve 1 se a condição for verdadeira, 0 caso contrário.',
    and:'1 se e somente se ambos os valores forem diferentes de zero; ambos os operandos são avaliados.',
    or:'1 se e somente se pelo menos um valor for diferente de zero; ambos os operandos são avaliados.',
    goto:'Salta para um rótulo, opcionalmente se a condição for verdadeira.',
    rand:'Inteiro pseudoaleatório determinado pela semente em [0,n); n deve ser inteiro positivo.',
    'rand-dir':'Deslocamento adjacente uniforme determinado pela semente, nunca (0,0); ignora o terreno.',
    argmax:'Encontra o maior valor do campo entre os terrenos percebidos que satisfazem o filtro. Sem resultado: (0,0,EMPTY).',
    argmin:'Encontra o menor valor do campo; usa o mesmo filtro e convenção de ausência de resultado.',
    find:'Encontra o primeiro terreno percebido que satisfaz o predicado; sem resultado: (0,0).',
    'obstacle-count':'Conta obstáculos, incluindo posições externas e excluindo a própria posição.',
    'friend-count':'Conta formigas amigas, excluindo a própria formiga.',
    'enemy-count':'Conta formigas inimigas, excluindo a própria formiga.',
    'total-energy':'Soma a energia do solo no quadrado de percepção, incluindo a posição atual.',
    'total-marks':'Conta terrenos marcados, incluindo a posição atual.',
    'strongest-mark':'Localiza a marca com maior TTL restante, inclusive na posição atual; retorna seu valor. Sem marca: (0,0,EMPTY).',
    'weakest-mark':'Localiza a marca com menor TTL restante; mesmos resultados e convenção de ausência de marca.',
    dist:'Distância euclidiana.',
    inner:'Produto escalar.',
    scale:'Multiplica ambas as componentes por k.',
    vecsum:'Soma vetores componente a componente.',
    vecsub:'Subtrai o segundo vetor do primeiro.',
    dirto:'Sinal do destino menos a origem, um passo de um terreno; não calcula um caminho.',
    colinear:'1 se o valor absoluto do determinante for ≤ à tolerância não negativa, 0 caso contrário.',
    move:'Move para um terreno adjacente vazio e não bloqueado. Resultado opcional: 1 se o movimento for efetivado; 0 se bloqueado, ocupado, externo, na própria posição (0,0) ou se perder a disputa. Não escreve em caso de falha, energia insuficiente ou remoção. O destino pode ser um registrador ou memória privada. Taxa padrão dependente do tamanho: 2–20.',
    harvest:'Coleta energia do solo sob a formiga, limitada pela capacidade livre e por floor(0.30 × size). Taxa padrão 5.',
    deposit:'Entrega energia inteira não negativa a uma formiga no destino ou ao solo se vazio ou na posição atual. Limite floor(0.70 × size); taxa 5.',
    attack:'Rouba até floor(0.65 × size) de uma formiga adjacente, amiga ou inimiga, dentro da capacidade livre; remove uma formiga em coma. Taxa 15.',
    spawn:'Tenta gerar uma formiga em terreno adjacente livre. Taxa 50 mesmo se não efetivar; o nascimento efetivado paga também o custo de construção. Resultado opcional 1 se efetivado, 0 em tentativa válida sem sucesso; não escreve em caso de falha, energia insuficiente ou remoção da formiga progenitora.',
    build:'Move areia próxima para um terreno adjacente vazio e não bloqueado. Nenhum deslocamento pode ser (0,0); tamanho ≥ 2200 por padrão. Taxa 30.',
    mark:'Grava um valor no terreno atual durante ttl ciclos (padrão 1–1200). EMPTY apaga; taxa 1 + ceil(0.04 × TTL).',
    read:'Lê o valor da marca atual e, opcionalmente, o TTL restante; sem marca retorna EMPTY, 0. Taxa 1.',
    send:'Transmite um número diferente de EMPTY. Os receptores devem estar com o remetente dentro de seus próprios raios após o movimento. Taxa 1.',
    recv:'Retira da fila FIFO uma mensagem com a posição absoluta do remetente e o valor; fila vazia retorna (-1,-1,EMPTY). Taxa 1.'
  };
  const titlesPt=['Dados e aritmética','Fluxo de controle e aleatoriedade','Percepção','Vetores','Ações','Comunicação'];
  const introPt=`<h2>Linguagem assembly · Ant 2.1</h2>
<p>Cada formiga ativa avalia uma instrução por ciclo com base no estado do início do ciclo. O código é compartilhado pela classe, mas registradores, memória privada e ponteiro de instrução pertencem a cada formiga. As ações competem na fase de efetivação; uma observação válida não é uma reserva.</p>
<h3>Registradores e operandos</h3>
<table><tbody><tr><th>r0–r7</th><td>Oito registradores binary64 de leitura e escrita, inicializados com zero.</td></tr><tr><th>energy</th><td>Energia dinâmica somente leitura no início do ciclo.</td></tr><tr><th>pos-x, pos-y</th><td>Coordenadas absolutas somente leitura; x cresce para a direita, y para baixo.</td></tr><tr><th>[address]</th><td>Memória privada; o endereço é um inteiro no intervalo [0, tamanho da memória). Use mov para transferir.</td></tr><tr><th>Literal / constante</th><td>Operando numérico somente leitura. Destinos devem ser r0–r7 ou [address], e destinos múltiplos devem ser distintos.</td></tr></tbody></table>
<p>Exemplo: <code>mov energy -&gt; r0</code> salva uma amostra; <code>mov r0 -&gt; energy</code> é inválido. Entradas e endereços são avaliados antes das escritas. Uma condição é um valor (diferente de zero significa verdadeiro) ou dois valores comparados com ==, !=, &lt;, &lt;=, &gt;, &gt;=. Não há expressões compostas.</p>
<h3>Declarações de classe</h3><pre>${classExample}</pre>
<p>Uma instrução por linha; ; e # iniciam comentários. Rótulos e nomes distinguem maiúsculas de minúsculas; registradores e nomes de instrução não. Ao chegar ao fim, a execução retorna ao início. .radius vale 0 por padrão; .memory define células privadas; .tune é uma constante global da colônia sobre uma grade de ajuste; .enum atribui valores sucessivos a partir de 0.</p>
<h3>Deslocamentos e percepção</h3><p>Ações físicas usam deslocamentos relativos inteiros de −1 a 1. Vetores de percepção usam pares dentro do raio da classe (0–8 por padrão), por exemplo <code>food[r0,r1]</code>; (0,0) é a posição atual. Paredes não obstruem a percepção. Os vetores são somente leitura. Deslocamentos ou endereços calculados inválidos causam falha, assim como resultados não finitos.</p>
<h3>Campos FIELD das consultas espaciais</h3><p>Os sete campos abaixo, que não distinguem maiúsculas de minúsculas, podem ser usados sem índices por argmax, argmin e no lado esquerdo dos predicados de find/where. Os mesmos campos podem ser lidos como vetores com dois deslocamentos.</p><table><tbody><tr><th>food</th><td>Energia do solo (0 fora do mapa).</td></tr><tr><th>tags</th><td>GROUND=0, FRIEND=1, ENEMY=2, ROCK/OBSTACLE=3, OUTSIDE=4, SAND=5.</td></tr><tr><th>obstacles</th><td>0 para não obstáculos; ROCK=3, OUTSIDE=4 ou SAND=5.</td></tr><tr><th>friends</th><td>1 se ocupado por uma formiga amiga (incluindo a própria); 0 caso contrário.</td></tr><tr><th>enemies</th><td>1 se ocupado por uma formiga inimiga; 0 caso contrário.</td></tr><tr><th>marks</th><td>Valor da marca (EMPTY = −2147483648 se ausente).</td></tr><tr><th>ttls</th><td>Tempo de vida restante da marca; 0 se ausente.</td></tr></tbody></table>
<p>Consultas examinam terrenos dentro do mapa, excluindo a própria posição, com desempate na ordem de linhas (dy, depois dx). within 0 nunca encontra nada; leia food[0,0] para obter a comida local, mesmo com raio 0. Terrenos externos não podem satisfazer a consulta. PREDICATE é FIELD (diferente de zero) ou FIELD comparação VALUE. Use ttls &gt; 0 ou marks != EMPTY para encontrar marcas; um predicado apenas com marks também encontra EMPTY. Exemplo: <code>argmin ttls where ttls &gt; 0 -&gt; r0, r1, r2</code>. R vale o raio da classe por padrão, é inteiro e não pode excedê-lo. Uma consulta pode retornar deslocamentos distantes: use dirTo antes de uma ação física ou busque com within 1. Operações de resumo usam o raio completo. Marcas não são autenticadas.</p>
<h3>Economia</h3><p>Construção = ceil(size + 0.03×memory² + 0.005×instructions² + 100×radius³) nas regras padrão. O custo da classe inicial deve ser ≤ 16.000 antes da taxa de nascimento. Use CAPACITY, CAPACITY(CLASS), CONSTRUCTION_COST, CONSTRUCTION_COST(CLASS), SPAWN_COST(CLASS), FEE_MOVE, FEE_HARVEST, FEE_DEPOSIT, FEE_ATTACK, FEE_BUILD, FEE_SPAWN, FEE_SEND, FEE_RECV, FEE_READ, FEE_MARK_BASE, FEE_MARK_TTL_RATE e FEE_MARK(TTL) para obter os valores reais das regras. Ações sem sucesso ainda pagam a taxa; formigas com energia zero param de executar até serem reanimadas.</p>`;
  const tipsPt=[
    'Comece com um laço simples: colete quando houver comida aqui e depois procure comida próxima. Reserve energia para mover-se novamente.',
    'Verifique tags ou obstacles antes de mover; move dx, dy -> r0 informa se o movimento foi efetivado. Mesmo movimentos sem sucesso consomem energia. Use raio de pelo menos 1 para inspecionar vizinhos.',
    'Areia bloqueia movimentos, mas pode ser deslocada com build por formigas suficientemente grandes. Às vezes um desvio custa menos.',
    'Você deve superar ou eliminar a colônia rival. Compare a energia restante, não apenas o total coletado.',
    'Há pouca comida aqui. Evite ações caras e sem sucesso e nascimentos excessivos.',
    'Paredes e corredores tornam direções diretas pouco confiáveis. Verifique um terreno adjacente antes de mover; considere memorizar as curvas.',
    'Um raio maior melhora a percepção, mas aumenta cubicamente o custo de construção. Escolha o raio de propósito.',
    'Somente areia pode ser deslocada com build; o destino deve estar livre. Inspecione o terreno e considere outra rota.',
    'Verifique o resultado efetivo de spawn com -> r0. Um nascimento exige tanto energia como terreno livre.',
    'Em corredores, consultas adjacentes evitam desperdiçar ciclos com movimentos bloqueados. Use within 1 para deslocamentos válidos de ação.',
    'Movimentos consomem energia. Mantenha uma reserva e compare o custo da perseguição com o benefício de coletar comida.',
    'Marcas e mensagens não são autenticadas. Inspecione o TTL e confirme o terreno percebido em vez de confiar cegamente em um sinal.',
    'Se a colônia perder no limite de ciclos, inspecione a energia restante de cada equipe, mortes, nascimentos e custos em Estatísticas.',
    'Selecione uma formiga no mapa para inspecionar registradores e a próxima instrução; teste pequenas mudanças de estratégia em vez de aumentar a complexidade indiscriminadamente.'
  ];
  const portuguese={
    groups:groups.map(([title,rows],i)=>[titlesPt[i],rows.map(([op,syntax,example])=>[op,syntax,example,descriptionsPt[op]])]),
    intro:introPt,tips:tipsPt
  };
  const english={groups,intro,tips};
  return {...english,localized:lang=>lang==='pt'?portuguese:english};
})();
if(typeof module!=='undefined')module.exports=AntDocs;
