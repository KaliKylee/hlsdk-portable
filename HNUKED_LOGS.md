# Logs do Half Nuked (Android)

As libs `libhl_android_*` (servidor) e `libclient_android_*` (cliente) gravam dois arquivos na
pasta de trabalho do Xash, normalmente `/sdcard/xash/` (a mesma do `engine.log`):

- `hnuked_log.txt`   eventos: lib carregada (com arquitetura e data do build), GameDLLInit, mapa
                     (ServerActivate), jogador entrando, cliente iniciando. Passa de 512 KB e é zerado.
- `hnuked_crash.log` relatório de crash: sinal e causa (ex.: "acesso DESALINHADO"), registradores,
                     função e módulo da falha (PC), quem chamou (LR), cadeia de chamadas, varredura da pilha
                     e as **últimas 64 linhas do histórico**: últimas entidades criadas (`spawn monster_...`)
                     e armas pré-carregadas (`precache weapon ...`). Mostra em que ponto do "novo jogo" caiu.

Também sai no logcat com as tags `HNUKED` e `HNUKED_CRASH`.

## Se o jogo cair, mande
1. `hnuked_crash.log`
2. `hnuked_log.txt`
3. `engine.log` (já gerado com `-log`)
4. O modelo do aparelho e se é 32 ou 64 bits.

## Resolver endereços (quem tem as libs com símbolos)
O workflow gera o artefato **Half-Nuked-libs-symbols** (libs sem strip, por arquitetura).
Para cada linha `pc 0000abcd libhl_android_armv7l.so`:

    addr2line -f -C -e Half-Nuked-libs-symbols/armeabi-v7a/libhl_android_armv7l.so 0x0000abcd

Use a lib da MESMA build que o aparelho rodou (confira a data do build no cabeçalho do log).

## Onde está no código
- `dlls/hnuked_log.h` e `dlls/hnuked_crash.cpp`, compilados nas duas libs (servidor e cliente).
- `HNuked_Log()` escreve no arquivo e no histórico; `HNuked_Breadcrumb()` só guarda no histórico (barato).
- Pontos de chamada: GameDLLInit, ServerActivate, ServerDeactivate, ClientPutInServer, spawn de entidades,
  precache de entidades e armas, Initialize e HUD_VidInit do cliente.
- Só ativo em Linux e Android; no Windows as funções são vazias.
