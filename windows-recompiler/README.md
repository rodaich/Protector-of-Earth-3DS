# Ben 10 3DS Recompiler (Windows)

Primeiro estágio executável: leitura limitada e validada de ISO-9660/PSP UMD, extração local, inventário, hashes e relatório JSON. Interface Tkinter e CLI usam apenas a biblioteca padrão do Python.

## Executar no Windows
1. Instale Python 3.11+ marcando "Add Python to PATH".
2. Abra este diretório no terminal.
3. Execute `python gui.py` ou `python recompiler.py "D:\\Jogos\\Ben10.iso"`.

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
