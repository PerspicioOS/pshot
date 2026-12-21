// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QColor>
#include <QObject>
#include <QRectF>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include "core/annotation.h"
#include "core/frame.h"

class QQmlEngine;
class QJSEngine;
class Settings;
class ClipboardKeeper;

// Estado de uma captura: a imagem congelada, a seleção, as alterações e as ações finais.
// É a ponte entre o núcleo C++ e a interface QML (import PShot; Session.algo).
//
// Coordenadas: tudo o que a Session guarda está em pixels da imagem. A interface converte
// com workspaceX/Y (origem lógica da imagem) e scale (pixels por unidade lógica).
class Session : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    Q_PROPERTY(int imageWidth READ imageWidth NOTIFY readyChanged)
    Q_PROPERTY(int imageHeight READ imageHeight NOTIFY readyChanged)
    Q_PROPERTY(qreal scale READ scale NOTIFY readyChanged)
    Q_PROPERTY(int workspaceX READ workspaceX NOTIFY readyChanged)
    Q_PROPERTY(int workspaceY READ workspaceY NOTIFY readyChanged)
    Q_PROPERTY(QString backend READ backend NOTIFY readyChanged)

    Q_PROPERTY(QRectF selection READ selection WRITE setSelection NOTIFY selectionChanged)
    Q_PROPERTY(bool fullSelection READ fullSelection NOTIFY selectionChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)               // "select" ou "edit"
    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY styleChanged)
    Q_PROPERTY(int thickness READ thickness WRITE setThickness NOTIFY styleChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY revisionChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY revisionChanged)
    Q_PROPERTY(bool webpAvailable READ webpAvailable CONSTANT)

public:
    explicit Session(Settings *settings, ClipboardKeeper *clipboard, QObject *parent = nullptr);
    ~Session() override;

    static Session *instance();
    static Session *create(QQmlEngine *, QJSEngine *);

    void setFrame(const CapturedFrame &frame);
    void release();                           // fim: libera imagens e alterações
    const CapturedFrame &frame() const { return m_frame; }
    const QImage &composite() const { return m_doc.composite(); }
    AnnotationDocument &document() { return m_doc; }

    bool ready() const { return m_frame.isValid(); }
    int imageWidth() const { return m_frame.image.width(); }
    int imageHeight() const { return m_frame.image.height(); }
    qreal scale() const { return m_frame.scale; }
    int workspaceX() const { return m_frame.workspace.x(); }
    int workspaceY() const { return m_frame.workspace.y(); }
    QString backend() const { return m_frame.backend; }

    QRectF selection() const { return m_selection; }
    void setSelection(const QRectF &r);
    bool fullSelection() const;
    QRect selectionPixels() const;            // seleção arredondada para pixels inteiros

    QString mode() const { return m_mode; }
    QString tool() const { return m_tool; }
    void setTool(const QString &t);
    QColor color() const { return m_color; }
    void setColor(const QColor &c);
    int thickness() const { return m_thickness; }
    void setThickness(int level);
    int revision() const { return m_revision; }
    bool canUndo() const { return m_doc.canUndo(); }
    bool canRedo() const { return m_doc.canRedo(); }
    bool webpAvailable() const;

    // Espessura (pixels da imagem) da ferramenta indicada com a espessura atual. Para
    // "pixelate" é o tamanho do bloco; para "text", a altura da fonte.
    Q_INVOKABLE qreal sizeFor(const QString &tool) const;

    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void beginEdit();
    Q_INVOKABLE void endEdit();          // volta à seleção, mantendo as alterações
    Q_INVOKABLE bool addShape(const QString &tool, const QVariantList &points);   // pontos em px da imagem
    Q_INVOKABLE bool addText(qreal x, qreal y, const QString &text);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    Q_INVOKABLE bool copy();
    Q_INVOKABLE bool save();
    Q_INVOKABLE void saveAs();
    Q_INVOKABLE void cancel();

    QImage exportImage() const;
    bool saveTo(const QString &path, const QString &format, QString *error);   // usado pelos testes

signals:
    void readyChanged();
    void selectionChanged();
    void modeChanged();
    void toolChanged();
    void styleChanged();
    void revisionChanged();

    void hideRequested();      // esconder a sobreposição (diálogo "Salvar como")
    void showRequested();      // voltar a mostrar (diálogo cancelado ou erro)
    void errorOccurred(const QString &message);
    void finished(bool clipboardInUse);   // copiou/salvou ou cancelou: encerrar a interface

private:
    void bump();

    Settings *m_settings;
    ClipboardKeeper *m_clipboard;
    CapturedFrame m_frame;
    AnnotationDocument m_doc;
    QRectF m_selection;
    QString m_mode = QStringLiteral("select");
    QString m_tool = QStringLiteral("pen");
    QColor m_color;
    int m_thickness = 1;
    int m_revision = 0;
    bool m_finished = false;
};
