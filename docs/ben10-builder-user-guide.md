# Ben 10 PSP → New 3DS Builder (Windows)

## Uso do pacote portátil

1. Baixe e extraia `Ben10-3DS-Builder-Portable.zip` por completo para uma pasta do Windows.
2. Abra `Ben10-3DS-Builder.exe`.
3. Selecione a sua ISO de *Ben 10: Protector of Earth* (ULUS-10307).
4. Escolha a pasta de saída e clique em **ANALISAR ISO E RECOMPILAR AOT**.
5. Aguarde a geração AOT e a compilação ARM11. O arquivo `Ben10-Protector-of-Earth.3dsx` será salvo na pasta de saída quando o build cruzado terminar.
6. Consulte `ben10-builder-report.json` e `native-3ds-build.log` se houver erro.

O pacote já inclui `tools/psp_recomp.exe`; não é necessário baixar ou selecionar um SDK separado. Mantenha o executável PSPRecomp dentro da pasta `tools` ao lado do Builder.

## O que esta etapa produz

- valida a identidade da ISO pelo `PARAM.SFO` (DISC_ID ULUS10307);
- extrai os arquivos localmente, sem modificar a ISO original;
- inspeciona o ELF/PRX PSP e gera um relatório de relocations;
- executa a geração AOT a partir do BOOT.BIN;
- compila as unidades C++ geradas com devkitARM, o PSPRecomp runtime, HLE e o renderer Citro3D;
- liga o inicializador ARM11 e produz um `.3dsx` com SMDH quando a compilação termina;
- preserva logs e relatórios para retomar o trabalho.

## Primeiro teste no New Nintendo 3DS XL

1. Copie a ISO original ULUS-10307 para `sd:/3ds/ben10/` (por exemplo, `Ben10.iso`).
2. Copie `Ben10-Protector-of-Earth.3dsx` para uma pasta do Homebrew Launcher, por exemplo `sd:/3ds/Ben10-Protector-of-Earth/`.
3. Abra o Homebrew Launcher pelo Luma3DS e inicie o app Ben 10.
4. O runner valida o DISC_ID novamente no console, calcula o SHA-256 de `PSP_GAME/SYSDIR/BOOT.BIN` e compara com o hash embutido durante a recompilação. Se não corresponder, interrompe antes de executar código AOT. Quando corresponder, aplica relocations e inicia o runtime AOT/HLE.
5. Se houver mais de uma ISO nessa pasta, o runner procura automaticamente aquela cujo `BOOT.BIN` corresponde ao hash embutido no 3DSX; mantenha a ISO original usada na compilação.
6. Se parar, leia `sd:/3ds/ben10/boot-report.txt` e `sd:/3ds/ben10/ge-calibration-report.txt` e envie esses arquivos para análise. O relatório de boot preserva o histórico de etapas da execução, em vez de sobrescrever a etapa anterior.

## Diagnóstico detalhado do primeiro boot

O `boot-report.txt` é reiniciado a cada inicialização e registra:

- cada etapa alcançada (`runtime-starting`, `runtime-stopped` ou `boot-error`);
- caminho da ISO selecionada e SHA-256 de BOOT.BIN;
- endereço de entrada PSP e valor de GP;
- total de relocations, tipos suportados, relocations inválidas e não suportadas;
- quantidade de funções AOT efetivamente registradas;
- quantidade de imports estáticos e, para cada import, biblioteca PSP, NID e endereço do stub;
- métricas do renderer GE/PICA200 disponíveis no momento de cada etapa.

Isso permite distinguir falha de localização/identificação da ISO, incompatibilidade de hash, problema ELF/relocation, falta de AOT, import HLE ausente e falha de execução do guest. O relatório lista os imports do executável; a presença de um import na lista não significa que sua implementação HLE esteja completa.

## Limites que ainda precisam de validação

- A compilação do `.3dsx` comprova o link do código AOT com o runtime ARM11 e o renderer, não comprova que o jogo chegou ao menu ou está jogável.
- O HLE ainda tem imports sem implementação/validação específica do Ben 10 e a cobertura VFPU precisa ser confirmada com a execução real.
- O primeiro boot no console é a próxima etapa obrigatória. CIA e instalação pelo FBI permanecem desabilitados até o `.3dsx` passar por esse teste.
- O harness antigo continua separado e não é o executável do jogo.

A ISO e os arquivos extraídos permanecem locais no computador do usuário; o pacote não inclui dados comerciais do jogo.


## Perfil de desempenho — New 3DS XL

O runtime usa 30 FPS como meta mínima de projeto. A política adaptativa está descrita em `docs/ben10-performance-target.md`: mede o intervalo de VBlank, ativa filtragem nearest sob lentidão sustentada e recupera o filtro original quando há folga. Isso não altera a lógica, não descarta geometria e não desativa depth/alpha. A estimativa ainda precisa ser validada em cenas reais; intervalo VBlank não é medição direta da GPU.
