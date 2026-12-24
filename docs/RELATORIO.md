# PShot — Relatório de testes, desempenho e limitações

## 0.1.2 — BUG-001 (processos de retenção acumulados)

**Sintoma (teste físico, KDE Wayland):** três cópias, três processos
`/usr/bin/pshot --hold-clipboard` que nunca encerravam.

**Causa:** o processo de retenção só sai quando percebe que perdeu a área de transferência, e
verificava isso pela presença do tipo interno `application/x-perspicio-pshot` nos dados atuais.
Esse tipo era o mesmo em todas as cópias: quando o PShot copiava de novo, os dados novos
tinham o mesmo tipo, o processo antigo concluía "ainda é meu" e ficava rodando. Não havia
outro limite para a quantidade desses processos.

**Correção:**
1. O tipo interno leva um código aleatório novo a cada cópia; o processo antigo agora percebe a
   cópia nova como perda de posse e sai (avisando uma vez só).
2. Vaga única (`$XDG_RUNTIME_DIR/pshot-clipboard.lock`): o processo novo assume a imagem, encerra
   o anterior (SIGTERM) e trava a vaga; só então avisa a interface, que fecha. Assim o limite de
   um processo vale mesmo se o aviso de mudança não chegar. Só é encerrado um processo com o nome
   `pshot-clipboard` e o mesmo executável (uma captura aberta nunca é encerrada).
3. A mesma regra vale quando o próprio processo da interface guarda a imagem (sem o auxiliar).

Sem serviço permanente: nenhum processo existe antes da primeira cópia, e o único processo de
retenção sai quando outra coisa é copiada.

**Testes (Qt 6.10, Xvfb/X11; sem KDE nem Wayland aqui):**

| Teste | 0.1.1 | 0.1.2 |
|---|---|---|
| `tst_clipboard` (6 casos novos) com o código da 0.1.1 | 4 falhas (reproduz o defeito) | — |
| `tst_clipboard`, 30 repetições | — | 30/30 |
| `tst_clipboard` com os 2 núcleos ocupados, 10 repetições | — | 10/10 |
| Todos os testes (`ctest`, 5 conjuntos) | — | 100% |
| X11 real: 3 cópias pela interface → processos de retenção | — | 1, 1, 1 |
| Colar depois de fechar (imagem da última cópia, 340×280) | — | ok |
| Copiar texto em outro programa → processos de retenção | — | 0 |
| Mesmo fluxo sem o auxiliar (`PSHOT_NO_CLIPBOARD_HELPER=1`) | — | 1, 1, 1 → 0 |
| Cancelar e salvar não deixam processo | — | ok |

**Não testado aqui:** KDE Plasma Wayland com `KSystemClipboard` (o KF6GuiAddons não está
disponível neste ambiente). Para conferir no notebook depois de instalar:

```sh
pgrep -fa -- --hold-clipboard   # depois de 3 cópias: no máximo 1 linha
# copie um texto em qualquer programa e rode de novo: nenhuma linha
```

---

# PShot 0.1.0 — Relatório

## 1. Ambiente usado aqui

- Contêiner Ubuntu 24.04 (2 vCPU, sem GPU), **Qt 6.10.2 (conda-forge)**, Xvfb (X11 virtual).
  Não há acesso aos repositórios do Debian, então **não compilei com o Qt 6.8.2 do Debian 13**
  e **o .deb não foi gerado** (o `debian/` foi conferido gerando o pacote-fonte com
  `dpkg-source -b`). O código não usa nada posterior ao Qt 6.7.
- Perspicio UI 0.1.0 compilado do repositório `PerspicioOS/perspicio-ui`, sem alterações.
- **Sem KDE, KWin, Wayland nem portal XDG** aqui: a captura real foi testada só pelo caminho X11;
  a interface foi testada também com uma imagem no lugar da tela (`PSHOT_CAPTURE_FILE`).
- **KF6GuiAddons não estava disponível**: o código com `KSystemClipboard` (usado no pacote) não
  foi compilado aqui; o teste usou o caminho alternativo com `QClipboard`. A API foi conferida
  na documentação do KDE.
- Mouse e teclado simulados (XTest), resultado conferido por capturas de tela e pela leitura
  da área de transferência com um programa Qt separado.

## 2. Testes automáticos (`ctest`, 4 conjuntos, todos passando)

| Teste | Cobre |
|---|---|
| tst_annotation | ocultação substitui **todos** os pixels (inclusive bordas fracionárias) por preto opaco e nada fora dela; continua após desfazer/refazer; pixelização em blocos lisos; pilha desfazer/refazer; formas vazias ignoradas; cada ferramenta altera a imagem; exportação opaca e recortada |
| tst_export | PNG, JPEG e WebP gravados e relidos; nomes únicos "Captura de tela AAAA-MM-DD HH-MM-SS (2).png"; erro ao gravar em pasta inválida; PNG da área de transferência; preferências |
| tst_capture | dados crus do KWin (stride com enchimento, dados incompletos, formato inválido); conversão HiDPI e dois monitores (inclusive à esquerda, coordenada negativa); captura por arquivo |
| tst_session | começa com tudo selecionado; seleção limitada à imagem e arredondada; tamanhos em HiDPI; editar → exportar → salvar → desfazer → refazer; cor/espessura guardadas; cancelar e liberar |

## 3. Testes na interface (Xvfb 1366×768)

