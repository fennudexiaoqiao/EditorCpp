#include "MainWindow.h"
#include "./ui_MainWindow.h"
#include "Qsci/qscilexer.h"
#include "Qsci/qscilexercpp.h"
#include "Qsci/qsciscintilla.h"
#include "SciLexer.h"
#include "Scintilla.h"
#include "Qsci/qsciscintillabase.h"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    auto editor = new QsciScintilla();

    setCentralWidget(editor);


    // 编辑器设置

    // ----------------------------------------

    // 设置Tab键为4个空格

    editor->setTabWidth(4);

    // 开启自动缩进

    editor->setAutoIndent(true);

    // 高亮当前行

    editor->setCaretLineVisible(true);

    // 设置当前行颜色

    editor->setCaretLineBackgroundColor(QColor(0xE8E8FF));

    auto font = QApplication::font();
    font.setPointSize(15);
    editor->setMarginsFont(font);
    editor->setFont(font);

    // 边界栏设置

    // ----------------------------------------

    // 设置行号区和行号区宽度

    editor->setMarginType(0, QsciScintilla::NumberMargin);

    editor->setMarginWidth(0, 30);
    // 设置符号区和符号区宽度

    editor->setMarginType(1, QsciScintilla::SymbolMargin);

    editor->setMarginWidth(1, 20);

    // 设置符号样式

    QImage breakpoint = QImage(":/editor/debugging/images/breakpoint.svg").scaled(QSize(23, 23));

    QImage label = QImage(":/editor/debugging/images/breakpoint.svg").scaled(QSize(23, 23));

    QImage arrow = QImage(":/editor/debugging/images/breakpoint.svg").scaled(QSize(23, 23));

    // 为每个符号赋予编号

    editor->markerDefine(breakpoint, SymbolHandler::POINT);

    editor->markerDefine(label, SymbolHandler::LABEL);

    editor->markerDefine(arrow, SymbolHandler::ARROW);

    // 设置符号区掩码 全部都可以显示

    editor->setMarginMarkerMask(1, S_BREAK | S_LABEL | S_ARROW);

    // 添加符号

    editor->markerAdd(0, SymbolHandler::ARROW);
    auto lexer = new QsciLexerCPP(this);

    editor->setLexer(lexer);
    setCentralWidget(editor);

    editor->SendScintilla(SCI_STYLESETFORE, SCE_C_WORD, 0x001515A3); //关键字
    editor->SendScintilla(SCI_STYLESETFORE, SCE_C_COMMENTDOC, 255);//文档注释（/**开头
    editor->SendScintilla(SCI_STYLESETFORE, SCE_C_COMMENT, 255);//块注释
}

MainWindow::~MainWindow()
{

}

QSize MainWindow::sizeHint() const
{
    return QSize(800, 600);
}
