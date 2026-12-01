# Cinco pilares do runtime PSP: incremento inicial

Este incremento adiciona fundações portáveis. Não declara o jogo inicializável nem compatibilidade total com Ben 10.

## 1. Imports e NIDs
O registro usa a chave exata biblioteca + NID. Códigos de syscall são associados explicitamente, únicos e limitados aos 20 bits da instrução Allegrex. Imports desconhecidos, colisões e handlers ausentes falham fechados. O catálogo global de nomes NID continua sendo metadado de descoberta, nunca uma implementação automática.

## 2. Ponte HLE
ImportResolver::attach(PspMachine&) conecta a tabela explícita ao callback de syscall existente. Argumentos são lidos de a0-a3. Argumentos adicionais na stack ainda não são lidos por esta ponte.; o retorno vai para v0. Serviços bloqueantes, callbacks PSP e continuações do scheduler exigem contexto unificado e não podem ser simulados por chamadas síncronas.

## 3. Threads
ThreadScheduler implementa ciclo cooperativo de criação, início, saída, suspensão, retomada, sleep/wakeup, prioridade e round-robin determinístico entre prioridades iguais. Ainda faltam contextos completos de registradores, troca real de CPU, callbacks, semáforos, event flags, alarmes, filas de espera e alocação de stacks PSP.

## 4. VFPU
Vfpu fornece banco de 128 registradores e operações vetoriais de 1 a 4 lanes: soma, multiplicação, escala e produto escalar, com proteção de limites e escrita temporária para operações sobrepostas. Não é decodificador VFPU: faltam opcodes Allegrex, swizzles, prefixes S/T/D, matrizes, saturação e semântica exata de NaN/denormals.

## 5. Renderer GE
GeRendererBridge valida primitivas já decodificadas (pontos, linhas, triângulos, strips e fans), preserva posição, UV e RGBA e oferece mapeamento de viewport PSP para destino. Não substitui o parser de display lists nem o backend Citro3D/PICA200. Texturas/CLUT, blending, depth, culling, clipping, iluminação e submissão GPU continuam pendentes.

## Testes
O CTest adicional verifica resolução exata de imports, colisões, ABI de registradores, transições do scheduler, aritmética VFPU, validação de primitivas e mapeamento do viewport. Testes host destes contratos isolados não provam compatibilidade com o jogo.