| Teste | Resultado |
|---|---|
| Abrir: captura congelada, tudo selecionado, 1366 × 768, barra na parte de baixo | ok |
| Nova seleção arrastando, área de fora escurecida, rótulo 800 × 510, barra abaixo | ok |
| Redimensionar pela alça (Recorte, no modo de edição): 800 → 550 px | ok |
| Barra de edição; seta, retângulo, tarja, pixelização, marca-texto, desenho livre, texto | ok |
| Cor e espessura (painel), prévia mais grossa ao mudar a espessura, dica de ferramenta | ok |
| Clique fora do painel de cor só fecha o painel (não desenha) | ok (corrigido durante os testes) |
| Ctrl+Z / Ctrl+Shift+Z depois de digitar texto | ok (corrigido: a caixa de texto prendia o foco) |
| Copiar: interface fecha; imagem 800×510 na área de transferência; **tarja 100% preta** | ok |
| Imagem copiada sem moldura, alças, barras ou escurecimento: **idêntica pixel a pixel** ao original (captura X11 real) | ok |
| Imagem continua disponível depois de fechar; processo auxiliar sai quando outra coisa é copiada | ok |
| Ctrl+S: arquivo em `Imagens/Capturas de tela`, PNG 720×440 RGB, processo encerra | ok |
| Ctrl+Shift+S: sobreposição some, diálogo abre; cancelar → sobreposição volta; salvar `circulo.webp` (WebP 250×250) | ok |
| Esc: fecha sem gravar nada | ok |
| HiDPI (escala 2, tela 2732×1536): rótulo e exportação em pixels reais (1580×1000), ícones nítidos, tarja | ok |

## 4. Desempenho (medianas de 7 execuções, captura X11 real, 1366×768)

| | Qt Quick por software | OpenGL (Mesa llvmpipe, sem GPU) |
|---|---|---|
| Do comando ao primeiro quadro da sobreposição | **119 ms** | 293 ms |
| Captura da tela (dentro do processo) | 25 ms | 27 ms |
| Memória com a sobreposição aberta (RSS) | **81 MB** | 200 MB |

- O llvmpipe sozinho põe ~110 MB de bibliotecas (LLVM) no processo; com GPU de verdade o
  número fica entre as duas colunas. No renderizador por software não há desfoque nas barras
  (ficam mais opacas).
- **Depois de copiar:** a interface encerra; o processo auxiliar que guarda a imagem ficou com
  **34 MB** (antes da mudança, o próprio processo da interface ficava com 152 MB).
- **Depois de salvar ou cancelar:** nenhum processo continua rodando.
- Medição: `PSHOT_BENCH_PROBE=1 pshot` imprime os tempos e a memória e sai.

## 5. Valores visuais novos (para sua aprovação)

Tudo o mais vem do Perspicio UI (Theme, FocusRing, Toast, medidas e cores de botões e menus).

- **Barras flutuantes:** pílula de 46 px (altura do Toast) com o fundo de janela do tema
  (`windowBg`, 74%) sobre a captura desfocada pelo próprio PShot (raio de desfoque 48,
  saturação +0,15). Divisores de 1 px na cor da borda.
- **Ícones:** 16 ícones SVG de traço fino (1,75 px em 24 px), coloridos pela cor de texto do tema.
- **Moldura da seleção:** 2 px na cor de destaque; **8 alças** de 10 px, brancas com borda de destaque.
- **Área de fora:** `Theme.scrim` (30% de preto), o mesmo escurecimento das janelinhas.
- **Rótulo de dimensões** e **dica de ferramenta**: as medidas da dica proposta na Gallery
  (`ProposalToolTip`), ainda pendente de aprovação; o PShot tem uma cópia local até ela entrar na biblioteca.
- **Painel de cor e espessura:** 8 cores (vermelho #E5484D = `Theme.danger`, laranja, amarelo,
  verde, verde-petróleo, azul, preto, branco) e 3 espessuras: traço 2/4/8 px, marca-texto
  12/18/28, bloco da pixelização 8/14/22, texto 16/24/36 (unidades lógicas).
- **Ícone do aplicativo:** verde-petróleo (#1A9E97 → #0B6B6A) com quatro cantos de enquadramento.
- Candidatos à biblioteca: `IconButton` (ToolbarButton com ícone, estado marcado e dica) e `GlassBar`.

## 6. Limitações conhecidas

- **Wayland/KWin não testado aqui.** A autorização do KWin depende do `.desktop` instalado com
  `Exec=/usr/bin/pshot`: rodando de `build/`, o KWin recusa e o PShot usa o portal (que pode
  mostrar um pedido de permissão). Se nem o KWin nem o portal responderem, aparece uma
  mensagem de erro e nada é capturado.
- **Vários monitores:** implementado (uma sobreposição por monitor, barras no monitor com a
  maior parte da seleção), mas **não testado com dois monitores reais** (o Xvfb daqui não
  simulou dois monitores). Pelo projeto, a seleção pode passar de um monitor para o outro ao arrastar e
  o desenho aparece em todos; a prévia de um traço em andamento só aparece no monitor onde ele
  começou.
- **Escalas diferentes por monitor** (ex.: 100% e 150%): o KWin entrega a imagem inteira na
  maior escala; nos monitores de escala menor, a captura congelada é mostrada reduzida.
- **Tecla Print:** precisa ser configurada uma vez em Configurações do sistema (o PShot não
  mexe nos atalhos do Spectacle).
- Sem KF6GuiAddons (compilação fora do pacote) no Wayland, quem guarda a imagem copiada é o
  próprio processo da interface (sem janelas), por no máximo 30 minutos.
- O arquivo temporário do portal só é apagado se estiver numa pasta temporária.
- A prévia do marca-texto (antes de soltar o mouse) é aproximada; o resultado final multiplica
  a cor sobre o fundo, como um marca-texto de verdade.
- Pixelização com blocos pequenos pode deixar texto grande parcialmente legível; para dados
  confidenciais use a ocultação opaca.
- Diálogo "Salvar como" foi visto aqui no estilo padrão do Qt; no KDE ele usa o diálogo nativo.
