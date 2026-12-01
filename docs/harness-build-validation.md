# Validação do build local do harness 3DS

## Artefatos recebidos

O build enviado em 30/11/2026 foi inspecionado diretamente. Os hashes abaixo identificam exatamente os dois binários analisados:

| Arquivo | Tamanho | SHA-256 |
|---|---:|---|
| `ben10_3ds_game.elf` | 1.283.312 bytes | `07d4a6ae3eef5d59eea3deff79f45abccf1681e52274025a55fa713a16b3f92b` |
| `ben10_3ds_game.3dsx` | 172.752 bytes | `8a028a093c706d1f3e55943183626563b4d4d0566e17e80605274af634484a75` |

O ELF foi identificado por leitura do cabeçalho e dos program headers como:

- ELF32, little-endian;
- `ET_EXEC`, `EM_ARM`;
- ARM EABI5, hard-float;
- entry point `0x00100000`;
- três segmentos `PT_LOAD` (código, dados somente leitura e dados graváveis/BSS).

O 3DSX começa com a assinatura `3DSX` e o relatório local indica cabeçalho válido. A presença desses binários confirma a compilação do harness nativo ARM para 3DS, não a recompilação do executável PSP.

## Ambiente reportado

O relatório `harness-build-report.json` encontrou todos os componentes necessários no ambiente Windows:

- devkitPro e devkitARM;
- `arm-none-eabi-gcc`;
- libctru e Citro3D;
- Picasso;
- make e MSYS2 Bash.

Nenhum componente da toolchain foi reportado como ausente.

## Correções aplicadas após a inspeção do log

O log original apontou dois problemas em `3ds-test/source/main.c`:

1. Os 36 vértices do cubo de diagnóstico inicializavam somente posição, deixando `u` e `v` sem valores explícitos. Os dois campos agora são inicializados como `0.0f`. Isso remove os avisos de campos ausentes; não pretende fornecer UVs de demonstração com mapeamento artístico.
2. As verificações de nome de arquivo usavam um literal de caractere com barras invertidas duplicadas incorretamente, produzindo `multi-character character constant`. As duas verificações agora usam o literal C correto para uma barra invertida.

Foi adicionado `tests/test_3ds_harness_source.py` para impedir regressões nesses dois pontos.

## Validação CI da correção

Commit de correção do código C: `f74860b5eb119d731a875c250759676b072d1ec3`.

- [Build Nintendo 3DS do commit de correção](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46571101440): sucesso; ELF e 3DSX recompilados.
- [Integração PSPRecomp do commit de correção](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46571107061): sucesso.
- Commit dos testes de regressão: `3b9d57bf7d98e3161eb6614dde93c541389714f8`.
- [Build Nintendo 3DS com os testes de regressão](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46571350516): sucesso; os dois novos testes passaram e a compilação ARM foi concluída.
- [Testes do Builder Windows](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46571356247) e [PSPRecomp](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46571356227): execução iniciada para o commit de testes; consultar os resultados atuais no GitHub.

## Limite funcional

O relatório original marca explicitamente:

- `playable_ben10_game: false`;
- `cia_created: false`;
- `status: HARNESS_BUILT_NOT_PSP_GAME`.

Portanto, estes resultados validam a cadeia de compilação e o harness de diagnóstico. Não validam o boot do jogo PSP, gameplay, fases, áudio, save ou geração de um CIA jogável.
