# Ben 10 3DS Recompiler (Windows)

Primeiro estágio executável: leitura limitada e validada de ISO-9660/PSP UMD, extração local, inventário, hashes e relatório JSON. Também pode reconstruir os recursos R4M/R4S já versionados no próprio repositório, sem exigir ISO. Interface Tkinter e CLI usam apenas a biblioteca padrão do Python.

## Executar no Windows
1. Instale Python 3.11+ marcando "Add Python to PATH".
2. Clone ou baixe o repositório completo, incluindo `11_01.r4m` e `11_01.r4s`.
3. Abra `windows-recompiler` no terminal.
4. Execute `python gui.py`.
5. Para trabalhar sem ISO, clique em **Usar arquivos do repositório**. Para analisar uma imagem PSP local, selecione a ISO e clique em **Analisar ISO**.
6. A reconstrução sem ISO também pode ser executada pela raiz do projeto:
   `py -3 tools/rebuild_repository_samples.py --repo-root . --output build/Ben10_Repository_Assets`.

O modo sem ISO usa as amostras que já estão no GitHub, decodifica os contêineres BIGB/HVS-LZ e gera texturas, inventários de cena, malhas candidatas, PPMG e payloads de áudio brutos. O relatório `repository-assets-report.json` registra o que foi extraído e o que continua sendo hipótese.

## Gerar EXE
Execute PowerShell como usuário normal:
`powershell -ExecutionPolicy Bypass -File .\\build-windows.ps1`
O script instala PyInstaller e empacota GUI/CLI.

## Formatos e estágios implementados
- ISO-9660 Primary Volume Descriptor, blocos lógicos de 2048 bytes e validação dos campos little/big-endian.
- Diretórios multi-setor, entradas com identificadores ;1, limites de volume, rejeição de interleaving e multi-extent não implementados.
- Detecção de PSP_GAME/PARAM.SFO e PSP_GAME/SYSDIR/EBOOT.BIN.
- Contêiner BIGB versão 0xA3, descompressão HVS-LZ dos blocos file-info/relocations e extração dos blocos.
- R4M: extração CLUT4/CLUT8, inventário de cena, buffers de vértices candidatos, mapa de materiais/texturas, exportação OBJ candidata e conversão PPMG v1 com validação de cabeçalho, tamanhos, floats e índices.
- R4S: extração dos payloads WAVE brutos e manifesto, sem inventar um codec de áudio.
- Manifesto de arquivos, SHA-256 e relatório JSON.

## Limitações explícitas
Ainda não há parser CSO, decriptação de EBOOT.BIN/PRX, decoder completo de R4 relocations, decoder de áudio confirmado, conversor de malhas validado contra draw calls, nem runtime com gameplay original. O programa **não anuncia nem produz um CIA jogável**. Um CIA é um contêiner de instalação, não um conversor de binários PSP. Esta ferramenta cria um workspace verificável para as etapas seguintes.
