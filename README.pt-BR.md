# Digital Blue Layers

[English](README.md) · **Português (Brasil)**

Um mostrador digital limpo para Pebble, sobre um wallpaper de camadas azuis. Publicado pela primeira
vez em 2016 e agora refeito para as 7 plataformas Pebble.

<p>
  <img src="developer_dashboard/v2025/screenshots/basalt%20-%20Time.png" alt="Pebble Time" height="168">
  <img src="developer_dashboard/v2025/screenshots/aplite%20-%20Classic.png" alt="Pebble Classic, preto e branco" height="168">
  <img src="developer_dashboard/v2025/screenshots/emery%20-%20Time%202.png" alt="Pebble Time 2" height="168">
  <img src="developer_dashboard/v2025/screenshots/gabbro%20-%20Round%202.png" alt="Pebble Round 2" height="168">
</p>

**[Baixe na Pebble Appstore](https://apps.repebble.com/5778658266202a65ab000225)**

## Recursos

- Hora em formato 12h ou 24h, conforme a configuração do relógio
- Data com dia da semana, dia e mês
- Ícone de Bluetooth e vibração quando o celular fica 60 segundos desconectado, para que quedas
  rápidas não incomodem
- O relógio sobe para continuar visível acima do Timeline Quick View
- Atualiza uma vez por minuto para economizar bateria

## Plataformas

| Plataforma | Relógio | Tela | Cor |
|------------|---------|------|-----|
| aplite | Pebble Classic | 144×168 | Preto e branco |
| basalt | Pebble Time | 144×168 | 64 cores |
| chalk | Pebble Time Round | 180×180, redonda | 64 cores |
| diorite | Pebble 2 | 144×168 | Preto e branco |
| flint | Pebble 2 Duo | 144×168 | Preto e branco |
| emery | Pebble Time 2 | 200×228 | 64 cores |
| gabbro | Pebble Round 2 | 260×260, redonda | 64 cores |

O aplite não tem Timeline Quick View, então nele o relógio nunca se move.

## Compilar e executar

É preciso ter o [Pebble SDK](https://developer.repebble.com/sdk/).

```bash
pebble build
pebble install --emulator emery
```

O app é gerado em `build/Pebble-Digital-Blue-Layers.pbw`. Para capturar todas as plataformas de uma
vez em `screenshots/`:

```bash
pebble screenshot --all-platforms --no-open
```

## Estrutura do projeto

```
package.json            # metadados do app e qual fundo vai para cada plataforma
wscript                 # script de build padrão do Pebble SDK
src/c/main.c            # a watchface inteira
resources/images/       # fundos usados no build, um por tipo de tela
assets/                 # wallpaper de origem, seus recortes e a paleta de 64 cores do Pebble
developer_dashboard/    # material da loja: v2016 (original) e v2025 (esta versão)
```

## Como foi refeito

O código-fonte de 2016 foi perdido. Esta versão foi refeita a partir das capturas de tela da loja
e do wallpaper de origem.

- **Fundos:** basalt e chalk usam as imagens de 2016. Emery e gabbro são recortes novos da mesma área
  do wallpaper, espelhados como os originais e com dithering para a paleta de 64 cores do Pebble.
- **Telas em preto e branco:** o fundo usa dithering Floyd–Steinberg de 1 bit, com um painel preto
  sólido atrás do relógio para facilitar a leitura, como na versão de 2016.
- **Fontes:** só as que já vêm no relógio, Leco para a hora e Gothic Bold para a data.
- **Mesmo app:** mantém o UUID de 2016, então é instalado como atualização do original.

## Créditos

Feito por Fabio PhMS.
