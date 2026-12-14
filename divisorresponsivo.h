#pragma once

#include <QResizeEvent>
#include <QSplitter>

// QSplitter que empilha os dois lados quando fica estreito.
// Nas telas ele aparece no Designer como "widget promovido" (extends QSplitter).
class DivisorResponsivo : public QSplitter {
public:
    using QSplitter::QSplitter;

protected:
    void resizeEvent(QResizeEvent *e) override
    {
        QSplitter::resizeEvent(e);
        setOrientation(width() < 840 ? Qt::Vertical : Qt::Horizontal);
    }
};
