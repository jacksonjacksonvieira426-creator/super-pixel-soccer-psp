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
Controles: direcional/analogico move | X passe | O chute (segure) | [] lob | R correr | START pausa.

## Pastas
- `src/`    codigo (game_core.c = partida, game_draw.c = desenho/pausa, game_mgr.c = manager, game_ui.c = menus, plat_sdl.c = PSP)
- `gfx/` `sfx/`  sprites, fundos e sons
- `lua/`    versao antiga para Lua Player
- `tests/`  testes no PC (`sh tests/run_tests.sh`)
- `.github/workflows/build.yml`  compila o EBOOT.PBP no GitHub Actions

Baixe em Actions > ultimo build > Artifacts > SuperPixelSoccer-PSP.
Copie a pasta SuperPixelSoccer para ms0:/PSP/GAME/ ou abra o EBOOT.PBP no PPSSPP.
