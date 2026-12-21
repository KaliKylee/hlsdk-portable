# Half-Nuked -> hlsdk-portable (Xash3D FWGS)

Merge das mudanças do mod Half-Nuked (gamedir `halfnuked`) no FWGS/hlsdk-portable.

## Base
- hlsdk-portable `master` @ b562490 (2026-11-22).
- `freevgui/` é um submódulo (`.gitmodules` igual ao do hlsdk-portable) fixado em FWGS/freevgui @ 73bfb46, o commit que o hlsdk-portable usa. Não atualize para o HEAD: ele não bate com os headers do engine deste SDK e quebra o build. Clone com `git clone --recurse-submodules`; num clone já feito, `git submodule update --init`.
- O mod vem do SDK da Valve de 2019 (commit c7240b9): 3.851 linhas adicionadas e 1.554 removidas em 57 arquivos de código. Isso foi aplicado por cima do hlsdk-portable.

## Regra usada no merge
- Gameplay do mod vence: armas, ammo, kevlar, chute, taunts, sons duke, monstros, HUD.
- Infraestrutura do hlsdk-portable vence: assinaturas de API, `const char*`, EHANDLE nos foguetes, guards, 64-bit, input mobile.
- Arquivos usados inteiros do mod por serem reescritas completas: `dlls/satchel.cpp` (pipebomb) e `dlls/tripmine.cpp` (CTripmineGrenadeOLD / monster_tripmine_duke). Ficaram de fora deles os ajustes do hlsdk-portable para o satchel novo (SATCHEL_OLD_BEHAVIOUR) e para o tripmine (`pev->body = 0` no WeaponIdle, `DestroyItem()`).
- `dlls/rpg.cpp`: resolvido trecho a trecho a favor do mod (RPG e Devastator).
- Glock: o mod alterava `dlls/wpn_shared/hl_wpn_glock.cpp`, que não existe no hlsdk-portable; as mudanças foram para `dlls/glock.cpp`.
- A shotgun manteve o som de "pump" do hlsdk-portable (`ItemPostFrame`), que o mod tinha removido.

## Ajustes para compilar
- `items.cpp`: `min` -> `Q_min`.
- `crowbar.cpp`: `RemovePlayerItem(this)` -> `RemovePlayerItem(this, false)` (assinatura nova).
- `crossbow.cpp`, `egon.cpp`, `gauss.cpp`: `LINK_ENTITY_TO_CLASS` de `ammo_crossbow`, `ammo_egonclip` e `ammo_gaussclip` comentados, como no mod (o `rpg.cpp` do mod já define esses nomes).
- `common/const.h`: `kRenderFxShrinked` no fim do enum, mais os defines de taunt.
- `satchel.cpp`: `abs()` em float trocado por `fabs()` (ambíguo no MSVC; o build do Windows falhou por isso).
- `mod_options.txt`: `GAMEDIR=halfnuked`, então o install do CMake cai em `halfnuked/dlls` e `halfnuked/cl_dlls`.

## Não portado
- `cl_dll/inputw32.cpp` (mudanças de SDL do mod). O hlsdk-portable usa `input_xash3d.cpp` / `input_goldsource.cpp`; no Android isso não é usado.
- `projects/vs2010`, `linux/`, `utils/` e as libs prontas do zip original (vgui.so, SDL2, .dylib, .lib).

## O que foi testado
- Linux x86_64, g++, CMake `-D64BIT=ON`: `hl_amd64.so` e `client_amd64.so` compilam, carregam com `dlopen(RTLD_NOW)` sem símbolo faltando, e as entidades do mod estão exportadas (weapon_kick, weapon_intro, weapon_pistol, weapon_9mmhandgun, weapon_crowbar_hl, ammo_devastatorclip, item_kevlar, item_usedkevlar, item_duke, monster_tripmine_duke, monster_gargantua_emperor, blasterprojectile, garg_rocket).
- GitHub Actions (commit 2cd063a): `build` passou em Linux gcc e clang (32-bit, steam runtime), Windows x86 e x64; `android` passou com o NDK 26, gerando as libs de arm64-v8a e armeabi-v7a e o APK assinado.
- NÃO testado: rodar dentro do Xash3D FWGS num aparelho (entrar no jogo, efeito de encolher, etc.).

