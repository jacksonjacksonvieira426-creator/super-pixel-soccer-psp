# Super Pixel Soccer PSP - Edicao Definitiva
Jogo de futebol 2D de fas, nao oficial, em C (PSPSDK + SDL2).

## Novidades desta versao
- **Campo grande 11x11** com camera acompanhando a bola e minimapa (Opcoes > CAMPO)
- **Taticas**: formacao, mentalidade, pressao, largura e marcacao (menu TATICA ou START > TATICA no jogo)
- **IA melhor**: passes pelo espaco livre, apoio por funcao, goleiro por angulo, pressao em grupo
- **Resistencia** dos jogadores e **substituicoes** (3 por jogo) no menu de pausa
- **Modo Manager**: elenco, escalacao, treino, mercado, financas, metas da diretoria, temporadas, sala de trofeus e salvar/continuar
- Animacoes novas: chute, defesa do goleiro, torcida reagindo, 4 bolas, estadios
- 25 times (clubes dos sprites enviados + 12 times recoloridos + LENDAS)

## Novidades da v8
- **Multiplayer Ad Hoc (2 jogadores, WLAN do PSP)**: menu AD HOC (2 JOGADORES). Um console escolhe HOSPEDAR e o outro ENTRAR; o anfitriao define campo/tempo e joga de time 1, o convidado de time 2, cada um com sua tatica. Rede em *lockstep* (so troca os controles; a simulacao e identica nos dois consoles, com deteccao de dessincronia e de conexao perdida). SELECT sai da partida
- **IA melhor**: jogadores mais proximos da bola oferecem linha de passe em angulos opostos, passes em profundidade, IA tambem usa gingado, cruzamento e chute com efeito. Em 240 jogos IA x IA o time mais forte passou a vencer 67% dos jogos desiguais (antes 62%)
- **Modo Manager**: Centro de Treinamento (jogadores evoluem mais rapido e a base melhora), Departamento Medico (menos lesoes e recuperacao mais rapida) e **revelacao da base** automatica no fim da temporada
- **Neymar**: novas animacoes - embaixadinha durante o gingado (9 quadros, a bola vai no desenho), cansaco (ofegante/exausto) e lamento quando o time toma gol; gingado dele dura mais e recarrega mais rapido
- Creditos: titulo, pagina CREDITOS em COMO JOGAR e este README (@jacksonjkgamer)
- Build: `make` tenta com Ad Hoc; se o seu PSPSDK nao compilar, use `make ADHOC=0` (o GitHub Actions faz esse segundo passo sozinho)

## Creditos
Criado por **@jacksonjkgamer** - canal @jacksonjkgamer (troque `CREDIT_AUTHOR` / `CREDIT_CHANNEL` em `src/teams.h` se o nome do canal for outro). Programacao e ferramentas com Claude (Anthropic).

## Novidades da v7
- **12 jogadores genericos novos** (2 conjuntos de 6 rostos, parado e correndo) recoloridos por clube: 6 clubes novos - Estrelas, Panteras, Tormenta, Caimans, Touros e Polares - com escudos proprios. Agora sao 36 clubes e as 3 divisoes tem **12 clubes** cada (rodadas de 11, premios ajustados)
- **Gingado** (TRIANGULO com a bola): arrancada lateral; o marcador que da o bote cai na finta, sem falta. Gasta folego e tem recarga
- **Passe em profundidade** (L + X): a bola vai para o espaco a frente do companheiro
- **Chute colocado com efeito** (L + O): mira fora da trave e a bola faz a curva de volta (barra de forca azul)
- **Cabeceio**: bola alta perto de um jogador e cabeceada (O = gol, X = passe de cabeca; a IA decide sozinha). A IA tambem **cruza** da lateral para a area
- L sem bola tambem troca de jogador; nova pagina "Mecanicas novas" em COMO JOGAR
- **Otimizacao**: circulo central e arcos do campo grande agora sao uma textura (de ~150 para ~47 retangulos por quadro, sem 1300 chamadas de seno/cosseno), sombra + anel dos jogadores numa so imagem (22 desenhos a menos), tamanhos de textura em cache e copia sem espelhamento mais barata
- Correcao: indice fora do vetor ao rebaixar da Serie Prata no Modo Manager
- Saves antigos do Modo Manager nao sao compativeis (o numero de clubes mudou); a carreira comum continua valendo

