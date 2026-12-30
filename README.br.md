<div align="center">

<img src="images/icon.png" width="128" alt="">

# GTA VI Last.fm <br>

[![license](https://img.shields.io/badge/license-MIT-BA0000?labelColor=222224)](LICENSE)
![gta vi](https://img.shields.io/badge/GTA%20VI-1.0.2.1-BA0000?labelColor=222224)
[![vise](https://img.shields.io/badge/VISE-1.0.0%2B-BA0000?labelColor=222224)](https://github.com/letilav0/VISE)
[![downloads](https://img.shields.io/github/downloads/dumpsabfuck/gta6-lastfm/total?color=BA0000&labelColor=222224)](https://github.com/dumpsabfuck/gta6-lastfm/releases) <br>
![documentation](https://img.shields.io/badge/Documentation-222224)
[![english](https://img.shields.io/badge/-English-F0F0F0)](README.md)
[![português](https://img.shields.io/badge/-Português%20Brasileiro-F0F0F0)](README.br.md)

Scrobble as músicas que você ouve no GTA VI: no carro, no fone ou num rádio por perto! <br>
Conecte sua conta e mude as opções no app do Last.fm, no celular do jogo <br>
A música aparece na tela quando começa, e o menu do rádio mostra quantos scrobbles você tem dela :)

<img src="images/app.br.png" width="300" alt="O app do Last.fm com uma música tocando e 51 scrobbles dela">
<img src="images/app-signed-out.br.png" width="300" alt="O app do Last.fm antes de conectar a conta">

</div>
<br>

## Instalação

### Windows

1. Instale o [VISE](https://github.com/letilav0/VISE#install-30-seconds) 1.0.0 ou mais novo
2. Baixe o [gta6-lastfm.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm.zip)
3. Extraia na pasta do jogo, onde está o `vise.ini`. Deve ficar mais ou menos assim:

   ```
   📂 pasta do seu jogo
   ├── vise.ini
   ├── 📂 packages
   │   └── 📂 lastfm
   ├── 📂 plugins
   │   └── lastfm-lock.asi
   └── 📂 scripts
   ```

4. Abra o jogo, pegue o celular e entre no app do Last.fm
5. Escolha `Conectar last.fm` e aprove no navegador do PC
6. Agora é só ligar o rádio e curtir :)

### Linux

1. Instale o PengVIn 0.3.1 ou mais novo
2. Instale também o `curl`, o `xdg-utils` e o `g++`, pela sua distro
3. No launcher do PengVIn, abra `Mods` e escolha a sua pasta de mods
4. Em `Browse`, instale o VISE do [pengvin-community-mods](https://git.gtahub.st/pengvin-community/pengvin-community-mods) (tem que ser o de lá)
5. Baixe o [gta6-lastfm-linux.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm-linux.zip) e extraia na pasta de mods
6. Volte em `Mods` e deixe o VISE e o Last.fm ligados
7. Abra o jogo, pegue o celular e entre no app do Last.fm
8. Escolha `Conectar last.fm` e aprove no navegador do PC
9. Agora é só ligar o rádio e curtir :)

### Atualização

Quando o jogo abre, o mod pergunta ao GitHub se saiu uma versão nova. Se saiu, o app avisa: <br>
escolha `Nova atualização disponível` e a página de download abre no navegador do PC.

Depois, feche o jogo e extraia o ZIP novo por cima do antigo. Você não perde o login nem as opções.

## O app

Antes de conectar, o app explica o que é o Last.fm e o que é scrobblar. Depois, ele tem quatro telas:

- Início: a música que está tocando, seus scrobbles dela, uma barra que enche até a hora do scrobble e um botão pra cada uma das outras telas. No Windows, a capa do álbum também aparece.
- `Scrobblar`: o que conta, entre `Rádio do carro`, `Fone`, `Rádios por perto` e `Incluir rádios piratas`.
- `Avisos na tela`: `Quando a música começa` e `Quando vai pro last.fm`, com uma prévia de como cada um aparece no jogo.
- `Conta`: seu nome no Last.fm e `Sair da conta`. No Windows, a sua foto também aparece no app, e um GIF se mexe, se não for grande demais.

Com `Rádios por perto` ligado, mova pra esquerda ou pra direita embaixo dele pra escolher quais rádios contam:

- `Todos`: até os mais baixinhos. É o padrão.
- `Perto`: só os que você ouve bem.
- `Do lado`: só os que estão do seu lado.

## Desinstalação

No Windows, apague a pasta `packages/lastfm` e o `plugins/lastfm-lock.asi`. Pra apagar também o login, as opções e as capas guardadas:

- `scripts/.data/lastfm`
- `scripts/.data/lastfm.json`

No Linux, apague a pasta `lastfm` da sua pasta de mods. Pra apagar também o login e as opções, nessa mesma pasta:

- `.pengvin/data/lastfm`
- `.pengvin/data/vise/scripts/.data/lastfm.json`

## Dúvidas

<details>
    <summary>
        <strong>Quando uma música scrobbla?</strong>
    </summary>

Quando você ouve metade dela ou 4 minutos, o que vier primeiro. <br>
A regra é do próprio Last.fm, e só vale pra músicas com mais de 30 segundos.

Se você sair de perto do rádio e voltar na mesma música, o mod continua de onde parou.

No app, em `Scrobblar`, você escolhe o que conta.

</details>

<details>
    <summary>
        <strong>Onde a música aparece na tela?</strong>
    </summary>

Quando ela começa, o nome fica uns 5 segundos no canto da tela, no lugar do dinheiro. <br>
Pra ver de novo, aperte pra baixo no direcional: ele aparece embaixo do seu dinheiro.

O anel em volta do ícone vai enchendo e se completa quando dá a hora do scrobble.

No menu do rádio, os seus scrobbles da música ficam embaixo do nome do artista.

</details>

<details>
    <summary>
        <strong>Dá pra desligar os avisos?</strong>
    </summary>

Dá, no app, em `Avisos na tela`:

- `Quando a música começa`: o nome da música no canto da tela. Desligado, ele ainda aparece quando você aperta pra baixo no direcional.
- `Quando vai pro last.fm`: o aviso de cada scrobble.

</details>

<details>
    <summary>
        <strong>Funciona com rádios de mods?</strong>
    </summary>

Funciona, é só ligar `Incluir rádios piratas` em `Scrobblar`, no app.

Se o mod toca o seu Spotify e o Spotify já scrobbla sozinho, deixe desligado. <br>
Senão, cada música scrobbla duas vezes.

Se o mod troca as músicas das rádios do próprio jogo, elas scrobblam mesmo com a opção desligada. <br>
É que não dá pra saber quais são as originais.

</details>

<details>
    <summary>
        <strong>E se eu ficar sem internet?</strong>
    </summary>

Os scrobbles ficam guardados no seu PC e são enviados quando a internet voltar. <br>
Se você fechar o jogo antes disso, eles vão na próxima vez que você jogar.

Só não deixe passar de duas semanas, porque o Last.fm não aceita scrobbles tão antigos.

</details>

<details>
    <summary>
        <strong>E se o jogo atualizar?</strong>
    </summary>

O mod só funciona na versão do jogo que está no topo desta página. <br>
Em outra, o app não aparece no celular. Aí é preciso esperar uma versão nova do mod.

</details>

<details>
    <summary>
        <strong>O mod vê a minha senha?</strong>
    </summary>

Não. Você entra pelo site do Last.fm, e o mod só recebe uma chave de acesso.

No Windows, a chave fica em `scripts/.data/lastfm`, criptografada com o seu usuário do Windows.

No Linux, ela fica em `.pengvin/data/lastfm/account`, na sua pasta de mods, e **não é criptografada**. <br>
Só o seu usuário abre o arquivo, mas qualquer programa que você rodar consegue ler.

Pra sair da conta, abra `Conta` no app, escolha `Sair da conta` e aperte de novo pra confirmar. <br>
Pra cortar o acesso do mod, remova ele [nas configurações do Last.fm](https://www.last.fm/settings/applications).

</details>

<details>
    <summary>
        <strong>Dá pra mudar o idioma?</strong>
    </summary>

O mod usa o mesmo idioma do jogo, então é só mudar lá. <br>
Em chinês, japonês e coreano, o app fica em inglês, mas o resto é traduzido.

Achou um erro na tradução? Os textos ficam em [`i18n`](package/scripts/lib/i18n).

Pra adicionar um idioma:

1. Copie o `en.luau` e traduza os textos
2. Em `tags`, coloque os códigos do idioma novo
3. Adicione o arquivo na lista do [`language.luau`](package/scripts/lib/language.luau)

</details>

<details>
    <summary>
        <strong>Como eu compilo?</strong>
    </summary>

Primeiro, crie uma [chave da API do Last.fm](https://www.last.fm/api/account/create).

No Windows, você vai precisar do Visual Studio 2022 com C++, do CMake 3.25 e do Python 3:

```powershell
$env:LASTFM_API_KEY = "sua chave"
$env:LASTFM_API_SECRET = "seu segredo"
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
cmake --install build --config Release --prefix "{CAMINHO_DA_PASTA_DO_JOGO}"
```

No Linux, você vai precisar do GCC 14 e do CMake 3.25:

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
        <strong>Como funciona por dentro?</strong>
    </summary>

Os scripts em `package/scripts` cuidam do que você vê. <br>
A cada segundo, eles avisam o plugin do que está tocando. O código do plugin fica em `src`:

- `listener.cpp`: mede quanto você ouviu de cada música, sem contar o tempo em que ela fica pausada.
- `catalog.cpp`: acha a música no Last.fm. <br>
  O jogo escreve "TRAVIS SCOTT FT. PLAYBOI CARTI", mas lá ela fica num artista só. <br>
  Às vezes, o convidado vai no título. Se tiver mais de uma versão, vale a que tem mais ouvintes.
- `scrobbler.cpp`: envia os scrobbles.
- `worker.cpp`: deixa a internet numa thread separada, pra ela nunca travar o jogo.
- `update.cpp`: pergunta ao GitHub se saiu uma versão nova do mod.
- `photo.cpp`: busca a sua foto no Last.fm e recorta em círculo. Num GIF, faz isso com cada quadro.
- `cover.cpp`: baixa a capa do álbum no Last.fm e guarda as últimas 300 no seu PC, pra não pedir de novo.
- `world_radio.cpp`: acha as caixas de som, os rádios portáteis e os carros perto de você.
- `money_hud.cpp`: acha o dinheiro na tela.
- `font_library.cpp`: pede ao jogo o arquivo com as fontes dele.
- `hud_letters.cpp`: desenha as letras do nome da música e do aviso de scrobble com as fontes do próprio jogo.
- `src/windows` e `src/linux`: o que muda em cada sistema.

Só `font_library.cpp`, `game.cpp`, `money_hud.cpp` e `world_radio.cpp` usam endereços de memória do jogo. <br>
São eles que precisam mudar quando o jogo atualiza.

No Linux, o jogo não acessa a internet, então o plugin envia tudo pelo `curl`. <br>
Lá, ele também desenha a música na tela, porque os scripts não rodam a cada frame.

</details>

## Agradecimentos

- [VISE](https://github.com/letilav0/VISE), que faz o mod rodar.
- [phone-kit](https://github.com/dazacode/phone-kit), vise-trailer e Palmshift, por descobrirem como desenhar no celular do jogo.
- [Roboto](https://github.com/googlefonts/roboto-2), a fonte do app e das letras que faltam na fonte do jogo.
- [JSON for Modern C++](https://github.com/nlohmann/json) e [doctest](https://github.com/doctest/doctest).

## Aviso

Esse é um projeto independente, sem nenhuma ligação com o Last.fm, a Rockstar Games ou a Take-Two Interactive, e nenhum deles apoia ou patrocina o mod. Esse repositório não tem arquivos do jogo. Grand Theft Auto é marca da Take-Two Interactive, e Last.fm e o logo são marcas da Last.fm Ltd.

A [licença MIT](LICENSE) vale pro código, não pras marcas. O plugin do Linux é compilado com um arquivo do PengVIn, então ele inteiro segue a [GPL, versão 3 ou posterior](src/linux/licenses/pengvin.txt).