## Android (libs ARM + APK launcher)
Workflow: `.github/workflows/android.yml`. Roda a cada push na `main`, em tags `v*` e manualmente (Actions > android > Run workflow; dá para trocar a lista de ABIs).
- **APK universal ARM** (`Half-Nuked.apk`): arm64-v8a + armeabi-v7a no mesmo APK. Pacote `su.xash.halfnuked`, nome "Half Nuked", versão `v0.6b` (o app mostra a mesma versão na tela inicial).
- **Libs soltas** (artifact `Half-Nuked-android-libs`): `<abi>/libhl_android_<arch>.so` (servidor) e `<abi>/libclient_android_<arch>.so` (cliente), para montar seu próprio APK.
- O APK é um launcher com tela própria (mesmo layout do seu outro port): botão PLAY, argumentos de inicialização (padrão `-console -log`), aba Downloads, links de GitHub/YouTube/Discord, apoio e idioma PT/EN/ES. O PLAY abre o app do Xash3D FWGS (`su.xash.engine`, ou o `.test`) com `gamedir=halfnuked` e `gamelibdir` apontando para as libs do próprio APK. Se o engine não estiver instalado, avisa e abre a página de download dele.
- Cores: fundo cinza e amarelo apagado nos botões (constantes `BG`, `PANEL`, `ACCENT`, `ACCENT_DARK`, `SOFT` e `EDGE` no começo de `MainActivity.java`).
- Aba Downloads: baixa e extrai em `/storage/emulated/0/xash` o `valve.zip` (Half-Life) e o `halfnuked.zip` (mod, link do Dropbox em `URL_HALFNUKED`). O zip do mod precisa ter a pasta `halfnuked` na raiz; é com esse nome que o launcher detecta a instalação e abre o jogo.
- Permissões: internet e acesso a todos os arquivos (`MANAGE_EXTERNAL_STORAGE`), só pedido quando você toca em baixar. Elas existem por causa da aba Downloads.
- Fonte do launcher: `android/` (Gradle + CMake do NDK). Para compilar mais ABIs: `-Pabis=arm64-v8a,armeabi-v7a,x86_64`.
- Tag `v1.0` (por exemplo) cria um Release com o APK e o zip das libs.
- O workflow roda nas branches `main` e `halfnuked`.
- Logs de jogo e de crash: veja `HNUKED_LOGS.md`. O artefato `Half-Nuked-libs-symbols` traz as libs sem strip para resolver os endereços.

### Assinatura do APK
- Sem configuração, cada build usa uma chave descartável gerada na hora. O APK instala, mas um build novo tem assinatura diferente: desinstale o anterior antes de instalar (os dados do jogo ficam na pasta do engine, não se perdem).
- Para manter a mesma chave entre builds, crie estes secrets em Settings > Secrets and variables > Actions: `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS` e, se for diferente da senha do keystore, `ANDROID_KEY_PASSWORD`.
- Nunca coloque o keystore no repositório. As libs do APK são carregadas dentro do processo do engine, então quem consegue assinar um APK com o mesmo pacote roda código lá.

### Para jogar
1. Instalar o Xash3D FWGS (APK `continuous` em https://github.com/FWGS/xash3d-fwgs/releases/tag/continuous).
2. Instalar `Half-Nuked.apk`.
3. Abrir "Half Nuked", tocar em Downloads e baixar os dois pacotes (Half-Life e Half Nuked). Se preferir, coloque as pastas `valve` e `halfnuked` à mão na pasta de dados do engine.
4. Tocar em PLAY.
- Se o `liblist.gam` do mod usar outro nome de `gamedll` que não `hl`, ajuste `SERVER_LIBRARY_NAME` em `mod_options.txt` para bater.

## Para rodar
- Faltam os assets do mod (modelos, sons, sprites, mapas, eventos .sc, `liblist.gam`, `skill_duke.cfg`). Pegue do release do mod, na pasta `halfnuked`.
- Alguns sons têm maiúsculas no caminho (`player/duke/DSCREM04.wav`); o Android diferencia maiúsculas.
- Conferir no aparelho: efeito de encolher (`kRenderFxShrinked`, em `cl_dll/StudioModelRenderer.cpp`, via `HUD_GetStudioModelInterface`).