## Ferramentas (tools/)
`build_neymar.py` gera `gfx/atlas4.png`/`src/frames4.h`; `extract_players.py` e `build_atlas3.py` geram `gfx/atlas3.png` e `src/frames3.h` a partir das 4 imagens dos jogadores; `build_crests.py` monta `gfx/crests.png`. `tests/bench.c` mede chamadas de desenho por quadro.

## Novidades da v6
- **Ligas**: 3 divisoes de 10 clubes (Serie Ouro, Prata e Bronze), por forca. O Campeonato usa a divisao do seu time, com zonas de acesso e rebaixamento
- **Emblemas** genericos para os 32 times (tabela, selecao, apresentacao, placar, resultado e copa)
- **Modo Manager**: escritorio do tecnico, promocao e rebaixamento entre divisoes, lesoes, confianca da diretoria (pode ser demitido), estadio melhorado, patrocinios, jovens da base e premios por divisao
- Imagens novas nos menus: titulo, menu principal, treino e escritorio
- Novo clube: Selva

## Novidades da v5
- Jogadores mudam de tamanho com a distancia (menores no fundo, maiores perto), seguindo a perspectiva de cada estadio
- 5 times novos com sprites genericos (Esperanca, Tucanos, Fenix, Marfim, Laranjeiras) e o time IMORTAIS (CR7 de branco, Pele, Diego, Cruyff e Kaiser)
- CR7 ganhou animacao de chute e de comemoracao; o autor do gol comemora pulando
- Treino com 12 craques
- Nova arquibancada (torcida) no campo grande
- Sons novos: musica "Gol Decisivo" no menu, ambiente de estadio, apito e batida da bola

## Novidades da v4
- Os 6 campos enviados agora sao estadios jogaveis (Opcoes > ESTADIO ou na apresentacao): Arena Carioca, Parque Verde, Templo Vermelho, Palacio Branco, Teatro dos Sonhos e Colosso. Cada um tem a perspectiva medida para os jogadores ficarem nas linhas.
- Menus mais leves: uma unica imagem de fundo ja escurecida, texto com sombra embutida (metade das chamadas de desenho), fundos opacos em 16 bits e estadios carregados so quando escolhidos.

## Novidades da v3
- Corrida do Ronaldinho adicionada; Treino agora tem 7 craques (Neymar 2012 e 2013, Messi, Pele, CR7, Ronaldinho, Ribery)
- 8 estadios/temas: Dia, Noite, Neve, Areia, Argila, Esmeralda, Crepusculo e Chuva (campo pequeno com imagem e campo grande desenhado com arquibancadas)
- Tela de apresentacao antes do amistoso/futsal com regras: Normal, Gol de Ouro, Primeiro a 3 gols e Sem faltas
- DESAFIOS: 6 missoes com 3 estrelas cada (progresso salvo)
- RECORDES: jogos, vitorias, gols e maior goleada
- Menu rolavel com mais opcoes, tela COMO JOGAR, replay dos gols e impedimento (campo grande) nas Opcoes

## Modos
Amistoso, Campeonato (12 times), Copa (16 times), Modo Manager, Penaltis, Futsal, Treino, Tatica, Opcoes.
Controles: direcional/analogico move | X passe | O chute (segure) | [] lob | R correr | TRIANGULO gingado | L+X profundidade | L+O chute com efeito | START pausa.

## Pastas
- `src/`    codigo (game_core.c = partida, game_draw.c = desenho/pausa, game_mgr.c = manager, game_ui.c = menus, plat_sdl.c = PSP)
- `gfx/` `sfx/`  sprites, fundos e sons
- `lua/`    versao antiga para Lua Player
- `tests/`  testes no PC (`sh tests/run_tests.sh`)
- `.github/workflows/build.yml`  compila o EBOOT.PBP no GitHub Actions

Baixe em Actions > ultimo build > Artifacts > SuperPixelSoccer-PSP.
Copie a pasta SuperPixelSoccer para ms0:/PSP/GAME/ ou abra o EBOOT.PBP no PPSSPP.
