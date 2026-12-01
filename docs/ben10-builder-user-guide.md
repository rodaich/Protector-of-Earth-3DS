# Ben 10 PSP → New 3DS Builder (Windows)

## Uso do pacote portátil

1. Baixe e extraia `Ben10-3DS-Builder-Portable.zip` por completo para uma pasta do Windows.
2. Abra `Ben10-3DS-Builder.exe`.
3. Selecione a sua ISO de *Ben 10: Protector of Earth* (ULUS-10307).
4. Escolha a pasta de saída e clique em **ANALISAR ISO E RECOMPILAR AOT**.
5. Consulte `Ben10_Builder_Output/ben10-builder-report.json` e `psp-recomp.log` quando houver geração AOT.

O pacote já inclui `tools/psp_recomp.exe`; não é necessário baixar ou selecionar um SDK separado. Mantenha o executável PSPRecomp dentro da pasta `tools` ao lado do Builder.

## O que esta etapa produz

- valida a identidade da ISO pelo `PARAM.SFO` (DISC_ID ULUS10307);
- extrai os arquivos localmente, sem modificar a ISO original;
- inspeciona o ELF/PRX PSP e gera um relatório de relocations;
- executa a geração AOT quando o executável PSPRecomp e uma imagem ELF/PRX compatível estão disponíveis;
- preserva logs e relatórios para retomar o trabalho.

## Limite atual — não instalar no console ainda

Esta versão do Builder ainda **não gera um 3DSX/CIA jogável do Ben 10**. O AOT é apenas a tradução do código MIPS detectado; ainda é necessário ligá-lo ao runtime PSP para ARM11, completar os serviços HLE/VFPU exigidos pelo título, conectar o ciclo de boot e a fila GE ao renderer Citro3D, e validar o jogo real. O harness 3DS que já foi testado continua sendo um programa de diagnóstico separado, não o jogo.

Não instale um artefato de harness esperando encontrar o jogo. A etapa de CIA só deve ser habilitada depois que o executável ARM11 real for linkado com o runtime e passar pelas verificações de boot e de recursos.

A ISO e os arquivos extraídos permanecem locais no computador do usuário; o pacote não inclui dados comerciais do jogo.


## Perfil de desempenho — New 3DS XL

O runtime usa 30 FPS como meta mínima de projeto. A política adaptativa está descrita em `docs/ben10-performance-target.md`: mede o intervalo de VBlank, ativa filtragem nearest sob lentidão sustentada e recupera o filtro original quando há folga. Isso não altera a lógica, não descarta geometria e não desativa depth/alpha. A estimativa ainda precisa ser validada em cenas reais; intervalo VBlank não é medição direta da GPU.
