#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    // 符号样式

    enum SymbolHandler

    {

        POINT = 0,	// 断点
        LABEL,	// 标签
        ARROW	// 箭头

    };
    // 符号掩码

    const int S_BREAK = 0b001;	// 显示断点

    const int S_LABEL = 0b010;	// 显示标签

    const int S_ARROW = 0b100;	// 显示箭头
virtual QSize
    sizeHint() const;


private:
};
#endif // MAINWINDOW_H
