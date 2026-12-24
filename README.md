# PShot — Perspicio Screenshot

Captura e edição rápida de tela do **Perspicio OS**. Sétimo aplicativo nativo do sistema:
C++17, Qt 6, QML, CMake e **Perspicio UI**. Licença **MIT**.

![Seleção](docs/images/pshot-selecao.png)

## Como funciona

1. Execute `pshot` (ou aperte **Print Screen**, depois de configurar o atalho, veja abaixo).
2. A tela é capturada e congelada. A seleção começa com **tudo**.
3. Arraste as **bordas/alças** para redimensionar, o **meio** para mover, ou arraste **fora**
   (ou em qualquer lugar, enquanto tudo está selecionado) para fazer uma seleção nova.
   As dimensões aparecem em **pixels reais** no canto da seleção.
4. Na barra flutuante: **Copiar**, **Salvar**, **Salvar como**, **Editar** (lápis) e **Cancelar**.
   Ao copiar ou salvar, o PShot fecha e você volta à área de trabalho.

A imagem exportada nunca contém as barras, a moldura, as alças ou o escurecimento: ela é
recortada da captura congelada (com as alterações), não da tela.

### Edição (lápis)

Recorte · desenho livre · seta · retângulo · elipse · texto · marca-texto · pixelização ·
**ocultação opaca** · cor e espessura · desfazer e refazer.

![Edição](docs/images/pshot-edicao.png)

- **Ocultar** pinta uma tarja **preta 100% opaca** que **substitui os pixels** na imagem
  exportada (não é uma camada por cima). Pixels cobertos só em parte também viram preto.
  Para informações confidenciais, prefira a ocultação à pixelização.
- **Texto:** clique, digite, **Enter** confirma (Shift+Enter quebra a linha), **Esc** descarta.
- **Recorte:** liga de novo as alças da seleção, sem perder as alterações.
- A cor e a espessura escolhidas ficam guardadas para a próxima captura.

### Atalhos

| Tecla | Ação |
|---|---|
| Ctrl+C (ou Enter) | Copiar e fechar |
| Ctrl+S | Salvar em `Imagens/Capturas de tela` e fechar |
| Ctrl+Shift+S | Salvar como (PNG, JPEG ou WebP) |
| Ctrl+Z / Ctrl+Shift+Z (ou Ctrl+Y) | Desfazer / refazer |
| Esc | Cancelar |
| Setas / Shift+setas | Mover a seleção 1 px / 10 px |
| Alt+setas | Mudar o tamanho da seleção |

## Instalar (Debian 13)

O PShot usa o Perspicio UI. Instale primeiro o `qml6-module-perspicio-ui`, depois:

```sh
./build-deb.sh
sudo apt install ../pshot_0.1.2_amd64.deb
```

Só para compilar e rodar os testes, sem instalar: `./build.sh`.

### Tecla Print Screen

O PShot **não** toma o atalho do Spectacle sozinho, não desinstala o Spectacle e não muda
outros aplicativos. Para usar a tecla Print:

1. **Configurações do sistema › Teclado › Atalhos**.
2. Em **Spectacle**, remova a tecla **Print** de "Capturar a área retangular"/"Iniciar o
   Spectacle" (ou do atalho que estiver usando).
3. **Adicionar novo › Aplicativo › PShot** e defina a tecla **Print**.

Para voltar ao Spectacle, faça o caminho inverso.

## Captura no KDE Plasma / Wayland

O Wayland não deixa programas lerem a tela livremente; o PShot respeita isso e usa só
caminhos autorizados, nesta ordem:

1. **KWin ScreenShot2** (`org.kde.KWin.ScreenShot2`, D-Bus): a mesma interface que o Spectacle
   usa, sem diálogo. É uma interface **restrita**: o KWin só atende o programa cujo `.desktop`
   instalado declara `X-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2` e cujo
   `Exec=` é o caminho exato do executável. Por isso o `.desktop` usa `Exec=/usr/bin/pshot`
   e a autorização só vale com o **pacote instalado**.
2. **Portal XDG** (`org.freedesktop.portal.Screenshot`): se o KWin recusar (por exemplo,
   rodando de `build/`). O KDE pode pedir permissão na primeira vez. O arquivo temporário que
   o portal cria é apagado logo depois de lido.
3. **X11:** leitura direta da tela, numa sessão X11.

A captura cobre **todos os monitores** (uma janela de sobreposição por monitor) em
**resolução nativa** (HiDPI): a seleção e a imagem exportada usam os pixels reais.

## Privacidade e recursos

- Funciona 100% offline; sem telemetria, sem rede, sem serviços externos.
- Nenhuma captura é gravada em disco sem você pedir (Salvar / Salvar como).
- Configurações locais em `~/.config/Perspicio/PShot.conf` (padrões XDG): pasta e formato do
  salvar rápido, qualidade JPEG/WebP, última cor e espessura. Nada de imagens.
- **Área de transferência:** no Linux quem copia é quem entrega a imagem quando outro programa
  cola. Ao copiar, a interface fecha e libera tudo; um processo mínimo do próprio PShot
  (`pshot --hold-clipboard`, ~34 MB medidos, sem janelas nem QML) recebe o PNG pela memória
  (memfd, nada vai para o disco), guarda a imagem e **sai sozinho** quando outra coisa é
  copiada. Existe **no máximo um** desses processos (nome `pshot-clipboard`): a cada cópia
  nova, o anterior é encerrado. O Klipper, se estiver ativo, também guarda a imagem no histórico dele.

## Estrutura

```text
src/core/   captura (KWin, portal, X11), alterações, exportação, área de transferência, preferências
src/app/    Session: ponte entre o núcleo e o QML
src/ui/     imagem congelada, ícones SVG coloridos pelo tema, prévia do desenho
qml/        sobreposição, moldura, barras flutuantes, cor/espessura, texto
assets/     ícone do aplicativo e ícones das ferramentas (SVG)
tests/      testes automáticos (Qt Test)
docs/       página de manual, relatório e capturas da interface
debian/     empacotamento
```

## Licença

MIT — veja `LICENSE`. Dependências: Qt 6 (LGPLv3), KF6 GuiAddons (LGPL), Perspicio UI (MIT).
