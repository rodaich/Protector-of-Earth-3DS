# Consolidação das branches e fontes do Builder

Esta branch foi criada a partir de main e reúne as partes tecnicamente reutilizáveis
das outras linhas de desenvolvimento sem importar executáveis comerciais do jogo
nem patches específicos de outro título.

## Origem por branch

- **main** — mantido como base: pipeline ISO-9660, extração R4M/R4S, validadores
  PPMG, harness nativo libctru/Citro3D e interface de análise existente.
- **prototype/native-3ds-test-harness** — incorporados o analisador avançado de
  ELF/PRX (tools/psp_prx_inspect.py), resolução de NIDs (tools/resolve_psp_nids.py),
  testes e documentação de imports, relocations e vertical slice. Os parsers R4
  antigos não substituem as versões mais novas que já estavam em main.
- **rodaich-patch-1** — os relatórios e amostras dessa branch foram usados como
  evidência de investigação (incluindo o BOOT.BIN PRX e as contagens de relocations
  e imports). Os binários comerciais BOOT.BIN/EBOOT.BIN não são copiados para esta
  branch de Builder; a ferramenta extrai a cópia local do usuário.
- **integration/psprecomp-ben10-foundation** — incorporados o endurecimento do
  inspetor ELF, seus testes de regressão e a avaliação de integração PSPRecomp.
- **endercodezz/P3P3DS** — adicionado como submódulo MIT fixado no commit
  ce587d47d9c8f9a2fc7d0fcbf551750dea8f72d4. O alvo CMake usa apenas
  recomp/PSPRecomp; não seleciona o perfil Persona 3, seu bootstrap ou patches.

## SDK anexado P3P3DS-Builder-0.3.3

O ZIP fornece psp_recomp.exe, headers PSPRecomp e objetos/bibliotecas ARM
pré-compilados para o runner P3P3DS. O Builder novo importa somente o gerador,
headers e libs esperadas. sdk/patches.txt é deliberadamente excluído porque
contém endereços/patches de Persona 3 Portable e não pode ser aplicado ao Ben 10.

## Fluxo que existe nesta branch

1. Selecionar a ISO original no Builder Windows.
2. Validar PARAM.SFO e exigir DISC_ID ULUS10307.
3. Extrair ISO e assets no computador local.
4. Inspecionar BOOT.BIN ELF32/MIPS/ET_SCE_PRX, imports e relocations.
5. Opcionalmente gerar corpus AOT exploratório com PSPRecomp e load base provisório.
6. Gravar relatório e logs reproduzíveis.

## Ainda não entregue

O runtime PSP do P3P3DS não é automaticamente um runtime Ben 10. O jogo precisa
de perfil próprio: bootstrap, HLE bindings, memória, input, VFS, validação GE,
conversão de assets e integração de gameplay. Por isso, esta branch não declara
um 3DSX/CIA jogável nem cria arquivos com extensão CMG sem especificação.
