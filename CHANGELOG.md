# Histórico de mudanças

## 0.1.2 — 2026-12-24

Correção do BUG-001.

- **Processos de retenção acumulados:** no KDE Wayland, cada captura copiada deixava um
  `pshot --hold-clipboard` rodando para sempre (três cópias, três processos). A causa: a imagem
  copiada levava um tipo interno fixo (`application/x-perspicio-pshot`); quando uma cópia nova
  do PShot ocupava a área de transferência, o processo anterior via o mesmo tipo, concluía que
  a imagem ainda era dele e não encerrava.
- O tipo interno agora é único a cada cópia, então o processo anterior percebe que perdeu a
  imagem e sai.
- **No máximo um processo de retenção** por sessão (`$XDG_RUNTIME_DIR/pshot-clipboard.lock`):
  o processo novo primeiro assume a imagem (a área de transferência nunca fica vazia), depois
  encerra o anterior e só então avisa a interface, que fecha. Vale também quando o aviso de
  mudança da área de transferência não chega. Só processos de retenção do próprio PShot
  (nome `pshot-clipboard`, mesmo executável) podem ser encerrados; uma captura aberta nunca é.
- Testes de regressão (`tests/tst_clipboard.cpp`), incluindo três cópias seguidas com o
  executável real.
- Interface, demais funções e compilação sem mudanças.

## 0.1.1 — 2026-12-23

- Automated Debian builds and cryptographically verified build provenance.

## 0.1.0 — 2026-12-20

Primeira versão.

- Captura congelada de todos os monitores em resolução nativa (KWin ScreenShot2, portal XDG
  ou X11), sem contornar a segurança do Wayland.
- Seleção que começa com tudo; mover, redimensionar pelas 8 alças, nova seleção arrastando,
  ajuste pelo teclado; dimensões em pixels reais; área de fora escurecida.
- Barra de ações flutuante: copiar, salvar, salvar como, editar, cancelar.
- Edição: recorte, desenho livre, seta, retângulo, elipse, texto, marca-texto, pixelização,
  ocultação opaca, 8 cores e 3 espessuras, desfazer e refazer.
- Exportação em PNG (padrão), JPEG e WebP, sem nenhum elemento da interface.
- Imagem copiada continua disponível depois de fechar (processo auxiliar mínimo).
- Barras com vidro desfocado sobre a captura, tema claro/escuro e cor de destaque do sistema,
  dicas de ferramenta.
- Ícone em verde-petróleo, `.desktop`, AppStream, página de manual, pacote Debian.
