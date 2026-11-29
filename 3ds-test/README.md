# Native 3DS test harness

Homebrew diagnóstico mínimo para validar o ambiente de desenvolvimento Nintendo 3DS.

## O que valida

- Inicialização de gráficos e consoles libctru.
- Saída de diagnóstico nas duas telas.
- Leitura de D-Pad, Circle Pad, touchscreen e botões.
- Loop principal do aplicativo e encerramento por START.

## O que não valida

- Não executa código PSP/MIPS.
- Não carrega os arquivos do jogo.
- Não é uma cena 2D/3D renderizada por Citro2D/Citro3D.
- Não é uma versão jogável de Ben 10.

## Build

Requer devkitPro/devkitARM e o pacote `3ds-dev`.

```sh
make clean
make
```

Gera `ben10_3ds_test.3dsx` e `ben10_3ds_test.elf`.

A compilação automatizada ocorre em [build-3ds-test.yml](../.github/workflows/build-3ds-test.yml). Baixe o artifact `ben10-3ds-native-test` na aba Actions.

## Teste

Copie o `.3dsx` para `sd:/3ds/` e abra pelo Homebrew Launcher. Registre separadamente o resultado em Azahar e em hardware físico.
