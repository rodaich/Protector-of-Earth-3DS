# Investigação dos recursos R4S/R4M

## Estado da evidência

O inventário original registra 487 arquivos e 731.374.187 bytes. Há 177 arquivos `.r4s` (382.992.384 bytes) e 175 arquivos `.r4m` (62.390.272 bytes). O total combinado é 445.382.656 bytes, aproximadamente 424,8 MiB.

**Importante:** a branch `rodaich-patch-1` atualmente contém `asset_summary.json` e `game_manifest.json`, mas não contém os payloads binários `.r4s`/`.r4m`. A árvore GitHub dessa branch tem apenas nove arquivos. Portanto, os dados abaixo são metadados do scanner original, não resultados de leitura dos binários.

## Maiores candidatos registrados

| Extensão | Arquivo | Tamanho | SHA-256 |
|---|---|---:|---|
| R4S | `USRDIR/99_99.r4s` | 55.836.672 B | `29b28e59ebbffee5867b3fe1354f50327f7b12c17137da2714af04b2040e0e38` |
| R4S | `USRDIR/31_09.r4s` | 9.306.112 B | `556f26ccd83d0434d003db778ad434a10670c258e57c4b0927454a2541511ece` |
| R4S | `USRDIR/56_01.r4s` | 8.847.360 B | `aa61e397a587516db0664cdf673aa1fc2bc233589b9e857f382d3945467460f5` |
| R4M | `USRDIR/31_98.r4m` | 2.326.528 B | `a365b1a2963f4e889fecc23862ebf28d502318c9f0c2813b2186cd164a8a117b` |
| R4M | `USRDIR/21_98.r4m` | 2.064.384 B | `fc1d8d450b285069f74eb358a3c4a3dd053b390ccf9c51abf1f31d53555e988a` |
| R4M | `USRDIR/11_98.r4m` | 1.671.168 B | `d0b2994b13bfb08cdff1de59688f827a3edc5da749b229fd5f12c2d54617cec6` |

Os nomes e tamanhos não bastam para concluir que um arquivo contém malha, textura ou animação. Não atribuímos semântica aos sufixos numéricos.

## Próximo passo para destravar a engenharia reversa

Disponibilizar os payloads originais na branch de entrada do workflow, preferencialmente via Git LFS ou um artefato privado acessível ao Actions. O workflow já faz checkout de `rodaich-patch-1` em `uploaded-psp/` e executa `tools/analyze_r4_assets.py` automaticamente.

Quando os binários estiverem presentes, o analisador calcula SHA-256 e entropia por arquivo, captura prefixos, procura assinaturas conhecidas e resume tamanhos e padrões. Esses sinais ajudam a escolher amostras, mas não decodificam sozinhos o formato proprietário.

## Executar manualmente

```sh
python3 tools/analyze_r4_assets.py caminho/para/PSP_GAME -o r4_asset_report.json
python3 -m unittest discover -s tests -p 'test_r4_asset_fingerprint.py' -v
```

## Saída de relatório

O relatório diferencia explicitamente `files` (binários realmente lidos) de `metadata_inventory` (metadados sem payload), para não confundir contagem do inventário com fingerprints de arquivos reais.

## Novo caminho: contêiner BIGB / HVS Quantum3

Fontes públicas apontam que os arquivos `.r4m` e `.r4s` usados por Ben 10: Protector of Earth pertencem à família HVS Quantum3 e que os arquivos PSP/PS2 dessa família usam cabeçalho `BIGB`. Uma implementação independente publicada para um título PSP da mesma família descreve um cabeçalho fixo de `0x198` bytes, versão `0xA3`, blocos de metadados e relocations, seguido por blocos de memória/áudio. Isso é uma hipótese de compatibilidade para este jogo, ainda não validada nos payloads originais.

Referências de pesquisa:

- [Implementação pública R4S.cs (Family Guy PSP)](https://gist.github.com/barncastle/c418ab984e7588f43a453eeb10a038f0): descreve os campos do cabeçalho, algoritmo de descompressão e tags RIFF conhecidas.
- [HCS64, lista de formatos HVS Quantum3](https://www.hcs64.com/mboard/forum.php?showpage=345&showthread=): relaciona `.r4m/.r4s` e cita explicitamente Ben 10: Protector of Earth entre os jogos que precisam de suporte.
- [ResHax, tópico Ben 10 PSP](https://reshax.com/forum/6-audio-file-formats/): relata cabeçalho `BIGB` nos arquivos `.r4m/.r4s` do PSP e `.psm/.pss` do PS2.

### Layout candidato do cabeçalho

| Offset | Campo |
|---:|---|
| `0x00` | Magic `BIGB` |
| `0x04` | Offset dos dados |
| `0x08` | Versão (referência: `0xA3`) |
| `0x0C` | Flag/plataforma (referência: `1`) |
| `0x10` | Descrição, 0x40 bytes |
| `0x50` | Autor, 0x2C bytes |
| `0x7C` | Tamanho do bloco de áudio stream |
| `0x80` | Tamanho do bloco de arquivos de áudio |
| `0x84` | File-info descomprimido |
| `0x88` | Relocations descomprimido |
| `0x8C` | File-info comprimido |
| `0x90` | Relocations comprimido |
| `0x94` | Argumentos de build, 0x104 bytes |

Em `data_offset`, a implementação de referência lê quatro `uint32`: dois campos ainda não identificados, tamanho do memory stream e fim da região comprimida em unidades de `0x800` bytes. Em seguida aparecem os blocos file-info e relocation. O memory stream começa em `compressed_block_end << 11`; blocos de memória e áudio seguintes são alinhados em `0x800` bytes.

### Descompressão candidata

O bloco comprimido usa comandos de literal, repetição de byte e back-reference. O inspetor implementado reproduz a semântica de cópia snapshot observada na implementação pública e impõe limites de tamanho e leitura. Back-references que exigem cópia sobreposta são rejeitadas até que um binário do Ben 10 confirme a semântica exata.

### Ferramenta adicionada

```sh
python3 tools/inspect_r4_archive.py USRDIR/05_05.r4s -o 05_05.report.json --extract-dir 05_05.blocks
```

O relatório inclui campos do cabeçalho, hashes dos blocos, contagem de relocations, tipos especiais e ocorrências de FourCC conhecidos (`geom`, `WAVE`, `data`, entre outros). Ele não aplica relocations nem converte modelos/texturas. Os testes usam um arquivo sintético e validam os comandos de descompressão; isso valida o parser, não a compatibilidade com os arquivos reais do jogo.