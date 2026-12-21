// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QColor>
#include <QImage>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>

class QPainter;

// Uma alteração feita na captura. Todas as medidas estão em pixels da imagem.
struct Annotation
{
    enum Kind { Pen, Arrow, Rect, Ellipse, Text, Highlight, Pixelate, Redact };

    Kind kind = Pen;
    QColor color = Qt::red;
    qreal width = 4;               // espessura do traço; em Pixelate, o tamanho do bloco
    QList<QPointF> points;         // Pen/Highlight: o traço; formas: início e fim; Text: canto
    QString text;
    qreal fontPx = 24;             // Text: altura da fonte em pixels da imagem

    // Retângulo normalizado entre os dois primeiros pontos (formas, pixelização, ocultação)
    QRectF rect() const;
    bool isEmpty() const;

    static Kind kindFromName(const QString &name, bool *ok = nullptr);
};

// Lista de alterações com desfazer/refazer e a imagem resultante ("composta").
//
// A imagem composta é a única fonte para a tela e para a exportação: o que se vê é exatamente
// o que é copiado ou salvo. Pixelização e ocultação reescrevem os pixels (não são camadas por
// cima), então nada do original sobra na imagem exportada nessas áreas.
class AnnotationDocument
{
public:
    void reset(const QImage &base);
    void clear();                       // libera as imagens (fim da captura)

    const QImage &base() const { return m_base; }
    const QImage &composite() const { return m_composite; }

    bool add(const Annotation &a);      // desenha por cima da composta; limpa o refazer
    bool undo();
    bool redo();
    bool canUndo() const { return !m_items.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int count() const { return m_items.size(); }
    const QList<Annotation> &items() const { return m_items; }

    // Recorte final (já com as alterações). O retângulo é ajustado aos limites da imagem.
    QImage exportRegion(const QRect &region) const;

    // Desenha uma alteração diretamente sobre uma imagem (público para os testes)
    static void render(QImage &target, const Annotation &a);
    static void pixelate(QImage &target, const QRect &area, int block);
    // Desenha uma alteração vetorial (tudo menos a pixelização) com um QPainter qualquer;
    // usado também na prévia ao vivo, para a prévia ser igual ao resultado
    static void paint(QPainter &p, const Annotation &a);

private:
    void rebuild();

    QImage m_base;
    QImage m_composite;
    QList<Annotation> m_items;
    QList<Annotation> m_redo;
};
