# Four Corners: Street Kings — Projeto Técnico (PSP)

## Visão geral

Jogo de ação 2.5D para PSP, implementado em C99 com PSPSDK (pspdev). A resolução alvo é 480×272; a câmara segue uma perspectiva top-down oblíqua/isométrica. O fluxo de desenvolvimento é Termux/Debian → Git → GitHub Actions → EBOOT.PBP → PPSSPP Gold.

## Requisitos de engenharia

- Simulação com passo fixo de 1/60 s.
- Mundo em grade 128×128, tiles lógicos de 32 px.
- Câmera com suavização e projeção oblíqua 2:1.
- Pools estáticos de entidades; sem alocação dinâmica no loop.
- Entrada e renderização PSP isoladas do motor testável no host.
- Alvo de desempenho: 60 FPS; mínimo aceitável de 30 FPS.
- Memória e geometria compatíveis com as limitações do PSP.

## Marcos de implementação

| Marco | Escopo | Critério de aceitação |
|---|---|---|
| M0 — Fundação | Entry point PSP, callbacks, GU, Makefile e CI | Build PSP produz EBOOT.PBP; testes portáveis executam |
| M1 — Mundo e jogador | Tilemap, câmara, movimento, colisões | Mundo e movimento validados por testes |
| M2 — Veículos | Entrar/sair, física arcade, direção, travagem e colisão | Ciclo de condução validado por testes |
| M3 — NPCs e combate | Patrulha, perseguição, deteção, pools de projéteis e dano | IA e combate arcade validados por testes |
| M4 — Missões | Runner de missões, eventos e diálogos | Futuro |
| M5 — Sistemas de cidade | Territórios, procurado, respeito e economia | Futuro |
| M6–M8 — Campanha e polimento | Atos, finais, saves, áudio e release | Futuro |

## Arquitetura

- `include/fc_game.h`: tipos, constantes e API pública do motor.
- `src/core/`: inicialização, atualização da simulação e câmara.
- `src/world/`: geração procedural do mapa e colisão.
- `src/entities/`: jogador, veículos, NPCs e projéteis.
- `src/gfx/`: renderizador PSP GU.
- `src/main.c`: integração PSPSDK, controles e loop fixo.
- `tests/`: testes de simulação executáveis com compilador C do host.
- `.github/workflows/build.yml`: validação host e build PSP com artifact.

## Compilação

Com PSPSDK instalado e `psp-config` no PATH:

```sh
make clean
make
```

O resultado é `EBOOT.PBP`. Sem PSPSDK, execute os testes portáveis:

```sh
make host-test
```

O workflow executa ambos os caminhos: testes host e compilação PSP no container oficial pspdev. O artifact do executável chama-se `four-corners-eboot`.

## Controles

| Botão | A pé | No veículo |
|---|---|---|
| Analógico / D-pad | Movimento | Direção e aceleração/marcha à ré |
| Triângulo | Entrar no carro próximo | Sair |
| Cruz | Ação de disparo arcade | — |
| Quadrado | — | Travão |

## Restrições e próximos passos

O estado deste branch cobre M0–M3. Missões, diálogos, territórios, nível de procurado, economia, saves e campanha não estão implementados e não são apresentados como concluídos. Assets finais, música e conteúdo de missão serão acrescentados nas fases seguintes.
