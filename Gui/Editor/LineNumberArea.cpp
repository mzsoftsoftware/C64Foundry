#include "LineNumberArea.h"

#include "CodeEditor.h"

#include <QPaintEvent>


LineNumberArea::LineNumberArea(CodeEditor *editor)
    : QWidget(editor)
    , m_ptrCodeEditor(editor)
{
}


QSize LineNumberArea::sizeHint() const
{
    return QSize(m_ptrCodeEditor->lineNumberAreaWidth(), 0);
}


void LineNumberArea::paintEvent(QPaintEvent *event)
{
    m_ptrCodeEditor->lineNumberAreaPaintEvent(event);
}
