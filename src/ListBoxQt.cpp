// 此模块实现了处理 Scintilla 双击回调的 QListBox 专用版本。
//
// Copyright (c) 2023 Riverbank Computing Limited <info@riverbankcomputing.com>
// 
// This file is part of QScintilla.
// 
// This file may be used under the terms of the GNU General Public License
// version 3.0 as published by the Free Software Foundation and appearing in
// the file LICENSE included in the packaging of this file.  Please review the
// following information to ensure the GNU General Public License version 3.0
// requirements will be met: http://www.gnu.org/copyleft/gpl.html.
// 
// If you do not wish to use this file under the terms of the GPL version 3.0
// then you may purchase a commercial license.  For more information contact
// info@riverbankcomputing.com.
// 
// This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
// WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.


#include "ListBoxQt.h"

#include <stdlib.h>

#include <QApplication>

#include "SciClasses.h"
#include "Qsci/qsciscintilla.h"


// 构造函数
QsciListBoxQt::QsciListBoxQt()
    : slb(0), visible_rows(5), utf8(false), delegate(0)
{
}


// 设置列表框的字体
void QsciListBoxQt::SetFont(Scintilla::Font &font)
{
    QFont *f = reinterpret_cast<QFont *>(font.GetID());

    if (f)
        slb->setFont(*f);
}


// 创建列表框
void QsciListBoxQt::Create(Scintilla::Window &parent, int, Scintilla::Point,
        int, bool unicodeMode, int)
{
    utf8 = unicodeMode;

    // 我们需要的父窗口是 QsciScintillaBase，而不是文本区域
    wid = slb = new QsciSciListBox(reinterpret_cast<QWidget *>(parent.GetID())->parentWidget(), this);
}


// 设置平均字符宽度
void QsciListBoxQt::SetAverageCharWidth(int)
{
    // 我们依赖 sizeHint() 来确定列表框的大小，而不是基于平均字符宽度和可见行数进行计算
}


// 设置可见行数
void QsciListBoxQt::SetVisibleRows(int vrows)
{
    // 我们只是假装实现了这个函数
    visible_rows = vrows;
}


// 获取可见行数
int QsciListBoxQt::GetVisibleRows() const
{
    return visible_rows;
}


// 获取期望的矩形区域
Scintilla::PRectangle QsciListBoxQt::GetDesiredRect()
{
    Scintilla::PRectangle rc(0, 0, 100, 100);

    if (slb)
    {
        int rows = slb->count();

        if (rows == 0 || rows > visible_rows)
            rows = visible_rows;

        int row_height = slb->sizeHintForRow(0);
        int height = (rows * row_height) + (2 * slb->frameWidth());

        int width = slb->sizeHintForColumn(0) + (2 * slb->frameWidth());

        if (slb->count() > rows)
            width += QApplication::style()->pixelMetric(
                    QStyle::PM_ScrollBarExtent);

        rc.right = width;
        rc.bottom = height;
    }

    return rc;
}


// 获取光标到边缘的距离
int QsciListBoxQt::CaretFromEdge()
{
    int dist = 0;

    // 找出最大图像的宽度
    for (xpmMap::const_iterator it = xset.begin(); it != xset.end(); ++it)
    {
        int w = it.value().width();

        if (dist < w)
            dist = w;
    }

    if (slb)
        dist += slb->frameWidth();

    // 调整因子 - 必要时调整
    dist += 3;

    return dist;
}


// 清空列表
void QsciListBoxQt::Clear()
{
    Q_ASSERT(slb);

    slb->clear();
}


// 追加项到列表末尾
void QsciListBoxQt::Append(char *s, int type)
{
    Q_ASSERT(slb);

    QString qs;

    if (utf8)
        qs = QString::fromUtf8(s);
    else
        qs = QString::fromLatin1(s);

    xpmMap::const_iterator it;

    if (type < 0 || (it = xset.find(type)) == xset.end())
        slb->addItem(qs);
    else
        slb->addItemPixmap(it.value(), qs);
}


// 获取列表长度
int QsciListBoxQt::Length()
{
    Q_ASSERT(slb);

    return slb->count();
}


