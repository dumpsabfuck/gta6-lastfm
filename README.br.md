<div align="center">

<img src="images/icon.png" width="128" alt="">

# GTA VI Last.fm <br>

[![license](https://img.shields.io/badge/license-MIT-BA0000?labelColor=222224)](LICENSE)
![gta vi](https://img.shields.io/badge/GTA%20VI-1.0.2.1-BA0000?labelColor=222224)
[![vise](https://img.shields.io/badge/VISE-0.9.5%2B-BA0000?labelColor=222224)](https://github.com/letilav0/VISE)
[![downloads](https://img.shields.io/github/downloads/dumpsabfuck/gta6-lastfm/total?color=BA0000&labelColor=222224)](https://github.com/dumpsabfuck/gta6-lastfm/releases) <br>
![documentation](https://img.shields.io/badge/Documentation-222224)
[![english](https://img.shields.io/badge/-English-F0F0F0)](README.md)
[![português](https://img.shields.io/badge/-Português%20Brasileiro-F0F0F0)](README.br.md)

Faça scrobble das músicas que você ouve no GTA VI: no carro, no fone ou num rádio por perto! <br>
Conecte sua conta e mude as opções num app no celular do jogo <br>
Quando uma música começa, ela aparece por alguns segundos no lugar do banco, e com a setinha aparece embaixo do dinheiro. O rádio mostra quantos scrobbles você tem dela :)

<img src="images/app.br.png" width="300" alt="O app com uma música tocando: 51 scrobbles nesta música">
<img src="images/app-signed-out.br.png" width="300" alt="O app antes de conectar uma conta">

</div>
<br>

## Instalação

1. Instale o [VISE](https://github.com/letilav0/VISE#install-30-seconds) 0.9.5 ou mais novo
2. Baixe o [gta6-lastfm.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm.zip)
3. Extraia na pasta onde está o VISE (a que tem o `vise.ini`). Deve ficar mais ou menos assim:

   ```
   📂 pasta do seu jogo
   ├── vise.ini
   ├── 📂 packages
   │   └── 📂 lastfm
   ├── 📂 plugins
   └── 📂 scripts
   ```

4. Abra o jogo, pegue o celular e entre no app do Last.fm
5. Escolha `Conectar conta` e aprove no navegador que abrir
6. Agora é só ligar um rádio: no carro, no fone ou perto de você :)

Pra atualizar, extraia o ZIP novo por cima do antigo. Sua conta e suas opções continuam lá.

### Linux

1. Instale o PengVIn 0.3.1 ou mais novo, e o `curl`, o `xdg-utils` e o `g++` da sua distro
2. No launcher do PengVIn, abra `Mods`, escolha a sua pasta de mods e instale o VISE em `Browse`. Tem que ser esse, do [pengvin-community-mods](https://git.gtahub.st/pengvin-community/pengvin-community-mods)
3. Baixe o [gta6-lastfm-linux.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm-linux.zip) e extraia na mesma pasta
4. De volta em `Mods`, ligue o Last.fm, e o VISE se estiver desligado
5. Continue do passo 4 aí de cima :)

## Desinstalação

Apague a pasta `packages/lastfm`. Pra apagar também a sua conta e as suas opções, apague `lastfm` e `lastfm.json` em `scripts/.data`.

No Linux, apague a pasta `lastfm` na sua pasta de mods. Pra apagar também a sua conta e as suas opções, apague `.pengvin/data/lastfm` e `.pengvin/data/vise/scripts/.data/lastfm.json` nela.

## Dúvidas

<details>
    <summary>
        <strong>Quando uma música conta?</strong>
    </summary>

A regra é a do próprio Last.fm: a música precisa ter mais de 30 segundos, e você precisa ouvir metade dela ou 4 minutos, o que vier primeiro. Só conta o que o seu personagem ouve, no rádio do carro, no fone ou num rádio por perto. Se você se afastar, a contagem para. Se voltar na mesma música, ela continua de onde parou.

No app, dá pra escolher o que conta: o rádio do carro, o fone e os rádios por perto.

</details>

<details>
    <summary>
        <strong>Funciona com mods que adicionam estações?</strong>
    </summary>

Sim, mas elas só contam se você ligar `Incluir rádios de mods` no app. Se o mod toca o seu Spotify, e o Spotify já faz scrobble sozinho, deixe desligado, senão cada música conta duas vezes.

Mods que trocam as músicas das estações do próprio jogo sempre contam, porque não dá pra diferenciar das originais.

</details>

<details>
    <summary>
        <strong>E se eu ficar sem internet?</strong>
    </summary>

As músicas ficam guardadas no seu PC e são enviadas quando a internet voltar, mesmo se você fechar o jogo. O Last.fm só aceita músicas das últimas duas semanas.

</details>

<details>
    <summary>
        <strong>Onde fica a minha conta?</strong>
    </summary>

Em `scripts/.data/lastfm`. O mod nunca vê sua senha, só uma chave que o Last.fm entrega, guardada com a criptografia do seu usuário do Windows.

No Linux, fica em `.pengvin/data/lastfm/account`, na sua pasta de mods, e a chave **não é criptografada**: só o seu usuário abre o arquivo, mas qualquer programa que você rodar consegue ler.

Você também pode tirar o acesso [no Last.fm](https://www.last.fm/settings/applications).

</details>

<details>
    <summary>
        <strong>Dá pra mudar o idioma?</strong>
    </summary>

O mod usa o idioma do jogo. O app fica em inglês quando o jogo está em chinês, japonês ou coreano, mas o rádio e os avisos são traduzidos.

Pra corrigir um texto, edite os arquivos em [`i18n`](package/scripts/lib/i18n). Pra adicionar um idioma, copie o `en.luau`, traduza e coloque na lista do [`language.luau`](package/scripts/lib/language.luau).

</details>

<details>
    <summary>
        <strong>Como eu compilo?</strong>
    </summary>

Você vai precisar do Visual Studio 2022 com C++, do CMake 3.25, do Python 3 e de uma [chave da API do Last.fm](https://www.last.fm/api/account/create):

```powershell
$env:LASTFM_API_KEY = "sua chave"
$env:LASTFM_API_SECRET = "seu segredo"
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
cmake --install build --config Release --prefix "{CAMINHO_DA_PASTA_DO_JOGO}"
```

No Linux, você vai precisar do GCC 14, do CMake 3.25 e da mesma chave:

```sh
export LASTFM_API_KEY="sua chave"
export LASTFM_API_SECRET="seu segredo"
cmake -S . -B build
cmake --build build
ctest --test-dir build
cmake --install build --prefix "{CAMINHO_DA_PASTA_DE_MODS}"
```

</details>

<details>
    <summary>
        <strong>Como isso funciona por dentro?</strong>
    </summary>

Os scripts em `package/scripts` desenham o que você vê. Uma vez por segundo, eles perguntam ao jogo o que está tocando e mandam pro plugin feito com o código em `src`:

- O `listener.cpp` transforma essas amostras em reproduções, seguindo o relógio da própria música, então música pausada não conta.
- O `catalog.cpp` acha cada música no Last.fm. O jogo escreve "TRAVIS SCOTT FT. PLAYBOI CARTI", e o Last.fm guarda a música num artista só, com ou sem o convidado no título. Vale a versão com mais ouvintes.
- O `scrobbler.cpp` envia as reproduções. O `worker.cpp` roda ele numa thread separada, então a internet nunca trava o jogo.
- O `world_radio.cpp` acha as caixas de som, os rádios e os carros tocando perto do seu personagem.
- O `money_hud.cpp` acha o dinheiro na HUD, e o `hud_letters.cpp` desenha as letras da linha embaixo dele com a fonte do seu próprio jogo.
- Só o `game.cpp`, o `money_hud.cpp` e o `world_radio.cpp` têm endereços do jogo. Numa versão que eles não conhecem, o plugin não carrega e o mod fica quieto.
- `src/windows` e `src/linux` têm o que cada sistema faz do seu jeito. No Linux, o jogo não tem internet, então o plugin manda tudo pelo `curl`. Ele também desenha a linha na HUD, porque lá os scripts não rodam em todo quadro.

</details>

## Agradecimentos

- [VISE](https://github.com/letilav0/VISE), onde o mod roda.
- [phone-kit](https://github.com/dazacode/phone-kit), vise-trailer e Palmshift, por descobrirem como desenhar no celular do jogo.
- [Roboto](https://github.com/googlefonts/roboto-2), a fonte do app e das letras que a fonte do jogo não tem.
- [JSON for Modern C++](https://github.com/nlohmann/json) e [doctest](https://github.com/doctest/doctest).

## Aviso

Esse é um projeto independente, sem nenhuma ligação com o Last.fm, a Rockstar Games ou a Take-Two Interactive, e nenhum deles apoia ou patrocina o mod. Esse repositório não tem arquivos do jogo. Grand Theft Auto é marca da Take-Two Interactive, e Last.fm e o logo são marcas da Last.fm Ltd. A [licença MIT](LICENSE) vale pro código, não pras marcas. A biblioteca do Linux é compilada com um arquivo do PengVIn, então ela como um todo está sob a [GPL, versão 3 ou posterior](src/linux/licenses/pengvin.txt).
