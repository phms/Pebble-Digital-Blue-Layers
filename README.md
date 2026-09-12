# Digital Blue Layers

Recriação (2025) da watchface **Digital Blue Layers**, publicada originalmente em 2016
para Pebble. O código-fonte de 2016 foi perdido; esta versão foi reconstruída a partir
das screenshots e da imagem matriz do wallpaper.

Mostrador digital limpo sobre um wallpaper de camadas azuis:

- Hora em formato 24/12 (segue a configuração do relógio) na fonte **Leco**
- Data (`Dia 00 Mês`) na fonte **Gothic 14 Bold**
- Vibra quando o Bluetooth desconecta (e exibe um ícone de Bluetooth enquanto desconectado)

## Plataformas

Compila para as 7 plataformas do SDK atual:

| Plataforma | Modelo | Tela | Cor |
|-----------|--------|------|-----|
| aplite | Pebble Classic | 144×168 | P&B |
| basalt | Pebble Time | 144×168 | 64 cores |
| chalk | Pebble Time Round | 180×180 (redonda) | 64 cores |
| diorite | Pebble 2 | 144×168 | P&B |
| flint | Core 2 Duo | 144×168 | P&B |
| emery | Pebble Time 2 | 200×228 | 64 cores |
| gabbro | Core / Round 2 | 260×260 (redonda) | 64 cores |

Os wallpapers de **basalt** e **chalk** são os originais de 2016. Os de **emery** e
**gabbro** foram recriados a partir de `assets/original.jpg` (a matriz), recortando a mesma
região dos originais (espelhada horizontalmente) e adaptando para as telas maiores. Nas
telas P&B, o fundo é ditherizado (Floyd–Steinberg) e um painel preto é desenhado atrás do
relógio para legibilidade — como na versão classic de 2016.

## Estrutura

```
package.json            # metadados + recursos por plataforma
wscript                 # build padrão do SDK
src/c/main.c            # a watchface
resources/images/       # backgrounds por resolução (bg_144, bg_bw, bg_chalk, bg_emery, bg_gabbro)
assets/                 # matriz, wallpapers e paleta de 64 cores
developer_dashboard/    # v2016 (original) e v2025 (recriação: screenshots + ícones)
```

## Compilar e testar

Requer o [Pebble SDK](https://developer.repebble.com/sdk/).

```bash
pebble build
pebble install --emulator emery
pebble screenshot --no-open --emulator emery screenshot.png
```

O `.pbw` final fica em `build/Pebble-Digital-Blue-Layers.pbw`.

## Créditos

Autor: Fabio PhMS · UUID mantido da versão original (`5b6a8881-…`).