// 选择指定索引的项
void QsciListBoxQt::Select(int n)
{
    Q_ASSERT(slb);

    slb->setCurrentRow(n);
    selectionChanged();
}


// 获取当前选中项的索引
int QsciListBoxQt::GetSelection()
{
    Q_ASSERT(slb);

    return slb->currentRow();
}


// 查找以指定前缀开头的项
int QsciListBoxQt::Find(const char *prefix)
{
    Q_ASSERT(slb);

    return slb->find(prefix);
}


// 获取指定索引项的值
void QsciListBoxQt::GetValue(int n, char *value, int len)
{
    Q_ASSERT(slb);

    QString selection = slb->text(n);

    bool trim_selection = false;
    QObject *sci_obj = slb->parent();

    if (sci_obj->inherits("QsciScintilla"))
    {
        QsciScintilla *sci = static_cast<QsciScintilla *>(sci_obj);

        if (sci->isAutoCompletionList())
        {
            // 保存完整选择并修剪返回的值
            sci->acSelection = selection;
            trim_selection = true;
        }
    }

    if (selection.isEmpty() || len <= 0)
        value[0] = '\0';
    else
    {
        const char *s;
        int slen;

        QByteArray bytes;

        if (utf8)
            bytes = selection.toUtf8();
        else
            bytes = selection.toLatin1();

        s = bytes.data();
        slen = bytes.length();

        while (slen-- && len--)
        {
            if (trim_selection && *s == ' ')
                break;

            *value++ = *s++;
        }

        *value = '\0';
    }
}


// 对列表项进行排序
void QsciListBoxQt::Sort()
{
    Q_ASSERT(slb);

    slb->sortItems();
}


// 注册 XPM 图像
void QsciListBoxQt::RegisterImage(int type, const char *xpm_data)
{
    xset.insert(type, *reinterpret_cast<const QPixmap *>(xpm_data));
}


// 注册 RGBA 图像
void QsciListBoxQt::RegisterRGBAImage(int type, int, int,
        const unsigned char *pixelsImage)
{
    QPixmap pm;

    pm.convertFromImage(*reinterpret_cast<const QImage *>(pixelsImage));

    xset.insert(type, pm);
}


// 清除所有注册的图像
void QsciListBoxQt::ClearRegisteredImages()
{
    xset.clear();
}


// 设置列表框委托
void QsciListBoxQt::SetDelegate(Scintilla::IListBoxDelegate *lbDelegate)
{
    delegate = lbDelegate;
}


// 处理双击事件
void QsciListBoxQt::handleDoubleClick()
{
    if (delegate)
    {
        Scintilla::ListBoxEvent event(
                Scintilla::ListBoxEvent::EventType::doubleClick);

        delegate->ListNotify(&event);
    }
}


// 处理释放事件
void QsciListBoxQt::handleRelease()
{
    selectionChanged();
}


// 处理选择变更事件
void QsciListBoxQt::selectionChanged()
{
    if (delegate)
    {
        Scintilla::ListBoxEvent event(
                Scintilla::ListBoxEvent::EventType::selectionChange);

        delegate->ListNotify(&event);
    }
}


// 设置列表内容
void QsciListBoxQt::SetList(const char *list, char separator, char typesep)
{
    char *words;

    Clear();

    if ((words = qstrdup(list)) != NULL)
    {
        char *startword = words;
        char *numword = NULL;

        for (int i = 0; words[i] != '\0'; i++)
        {
            if (words[i] == separator)
            {
                words[i] = '\0';

                if (numword)
                    *numword = '\0';

                Append(startword, numword ? atoi(numword + 1) : -1);

                startword = words + i + 1;
                numword = NULL;
            }
            else if (words[i] == typesep)
            {
                numword = words + i;
            }
        }

        if (startword)
        {
            if (numword)
                *numword = '\0';

            Append(startword, numword ? atoi(numword + 1) : -1);
        }

        delete[] words;
    }
}


// 需要显式实现的 ListBox 方法

// ListBox 构造函数
Scintilla::ListBox::ListBox() noexcept
{
}


// ListBox 析构函数
Scintilla::ListBox::~ListBox()
{
}


// 分配新的列表框实例
Scintilla::ListBox *Scintilla::ListBox::Allocate()
{
    return new QsciListBoxQt();
}
