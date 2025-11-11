// 此模块定义了 QsciAbstractAPIs 类的接口。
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


#ifndef QSCIABSTRACTAPIS_H
#define QSCIABSTRACTAPIS_H

#include <QList>
#include <QObject>
#include <QStringList>

#include <Qsci/qsciglobal.h>
#include <Qsci/qsciscintilla.h>


class QsciLexer;


//! \brief QsciAbstractAPIs 类表示用于调用提示和自动完成的文本 API 信息的接口。子类
//! 将提供该接口的实际实现。
//! 
//! API 信息特定于特定语言的词法分析器，但可以由该词法分析器的多个实例共享。
class QSCINTILLA_EXPORT QsciAbstractAPIs : public QObject
{
    Q_OBJECT

public:
    //! 构造一个附加到词法分析器 \a lexer 的 QsciAbstractAPIs 实例。\a
    //! lexer 成为实例的父对象，尽管该实例随后也可以附加到其他词法分析器。
    QsciAbstractAPIs(QsciLexer *lexer);

    //! 销毁 QsciAbstractAPIs 实例。
    virtual ~QsciAbstractAPIs();

    //! 返回实例所附加的词法分析器。
    QsciLexer *lexer() const;

    //! 使用从 \a context 派生的 API 条目更新列表 \a list。\a
    //! context 是光标位置前面文本中的单词列表。构成单词的字符和分隔
    //! 单词的字符由词法分析器定义。最后一个单词是部分单词，
    //! 如果用户刚刚输入了单词分隔符，则可能为空。
    virtual void updateAutoCompletionList(const QStringList &context,
            QStringList &list) = 0;

    //! 当用户从自动完成列表中选择条目 \a selection 时调用此方法。子类可以使用此作为提示，
    //! 在将来调用 updateAutoCompletionList() 时提供更特定的 API 条目。默认实现不执行任何操作。
    virtual void autoCompletionSelected(const QString &selection);

    //! 返回对上下文 \a context 有效的调用提示。（请注意，
    //! 上下文的最后一个单词始终为空。）\a commas 是用户在上下文之后和光标
    //! 位置之前输入的逗号数量。可以通过在 \a shifts 中指定相应的左字符偏移来调整
    //! 调用提示列表的确切位置。这通常用于根据 \a style
    //! 纠正任何显示的上下文。
    //!
    //! \sa updateAutoCompletionList()
    virtual QStringList callTips(const QStringList &context, int commas,
            QsciScintilla::CallTipsStyle style, QList<int> &shifts) = 0;

private:
    QsciLexer *lex;

    QsciAbstractAPIs(const QsciAbstractAPIs &);
    QsciAbstractAPIs &operator=(const QsciAbstractAPIs &);
};

#endif
