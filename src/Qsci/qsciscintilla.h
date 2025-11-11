// 此模块定义了 Scintilla 的 Qt 端口的"官方"高级 API。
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


#ifndef QSCISCINTILLA_H
#define QSCISCINTILLA_H

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>

#include <Qsci/qsciglobal.h>
#include <Qsci/qscicommand.h>
#include <Qsci/qscidocument.h>
#include <Qsci/qsciscintillabase.h>


QT_BEGIN_NAMESPACE
class QAction;
class QImage;
class QIODevice;
class QMenu;
class QPoint;
QT_END_NAMESPACE

class QsciCommandSet;
class QsciLexer;
class QsciStyle;
class QsciStyledText;
class QsciListBoxQt;


//! \brief QsciScintilla 类实现了一个更高级、更像 Qt 的
//! Scintilla 编辑器控件 API。
//! 
//! QsciScintilla 实现了类似于其他 Qt 编辑器类中找到的方法、信号和槽。它还提供了比 QsciScintillaBase
//! 更高级的接口，用于 Scintilla 特有的功能，如语法样式、调用提示、
//! 自动缩进和自动完成。
class QSCINTILLA_EXPORT QsciScintilla : public QsciScintillaBase
{
    Q_OBJECT

public:
    //! 此枚举定义了不同的自动缩进样式。
    enum {
        //! 一行自动缩进以匹配前一行。
        AiMaintain = 0x01,

        //! 如果当前词法分析器支持的语言具有特定的块开始字符（例如 C++ 中的 {），则以
        //! 该字符开头的行以及构成该块的行都会被缩进。它可以与 AiClosing 进行逻辑或操作。
        AiOpening = 0x02,

        //! 如果当前词法分析器支持的语言具有特定的块结束字符（例如 C++ 中的 }），则以
        //! 该字符开头的行以及构成该块的行都会被缩进。它可以与 AiOpening 进行逻辑或操作。
        AiClosing = 0x04
    };

    //! 此枚举定义了不同的注释显示样式。
    enum AnnotationDisplay {
        //! 注释不显示。
        AnnotationHidden = ANNOTATION_HIDDEN,

        //! 注释左对齐绘制，没有装饰。
        AnnotationStandard = ANNOTATION_STANDARD,

        //! 注释被一个框包围。
        AnnotationBoxed = ANNOTATION_BOXED,

        //! 注释缩进以匹配文本。
        AnnotationIndented = ANNOTATION_INDENTED,
    };

    //! 此枚举定义了如果自动完成列表只包含单个条目时的行为。
    enum AutoCompletionUseSingle {
        //! 单个条目不会自动使用，并且会显示自动完成列表。
        AcusNever,

        //! 当明确请求自动完成时（使用 autoCompleteFromAPIs() 或
        //! autoCompleteFromDocument()），单个条目会自动使用，但当用户输入时触发自动完成时不会。
        AcusExplicit,

        //! 单个条目会自动使用，并且不会显示自动完成列表。
        AcusAlways
    };

    //! 此枚举定义了自动完成列表的不同来源。
    enum AutoCompletionSource {
        //! 不使用任何来源，即自动完成被禁用。
        AcsNone,

        //! 来源是所有可用的来源。
        AcsAll,

        //! 来源是当前文档。
        AcsDocument,

        //! 来源是任何已安装的 API。
        AcsAPIs
    };

    //! 此枚举定义了不同的括号匹配模式。字符对 {}、[] 和 () 被视为括号。Python 词法分析器还会将 :
    //! 与相应缩进块的结尾进行匹配。
    enum BraceMatch {
        //! 括号匹配被禁用。
        NoBraceMatch,

        //! 对于当前位置前面紧跟的括号启用括号匹配。
        StrictBraceMatch,

        //! 对于当前位置前面或后面紧跟的括号启用括号匹配。
        SloppyBraceMatch
    };

    //! 此枚举定义了不同的调用提示位置。
    enum CallTipsPosition {
        //! 调用提示位于文本下方。
        CallTipsBelowText,

        //! 调用提示位于文本上方。
        CallTipsAboveText,
    };

    //! 此枚举定义了不同的调用提示样式。
    enum CallTipsStyle {
        //! 调用提示被禁用。
        CallTipsNone,

        //! 调用提示显示时不包含上下文。上下文是函数名称前的任何作用域
        //! （例如 C++ 命名空间或 Python 模块）。
        CallTipsNoContext,

        //! 只有当用户尚未使用自动完成隐式标识上下文时，调用提示才会显示上下文。
        //! 请注意，此样式可能并不总是能够将调用提示与正在输入的文本对齐。
        CallTipsNoAutoCompletionContext,

        //! 调用提示显示时包含上下文。请注意，此样式
        //! 可能并不总是能够将调用提示与正在输入的文本对齐。
        CallTipsContext
    };

    //! 此枚举定义了长行的不同边缘模式。
    enum EdgeMode {
        //! 长行不做标记。
        EdgeNone = EDGE_NONE,

        //! 在 setEdgeColumn() 设置的列处绘制一条垂直线。
        //! 建议用于等宽字体。
        EdgeLine = EDGE_LINE,

        //! 列限制之后的字符的背景颜色
        //! 更改为 setEdgeColor() 设置的颜色。建议用于
        //! 比例字体。
        EdgeBackground = EDGE_BACKGROUND,

        //! 在多次调用 addEdgeColumn() 定义的列处绘制多条垂直线。
        EdgeMultipleLines = EDGE_MULTILINE,
    };

    //! 此枚举定义了不同的行尾模式。
    enum EolMode {
        //! 回车/换行，用于 Windows 系统。
        EolWindows = SC_EOL_CRLF,

        //! 换行，用于 Unix 系统，包括 OS/X。
        EolUnix = SC_EOL_LF,

        //! 回车，用于 OS/X 之前的 Mac 系统。
        EolMac = SC_EOL_CR
    };

    //! 此枚举定义了折叠边距的不同样式。
    enum FoldStyle {
        //! 折叠被禁用。
        NoFoldStyle,

        //! 普通折叠样式，使用加号和减号符号。
        PlainFoldStyle,

        //! 圆形折叠样式，使用带圆圈的加号和减号符号。
        CircledFoldStyle,

        //! 方框折叠样式，使用带方框的加号和减号符号。
        BoxedFoldStyle,

        //! 圆形树形样式，使用扁平树，带圆圈的加号和减号符号，以及圆角。
        CircledTreeFoldStyle,

        //! 方框树形样式，使用扁平树，带方框的加号和减号符号，以及直角。
        BoxedTreeFoldStyle
    };

    //! 此枚举定义了不同的指示器样式。
    enum IndicatorStyle {
        //! 单一的直线下划线。
        PlainIndicator = INDIC_PLAIN,

        //! 波浪形下划线，需要 3 像素的下行空间。
        SquiggleIndicator = INDIC_SQUIGGLE,

        //! 一行小 T 形。
        TTIndicator = INDIC_TT,

        //! 对角线阴影。
        DiagonalIndicator = INDIC_DIAGONAL,

        //! 删除线。
        StrikeIndicator = INDIC_STRIKE,

        //! 无视觉外观的指示器。
        HiddenIndicator = INDIC_HIDDEN,

        //! 文本周围的矩形。
        BoxIndicator = INDIC_BOX,

        //! 文本周围带有圆角的矩形，内部通常比边框更透明。
        RoundBoxIndicator = INDIC_ROUNDBOX,

        //! 文本周围的矩形，内部通常比边框更透明。它不对行的顶部像素着色，
        //! 以便连续行上的指示器在视觉上是不同和断开的。
        StraightBoxIndicator = INDIC_STRAIGHTBOX,

        //! 文本周围的矩形，内部通常比边框更透明。与 StraightBoxIndicator 不同，它覆盖
        //! 整个字符区域。
        FullBoxIndicator = INDIC_FULLBOX,

        //! 虚线下划线。
        DashesIndicator = INDIC_DASH,

        //! 点线下划线。
        DotsIndicator = INDIC_DOTS,

        //! 波浪形下划线，需要 2 像素的下行空间，因此适合较小的字体。
        SquiggleLowIndicator = INDIC_SQUIGGLELOW,

        //! 文本周围的点状矩形，内部通常比边框更透明。
        DotBoxIndicator = INDIC_DOTBOX,

        //! SquiggleIndicator 的一个版本，使用像素图。这更快但质量可能较低。
        SquigglePixmapIndicator = INDIC_SQUIGGLEPIXMAP,

        //! 粗下划线，通常用于亚洲语言输入组合期间的目标。
        ThickCompositionIndicator = INDIC_COMPOSITIONTHICK,

        //! 细下划线，通常用于亚洲语言输入组合期间的非目标范围。
        ThinCompositionIndicator = INDIC_COMPOSITIONTHIN,

        //! 文本颜色设置为指示器的前景色。
        TextColorIndicator = INDIC_TEXTFORE,

        //! 指示器范围开始位置下方的三角形。
        TriangleIndicator = INDIC_POINT,

        //! 指示器范围中第一个字符中心下方的三角形。
        TriangleCharacterIndicator = INDIC_POINTCHARACTER,

        //! 从顶部指示器前景色到底部完全透明的垂直渐变。
        GradientIndicator = INDIC_GRADIENT,

        //! 中间为指示器前景色，向顶部和底部逐渐变为完全透明的垂直渐变。
        CentreGradientIndicator = INDIC_GRADIENTCENTRE,
    };

    //! This enum defines the different margin options.
    enum {
        //! Reset all margin options.
        MoNone = SC_MARGINOPTION_NONE,

        //! If this is set then only the first sub-line of a wrapped line will
        //! be selected when clicking on a margin.
        MoSublineSelect = SC_MARGINOPTION_SUBLINESELECT
    };

    //! This enum defines the different margin types.
    enum MarginType {
        //! The margin contains symbols, including those used for folding.
        SymbolMargin = SC_MARGIN_SYMBOL,

        //! The margin contains symbols and uses the default foreground color
        //! as its background color.
        SymbolMarginDefaultForegroundColor = SC_MARGIN_FORE,

        //! The margin contains symbols and uses the default background color
        //! as its background color.
        SymbolMarginDefaultBackgroundColor = SC_MARGIN_BACK,

        //! The margin contains line numbers.
        NumberMargin = SC_MARGIN_NUMBER,

        //! The margin contains styled text.
        TextMargin = SC_MARGIN_TEXT,

        //! The margin contains right justified styled text.
        TextMarginRightJustified = SC_MARGIN_RTEXT,

        //! The margin contains symbols and uses the color set by
        //! setMarginBackgroundColor() as its background color.
        SymbolMarginColor = SC_MARGIN_COLOUR,
    };

    //! This enum defines the different pre-defined marker symbols.
    enum MarkerSymbol {
        //! A circle.
        Circle = SC_MARK_CIRCLE,

        //! A rectangle.
        Rectangle = SC_MARK_ROUNDRECT,

        //! A triangle pointing to the right.
        RightTriangle = SC_MARK_ARROW,

        //! A smaller rectangle.
        SmallRectangle = SC_MARK_SMALLRECT,

        //! An arrow pointing to the right.
        RightArrow = SC_MARK_SHORTARROW,

        //! An invisible marker that allows code to track the movement
        //! of lines.
        Invisible = SC_MARK_EMPTY,

        //! A triangle pointing down.
        DownTriangle = SC_MARK_ARROWDOWN,

        //! A drawn minus sign.
        Minus = SC_MARK_MINUS,

        //! A drawn plus sign.
        Plus = SC_MARK_PLUS,

        //! A vertical line drawn in the background colour.
        VerticalLine = SC_MARK_VLINE,

        //! A bottom left corner drawn in the background colour.
        BottomLeftCorner = SC_MARK_LCORNER,

        //! A vertical line with a centre right horizontal line drawn
        //! in the background colour.
        LeftSideSplitter = SC_MARK_TCORNER,

        //! A drawn plus sign in a box.
        BoxedPlus = SC_MARK_BOXPLUS,

        //! A drawn plus sign in a connected box.
        BoxedPlusConnected = SC_MARK_BOXPLUSCONNECTED,

        //! A drawn minus sign in a box.
        BoxedMinus = SC_MARK_BOXMINUS,

        //! A drawn minus sign in a connected box.
        BoxedMinusConnected = SC_MARK_BOXMINUSCONNECTED,

        //! A rounded bottom left corner drawn in the background
        //! colour.
        RoundedBottomLeftCorner = SC_MARK_LCORNERCURVE,

        //! A vertical line with a centre right curved line drawn in the
        //! background colour.
        LeftSideRoundedSplitter = SC_MARK_TCORNERCURVE,

        //! A drawn plus sign in a circle.
        CircledPlus = SC_MARK_CIRCLEPLUS,

        //! A drawn plus sign in a connected box.
        CircledPlusConnected = SC_MARK_CIRCLEPLUSCONNECTED,

        //! A drawn minus sign in a circle.
        CircledMinus = SC_MARK_CIRCLEMINUS,

        //! A drawn minus sign in a connected circle.
        CircledMinusConnected = SC_MARK_CIRCLEMINUSCONNECTED,

        //! No symbol is drawn but the line is drawn with the same background
        //! color as the marker's.
        Background = SC_MARK_BACKGROUND,

        //! Three drawn dots.
        ThreeDots = SC_MARK_DOTDOTDOT,

        //! Three drawn arrows pointing right.
        ThreeRightArrows = SC_MARK_ARROWS,

        //! A full rectangle (ie. the margin background) using the marker's
        //! background color.
        FullRectangle = SC_MARK_FULLRECT,

        //! A left rectangle (ie. the left part of the margin background) using
        //! the marker's background color.
        LeftRectangle = SC_MARK_LEFTRECT,

        //! No symbol is drawn but the line is drawn underlined using the
        //! marker's background color.
        Underline = SC_MARK_UNDERLINE,

        //! A bookmark.
        Bookmark = SC_MARK_BOOKMARK,
    };

    //! This enum defines how tab characters are drawn when whitespace is
    //! visible.
    enum TabDrawMode {
        //! An arrow stretching to the tab stop.
        TabLongArrow = SCTD_LONGARROW,

        //! A horizontal line stretching to the tab stop.
        TabStrikeOut = SCTD_STRIKEOUT,
    };

    //! This enum defines the different whitespace visibility modes.  When
    //! whitespace is visible spaces are displayed as small centred dots and
    //! tabs are displayed as light arrows pointing to the right.
    enum WhitespaceVisibility {
        //! Whitespace is invisible.
        WsInvisible = SCWS_INVISIBLE,

        //! Whitespace is always visible.
        WsVisible = SCWS_VISIBLEALWAYS,

        //! Whitespace is visible after the whitespace used for indentation.
        WsVisibleAfterIndent = SCWS_VISIBLEAFTERINDENT,

        //! Whitespace used for indentation is visible.
        WsVisibleOnlyInIndent = SCWS_VISIBLEONLYININDENT,
    };

    //! This enum defines the different line wrap modes.
    enum WrapMode {
        //! Lines are not wrapped.
        WrapNone = SC_WRAP_NONE,

        //! Lines are wrapped at word boundaries.
        WrapWord = SC_WRAP_WORD,

        //! Lines are wrapped at character boundaries.
        WrapCharacter = SC_WRAP_CHAR,

        //! Lines are wrapped at whitespace boundaries.
        WrapWhitespace = SC_WRAP_WHITESPACE,
    };

    //! This enum defines the different line wrap visual flags.
    enum WrapVisualFlag {
        //! No wrap flag is displayed.
        WrapFlagNone,

        //! A wrap flag is displayed by the text.
        WrapFlagByText,

        //! A wrap flag is displayed by the border.
        WrapFlagByBorder,

        //! A wrap flag is displayed in the line number margin.
        WrapFlagInMargin
    };

    //! This enum defines the different line wrap indentation modes.
    enum WrapIndentMode {
        //! Wrapped sub-lines are indented by the amount set by
        //! setWrapVisualFlags().
        WrapIndentFixed = SC_WRAPINDENT_FIXED,

        //! Wrapped sub-lines are indented by the same amount as the first
        //! sub-line.
        WrapIndentSame = SC_WRAPINDENT_SAME,

        //! Wrapped sub-lines are indented by the same amount as the first
        //! sub-line plus one more level of indentation.
        WrapIndentIndented = SC_WRAPINDENT_INDENT,

        //! Wrapped sub-lines are indented by the same amount as the first
        //! sub-line plus two more level of indentation.
        WrapIndentDeeplyIndented = SC_WRAPINDENT_DEEPINDENT
    };

    //! 构造一个带有父对象 \a parent 的空 QsciScintilla。
    QsciScintilla(QWidget *parent = 0);

    //! 销毁 QsciScintilla 实例。
    virtual ~QsciScintilla();

    //! Returns the API context, which is a list of words, before the position
    //! \a pos in the document.  The context can be used by auto-completion and
    //! call tips to help to identify which API call the user is referring to.
    //! In the default implementation the current lexer determines what
    //! characters make up a word, and what characters determine the boundaries
    //! of words (ie. the start characters).  If there is no current lexer then
    //! the context will consist of a single word.  On return \a context_start
    //! will contain the position in the document of the start of the context
    //! and \a last_word_start will contain the position in the document of the
    //! start of the last word of the context.
    virtual QStringList apiContext(int pos, int &context_start,
            int &last_word_start);

    //! Annotate the line \a line with the text \a text using the style number
    //! \a style.
    void annotate(int line, const QString &text, int style);

    //! Annotate the line \a line with the text \a text using the style \a
    //! style.
    void annotate(int line, const QString &text, const QsciStyle &style);

    //! Annotate the line \a line with the styled text \a text.
    void annotate(int line, const QsciStyledText &text);

    //! Annotate the line \a line with the list of styled text \a text.
    void annotate(int line, const QList<QsciStyledText> &text);

    //! Returns the annotation on line \a line, if any.
    QString annotation(int line) const;

    //! Returns the display style for annotations.
    //!
    //! \sa setAnnotationDisplay()
    AnnotationDisplay annotationDisplay() const;

    //! The annotations on line \a line are removed.  If \a line is negative
    //! then all annotations are removed.
    void clearAnnotations(int line = -1);

    //! Returns true if auto-completion lists are case sensitive.
    //!
    //! \sa setAutoCompletionCaseSensitivity()
    bool autoCompletionCaseSensitivity() const;

    //! Returns true if auto-completion fill-up characters are enabled.
    //!
    //! \sa setAutoCompletionFillups(), setAutoCompletionFillupsEnabled()
    bool autoCompletionFillupsEnabled() const;

    //! Returns true if the rest of the word to the right of the current cursor
    //! is removed when an item from an auto-completion list is selected.
    //!
    //! \sa setAutoCompletionReplaceWord()
    bool autoCompletionReplaceWord() const;

    //! Returns true if the only item in an auto-completion list with a single
    //! entry is automatically used and the list not displayed.  Note that this
    //! is deprecated and autoCompletionUseSingle() should be used instead.
    //!
    //! \sa setAutoCompletionShowSingle()
    bool autoCompletionShowSingle() const;

    //! Returns the current source for the auto-completion list when it is
    //! being displayed automatically as the user types.
    //!
    //! \sa setAutoCompletionSource()
    AutoCompletionSource autoCompletionSource() const {return acSource;}

    //! Returns the current threshold for the automatic display of the
    //! auto-completion list as the user types.
    //!
    //! \sa setAutoCompletionThreshold()
    int autoCompletionThreshold() const {return acThresh;}

    //! Returns the current behavior when an auto-completion list contains a
    //! single entry.
    //!
    //! \sa setAutoCompletionUseSingle()
    AutoCompletionUseSingle autoCompletionUseSingle() const;

    //! Returns true if auto-indentation is enabled.
    //!
    //! \sa setAutoIndent()
    bool autoIndent() const {return autoInd;}

    //! Returns true if the backspace key unindents a line instead of deleting
    //! a character.  The default is false.
    //!
    //! \sa setBackspaceUnindents(), tabIndents(), setTabIndents()
    bool backspaceUnindents() const;

    //! Mark the beginning of a sequence of actions that can be undone by a
    //! single call to undo().
    //!
    //! \sa endUndoAction(), undo()
    void beginUndoAction();

    //! Returns the brace matching mode.
    //!
    //! \sa setBraceMatching()
    BraceMatch braceMatching() const {return braceMode;}

    //! 返回位置 \a start 和 \a end 之间的编码文本。这通常由 QsciLexerCustom::styleText() 使用。
    //!
    //! \sa text()
    QByteArray bytes(int start, int end) const;

    //! 返回当前调用提示的位置。
    //!
    //! \sa setCallTipsPosition()
    CallTipsPosition callTipsPosition() const {return call_tips_position;}

    //! 返回当前调用提示的样式。
    //!
    //! \sa setCallTipsStyle()
    CallTipsStyle callTipsStyle() const {return call_tips_style;}

    //! 返回显示的调用提示的最大数量。
    //!
    //! \sa setCallTipsVisible()
    int callTipsVisible() const {return maxCallTips;}

    //! 取消之前对 findFirst()、findFirstInSelection() 或 findNext() 的任何调用，使 replace() 无效。
    void cancelFind();

    //! 取消当前的任何自动完成或用户定义列表。
    void cancelList();

    //! 如果当前语言词法分析器区分大小写，则返回 true。如果没有当前词法分析器，则返回 true。
    bool caseSensitive() const;

    //! 清除所有当前折叠，确保所有行都以展开形式显示。
    //!
    //! \sa setFolding()
    void clearFolds();

    //! 清除从行 \a lineFrom 的位置 \a indexFrom 到行 \a lineTo 的位置 \a indexTo 的文本范围内的指示器 \a indicatorNumber。
    //!
    //! \sa fillIndicatorRange()
    void clearIndicatorRange(int lineFrom, int indexFrom, int lineTo,
            int indexTo, int indicatorNumber);

    //! 清除所有已注册的图像。
    //!
    //! \sa registerImage()
    void clearRegisteredImages();

    //! 返回小部件的文本（即前景）颜色。
    //!
    //! \sa setColor()
    QColor color() const;

    //! 返回具有收缩折叠的行号列表。这通常用于保存文档的折叠状态。
    //!
    //! \sa setContractedFolds()
    QList<int> contractedFolds() const;

    //! 将文本的所有行的行尾转换为模式 \a mode。
    //!
    //! \sa eolMode(), setEolMode()
    void convertEols(EolMode mode);

    //! 创建当用户用鼠标右键点击时显示的标准上下文菜单。它从 contextMenuEvent() 中调用。
    //! 菜单的所有权转移给调用者。
    QMenu *createStandardContextMenu();

    //! 返回附加的文档。
    //!
    //! \sa setDocument()
    QsciDocument document() const {return doc;}

    //! 标记可以通过一次对 undo() 的调用撤销的一系列操作的结束。
    //!
    //! \sa beginUndoAction(), undo()
    void endUndoAction();

    //! 返回用于显示行长度超过 setEdgeColumn() 设置的标记颜色。
    //!
    //! \sa setEdgeColor(), \sa setEdgeColumn
    QColor edgeColor() const;

    //! 返回行被视为长行的列号。
    //!
    //! \sa setEdgeColumn()
    int edgeColumn() const;

    //! 返回确定如何标记长行的边缘模式。
    //!
    //! \sa setEdgeMode()
    EdgeMode edgeMode() const;

    //! 设置默认字体。如果已设置语言词法分析器，则此设置无效。
    void setFont(const QFont &f);

    //! 返回行尾模式。
    //!
    //! \sa setEolMode()
    EolMode eolMode() const;

    //! 返回行尾的可见性。
    //!
    //! \sa setEolVisibility()
    bool eolVisibility() const;

    //! 返回添加到文本基线以上行高度的额外空间。
    //!
    //! \sa setExtraAscent(), extraDescent()
    int extraAscent() const;

    //! 返回添加到文本基线以下行高度的额外空间。
    //!
    //! \sa setExtraDescent(), extraAscent()
    int extraDescent() const;

    //! 为从行 \a lineFrom 的位置 \a indexFrom 到行 \a lineTo 的位置 \a indexTo 的文本范围填充指示器 \a indicatorNumber。
    //!
    //! \sa clearIndicatorRange()
    void fillIndicatorRange(int lineFrom, int indexFrom, int lineTo,
            int indexTo, int indicatorNumber);

    //! Find the first occurrence of the string \a expr and return true if
    //! \a expr was found, otherwise returns false.  If \a expr is found it
    //! becomes the current selection.
    //!
    //! If \a re is true then \a expr is interpreted as a regular expression
    //! rather than a simple string.
    //!
    //! If \a cs is true then the search is case sensitive.
    //!
    //! If \a wo is true then the search looks for whole word matches only,
    //! otherwise it searches for any matching text.
    //!
    //! If \a wrap is true then the search wraps around the end of the text.
    //!
    //! If \a forward is true (the default) then the search is forward from the
    //! starting position to the end of the text, otherwise it is backwards to
    //! the beginning of the text. 
    //!
    //! If either \a line or \a index are negative (the default) then the
    //! search begins from the current cursor position.  Otherwise the search
    //! begins at position \a index of line \a line.
    //!
    //! If \a show is true (the default) then any text found is made visible
    //! (ie. it is unfolded).
    //!
    //! If \a posix is true then a regular expression is treated in a more
    //! POSIX compatible manner by interpreting bare ( and ) as tagged sections
    //! rather than \( and \).
    //!
    //! If \a cxx11 is true then a regular expression is treated as a Cxx11
    //! regular expression.
    //!
    //! \sa cancelFind(), findFirstInSelection(), findNext(), replace()
    virtual bool findFirst(const QString &expr, bool re, bool cs, bool wo,
            bool wrap, bool forward = true, int line = -1, int index = -1,
            bool show = true, bool posix = false, bool cxx11 = false);

    //! 在当前选择中查找字符串 \a expr 的第一次出现，如果找到则返回 true，否则返回 false。
    //! 如果找到 \a expr，它将成为当前选择。当后续调用 findNext() 返回 false 时，原始选择将被恢复。
    //!
    //! 如果 \a re 为 true，则将 \a expr 解释为正则表达式而不是简单字符串。
    //!
    //! 如果 \a cs 为 true，则搜索区分大小写。
    //!
    //! 如果 \a wo 为 true，则搜索仅查找整个单词匹配，否则搜索任何匹配文本。
    //!
    //! 如果 \a forward 为 true（默认值），则搜索从选择的开始到结束，否则从选择的结束到开始。
    //!
    //! 如果 \a show 为 true（默认值），则任何找到的文本都将可见（即展开）。
    //!
    //! 如果 \a posix 为 true，则通过将裸 ( 和 ) 解释为标记部分而不是 \( 和 \)，
    //! 以更符合 POSIX 的方式处理正则表达式。
    //!
    //! 如果 \a cxx11 为 true，则将正则表达式视为 Cxx11 正则表达式。
    //!
    //! \sa cancelFind(), findFirst(), findNext(), replace()
    virtual bool findFirstInSelection(const QString &expr, bool re, bool cs,
            bool wo, bool forward = true, bool show = true,
            bool posix = false, bool cxx11 = false);

    //! 查找使用 findFirst() 或 findFirstInSelection() 找到的字符串的下一次出现。
    //!
    //! \sa cancelFind(), findFirst(), findFirstInSelection(), replace()
    virtual bool findNext();

    //! 查找括号及其匹配项。\a brace 将更新为括号的位置，如果没有则为 -1。\a other
    //! 将更新为匹配括号的位置，如果没有则为 -1。\a mode 指定如何匹配括号。
    //! 如果当前位置在一对括号内，则返回 true。
    bool findMatchingBrace(long &brace, long &other, BraceMatch mode);

    //! 返回第一行可见行的行号。
    //!
    //! \sa setFirstVisibleLine()
    int firstVisibleLine() const;

    //! 返回当前折叠样式。
    //!
    //! \sa setFolding()
    FoldStyle folding() const {return fold;}

    //! 将 \a *line 和 \a *index 设置为光标的行和索引。
    //!
    //! \sa setCursorPosition()
    void getCursorPosition(int *line, int *index) const;

    //! 如果有选择，\a *lineFrom 将设置为选择开始的行号，\a *lineTo 将设置为选择结束的行号。
    //! （它们可能相同。）\a *indexFrom 将设置为选择在 \a *lineFrom 中行内开始的索引，
    //! \a *indexTo 将设置为选择在 \a *lineTo 中行内结束的索引。如果没有选择，
    //! \a *lineFrom、\a *indexFrom、\a *lineTo 和 \a *indexTo 都将设置为 -1。
    //!
    //! \sa setSelection()
    void getSelection(int *lineFrom, int *indexFrom, int *lineTo,
            int *indexTo) const;

    //! 如果有文本被选中，则返回 true。
    //!
    //! \sa selectedText()
    bool hasSelectedText() const {return selText;}

    //! 返回行 \a line 的缩进字符数。
    //!
    //! \sa setIndentation()
    int indentation(int line) const;

    //! 如果启用了缩进引导线显示，则返回 true。
    //!
    //! \sa setIndentationGuides()
    bool indentationGuides() const;

    //! 如果缩进使用制表符和空格而不仅仅是空格创建，则返回 true。默认值为 true。
    //!
    //! \sa setIndentationsUseTabs()
    bool indentationsUseTabs() const;

    //! 返回缩进宽度（以字符为单位）。默认值为 0，这意味着实际使用的是 tabWidth() 返回的值。
    //!
    //! \sa setIndentationWidth(), tabWidth()
    int indentationWidth() const;

    //! 使用样式 \a style 和指示器编号 \a indicatorNumber 定义一种指示器类型。
    //! 如果 \a indicatorNumber 为 -1，则会自动分配指示器编号。返回指示器编号，
    //! 如果定义了太多类型的指示器，则返回 -1。
    //!
    //! 指示器用于在样式之上显示附加信息。例如，它们可以通过在文本下方绘制线条或
    //! 在文本周围绘制框来显示语法错误、已弃用的名称和错误的缩进。
    //!
    //! 一次最多可以定义 32 种类型的指示器。前 8 种通常由词法分析器使用。默认情况下，
    //! 指示器编号 0 是深绿色的 SquiggleIndicator，1 是蓝色的 TTIndicator，2 是红色的 PlainIndicator。
    int indicatorDefine(IndicatorStyle style, int indicatorNumber = -1);

    //! 如果指示器 \a indicatorNumber 绘制在文本下方（即背景中），则返回 true。默认值为 false。
    //!
    //! \sa setIndicatorDrawUnder()
    bool indicatorDrawUnder(int indicatorNumber) const;

    //! 如果调用提示当前处于活动状态，则返回 true。
    bool isCallTipActive() const;

    //! 如果自动完成或用户定义列表当前处于活动状态，则返回 true。
    bool isListActive() const;

    //! 如果文本已被修改，则返回 true。
    //!
    //! \sa setModified(), modificationChanged()
    bool isModified() const;

    //! 如果文本编辑是只读的，则返回 true。
    //!
    //! \sa setReadOnly()
    bool isReadOnly() const;

    //! 如果有可以重做的操作，则返回 true。
    //!
    //! \sa redo()
    bool isRedoAvailable() const;

    //! 如果有可以撤销的操作，则返回 true。
    //!
    //! \sa undo()
    bool isUndoAvailable() const;

    //! Returns true if text is interpreted as being UTF8 encoded.  The default
    //! is to interpret the text as Latin1 encoded.
    //!
    //! \sa setUtf8()
    bool isUtf8() const;

    //! Returns true if character \a ch is a valid word character.
    //!
    //! \sa wordCharacters()
    bool isWordCharacter(char ch) const;

    //! Returns the line which is at \a point pixel coordinates or -1 if there
    //! is no line at that point.
    int lineAt(const QPoint &point) const;

    //! QScintilla uses the combination of a line number and a character index
    //! from the start of that line to specify the position of a character
    //! within the text.  The underlying Scintilla instead uses a byte index
    //! from the start of the text.  This will convert the \a position byte
    //! index to the \a *line line number and \a *index character index.
    //!
    //! \sa positionFromLineIndex()
    void lineIndexFromPosition(int position, int *line, int *index) const;

    //! 返回行 \a line 的长度（以字节为单位），如果不存在该行则返回 -1。要获取字符长度，请使用 text(line).length()。
    int lineLength(int line) const;

    //! 返回文本的行数。
    int lines() const;

    //! 返回文本编辑器文本的长度（以字节为单位）。要获取字符长度，请使用 text().length()。
    int length() const;

    //! 返回用于样式化文本的当前语言词法分析器。如果为 0，则禁用语法样式化。
    //!
    //! \sa setLexer()
    QsciLexer *lexer() const;

    //! 返回边距 \a margin 的背景颜色。
    //!
    //! \sa setMarginBackgroundColor()
    QColor marginBackgroundColor(int margin) const;

    //! 如果边距 \a margin 启用了行号，则返回 true。
    //!
    //! \sa setMarginLineNumbers(), marginType(), SCI_GETMARGINTYPEN
    bool marginLineNumbers(int margin) const;

    //! 返回边距 \a margin 的标记掩码。
    //!
    //! \sa setMarginMask(), QsciMarker, SCI_GETMARGINMASKN
    int marginMarkerMask(int margin) const;

    //! 返回边距选项。默认值为 MoNone。
    //!
    //! \sa setMarginOptions(), MoNone, MoSublineSelect.
    int marginOptions() const;

    //! 如果边距 \a margin 对鼠标点击敏感，则返回 true。
    //!
    //! \sa setMarginSensitivity(), marginClicked(), SCI_GETMARGINTYPEN
    bool marginSensitivity(int margin) const;

    //! 返回边距 \a margin 的类型。
    //!
    //! \sa setMarginType(), SCI_GETMARGINTYPEN
    MarginType marginType(int margin) const;

    //! 返回边距 \a margin 的宽度（以像素为单位）。
    //!
    //! \sa setMarginWidth(), SCI_GETMARGINWIDTHN
    int marginWidth(int margin) const;

    //! 返回边距的数量。
    //!
    //! \sa setMargins()
    int margins() const;

    //! 使用符号 \a sym 和标记编号 \a markerNumber 定义一种标记类型。如果 \a markerNumber 为 -1，
    //! 则会自动分配标记编号。返回标记编号，如果定义了太多类型的标记，则返回 -1。
    //!
    //! 标记是小的几何符号和字符，例如用于指示当前行或在调试器中指示断点。
    //! 如果边距宽度为 0，则不会绘制其标记，但其背景颜色会影响相应文本行的背景颜色。
    //!
    //! 一次最多可以定义 32 种类型的标记，每一行文本都有一组与其关联的标记实例。
    //! 标记根据其数字标识符绘制。标记会尝试通过跟踪其行开始位置的移动来与其文本一起移动。
    //! 例如，当删除一行时，其标记会添加到前一行的标记中。
    //!
    //! 每种标记类型由标记编号标识。每个标记实例由标记句柄标识。
    int markerDefine(MarkerSymbol sym, int markerNumber = -1);

    //! 使用字符 \a ch 和标记编号 \a markerNumber 定义一种标记。
    //! 如果 \a markerNumber 为 -1，则会自动分配标记编号。返回标记编号，如果定义了太多标记，则返回 -1。
    int markerDefine(char ch, int markerNumber = -1);

    //! 使用pixmap \a pm 的副本和标记编号 \a markerNumber 定义一种标记。
    //! 如果 \a markerNumber 为 -1，则会自动分配标记编号。返回标记编号，如果定义了太多标记，则返回 -1。
    int markerDefine(const QPixmap &pm, int markerNumber = -1);

    //! 使用图像 \a im 的副本和标记编号 \a markerNumber 定义一种标记。
    //! 如果 \a markerNumber 为 -1，则会自动分配标记编号。返回标记编号，如果定义了太多标记，则返回 -1。
    int markerDefine(const QImage &im, int markerNumber = -1);

    //! 向行号 \a linenr 添加一个标记编号为 \a markerNumber 的标记实例。
    //! 返回可用于跟踪标记位置的句柄，如果 \a markerNumber 无效，则返回 -1。
    //!
    //! \sa markerDelete(), markerDeleteAll(), markerDeleteHandle()
    int markerAdd(int linenr, int markerNumber);

    //! 返回行号 \a linenr 上的标记编号的 32 位掩码。
    //!
    //! \sa markerAdd()
    unsigned markersAtLine(int linenr) const;

    //! 删除行 \a linenr 中所有标记编号为 \a markerNumber 的标记。
    //! 如果 \a markerNumber 为 -1，则删除行 \a linenr 中的所有标记。
    //!
    //! \sa markerAdd(), markerDeleteAll(), markerDeleteHandle()
    void markerDelete(int linenr, int markerNumber = -1);

    //! 删除所有标记编号为 \a markerNumber 的标记。
    //! 如果 \a markerNumber 为 -1，则删除所有标记。
    //!
    //! \sa markerAdd(), markerDelete(), markerDeleteHandle()
    void markerDeleteAll(int markerNumber = -1);

    //! 删除具有标记句柄 \a mhandle 的标记实例。
    //!
    //! \sa markerAdd(), markerDelete(), markerDeleteAll()
    void markerDeleteHandle(int mhandle);

    //! 返回包含具有标记句柄 \a mhandle 的标记实例的行号。
    int markerLine(int mhandle) const;

    //! 返回下一个包含标记的 32 位掩码中至少一个标记的行号。
    //! \a linenr 是开始搜索的行号。\a mask 是要搜索的标记掩码。
    //!
    //! \sa markerFindPrevious()
    int markerFindNext(int linenr, unsigned mask) const;

    //! 返回上一个包含标记的 32 位掩码中至少一个标记的行号。
    //! \a linenr 是开始搜索的行号。\a mask 是要搜索的标记掩码。
    //!
    //! \sa markerFindNext()
    int markerFindPrevious(int linenr, unsigned mask) const;

    //! 如果用户输入的文本将覆盖现有文本，则返回 true。
    //!
    //! \sa setOverwriteMode()
    bool overwriteMode() const;

    //! 返回小部件的纸张（即背景）颜色。
    //!
    //! \sa setPaper()
    QColor paper() const;

    //! QScintilla 使用行号和该行开始的字符索引的组合来指定文本中字符的位置。
    //! 底层的 Scintilla 则使用从文本开始的字节索引。此函数将返回对应于
    //! \a line 行号和 \a index 字符索引的字节索引。
    //!
    //! \sa lineIndexFromPosition()
    int positionFromLineIndex(int line, int index) const;

    //! 从 \a io 设备读取当前文档，如果没有错误则返回 true。
    //!
    //! \sa write()
    bool read(QIODevice *io);

    //! 重新着色文档中从 \a start 到 \a end 位置之间的内容。
    //! \a start 默认值为文档开始，\a end 默认值为文档结束。
    virtual void recolor(int start = 0, int end = -1);

    //! 使用 ID \a id 注册图像 \a pm。注册的图像可以显示在自动完成列表中。
    //!
    //! \sa clearRegisteredImages(), QsciLexer::apiLoad()
    void registerImage(int id, const QPixmap &pm);

    //! 使用 ID \a id 注册图像 \a im。注册的图像可以显示在自动完成列表中。
    //!
    //! \sa clearRegisteredImages(), QsciLexer::apiLoad()
    void registerImage(int id, const QImage &im);

    //! 用 \a replaceStr 替换当前选择，该选择由之前调用 findFirst()、
    //! findFirstInSelection() 或 findNext() 设置。
    //!
    //! \sa cancelFind(), findFirst(), findFirstInSelection(), findNext()
    virtual void replace(const QString &replaceStr);

    //! 将折叠边距颜色重置为默认值。
    //!
    //! \sa setFoldMarginColors()
    void resetFoldMarginColors();

    //! 将活动热点区域的背景颜色重置为默认值。
    //!
    //! \sa setHotspotBackgroundColor(), resetHotspotForegroundColor()
    void resetHotspotBackgroundColor();

    //! 将活动热点区域的前景颜色重置为默认值。
    //!
    //! \sa setHotspotForegroundColor(), resetHotspotBackgroundColor()
    void resetHotspotForegroundColor();

    //! 获取假设的文档宽度（以像素为单位）。
    //!
    //! \sa setScrollWidth(), setScrollWidthTracking()
    int scrollWidth() const;

    //! 如果启用了滚动宽度跟踪，则返回 true。
    //!
    //! \sa scrollWidth(), setScrollWidthTracking()
    bool scrollWidthTracking() const;

    //! 折叠边距可以绘制为两种颜色 \a fore 和 \a back 的一像素大小的棋盘格图案。
    //!
    //! \sa resetFoldMarginColors()
    void setFoldMarginColors(const QColor &fore, const QColor &back);

    //! 设置注释的显示样式。默认值为 AnnotationStandard。
    //!
    //! \sa annotationDisplay()
    void setAnnotationDisplay(AnnotationDisplay display);

    //! 启用填充字符的使用，可以是显式设置的字符或词法分析器设置的字符。默认情况下，填充字符处于禁用状态。
    //!
    //! \sa autoCompletionFillupsEnabled(), setAutoCompletionFillups()
    void setAutoCompletionFillupsEnabled(bool enabled);

    //! 填充字符是指在显示自动完成列表时输入的字符，它会导致将列表中当前选择的项目添加到文本中，后跟填充字符。
    //! \a fillups 是填充字符集。如果已设置语言词法分析器，则会忽略此设置，由词法分析器定义填充字符。
    //! 默认情况下，未设置任何填充字符。
    //!
    //! \sa autoCompletionFillupsEnabled(), setAutoCompletionFillupsEnabled()
    void setAutoCompletionFillups(const char *fillups);

    //! 单词分隔符是一组字符，输入这些字符时会导致显示自动完成列表。
    //! 如果已设置语言词法分析器，则会忽略此设置，由词法分析器定义单词分隔符。
    //! 默认情况下，未设置任何单词分隔符。
    //!
    //! \sa setAutoCompletionThreshold()
    void setAutoCompletionWordSeparators(const QStringList &separators);

    //! 将调用提示的背景颜色设置为 \a col。默认值为白色。
    void setCallTipsBackgroundColor(const QColor &col);

    //! 将调用提示的前景颜色设置为 \a col。默认值为中灰色。
    void setCallTipsForegroundColor(const QColor &col);

    //! 将调用提示文本的高亮颜色设置为 \a col。默认值为深蓝色。
    void setCallTipsHighlightColor(const QColor &col);

    //! 设置当前调用提示位置。默认值为 CallTipsBelowText。
    //!
    //! \sa callTipsPosition()
    void setCallTipsPosition(CallTipsPosition position);

    //! 设置当前调用提示样式。默认值为 CallTipsNoContext。
    //!
    //! \sa callTipsStyle()
    void setCallTipsStyle(CallTipsStyle style);

    //! 设置显示的调用提示的最大数量为 \a nr。如果最大数量为 0，则显示所有适用的调用提示。
    //! 如果最大数量为 -1，则会显示一个调用提示，并带有上下箭头，允许用户滚动查看完整列表。
    //! 默认值为 -1。
    //!
    //! \sa callTipsVisible()
    void setCallTipsVisible(int nr);

    //! 将 \a folds 行号列表中的每一行设置为收缩折叠。这通常用于恢复文档的折叠状态。
    //!
    //! \sa contractedFolds()
    void setContractedFolds(const QList<int> &folds);

    //! 附加文档 \a document，替换当前附加的文档。
    //!
    //! \sa document()
    void setDocument(const QsciDocument &document);

    //! 将 \a colnr 添加到显示垂直线的列中。边缘模式必须设置为 EdgeMultipleLines。
    //!
    //! \sa clearEdgeColumns()
    void addEdgeColumn(int colnr, const QColor &col);

    //! 移除之前通过调用 addEdgeColumn() 添加的所有列。
    //!
    //! \sa addEdgeColumn()
    void clearEdgeColumns();

    //! 设置用于显示行超出 setEdgeColumn() 设置的长度的标记颜色。
    //!
    //! \sa edgeColor(), setEdgeColumn
    void setEdgeColor(const QColor &col);

    //! 设置列号，超过此列的行被视为长行。
    //!
    //! \sa edgeColumn()
    void setEdgeColumn(int colnr);

    //! 设置边缘模式，用于确定如何标记长行。
    //!
    //! \sa edgeMode()
    void setEdgeMode(EdgeMode mode);

    //! 设置第一行可见行的行号为 \a linenr。
    //!
    //! \sa firstVisibleLine()
    void setFirstVisibleLine(int linenr);

    //! 根据 \a under 启用或禁用指示器 \a indicatorNumber 是否在文本下方或上方绘制（即在背景或前景中）。
    //! 如果 \a indicatorNumber 为 -1，则设置所有指示器的状态。
    //!
    //! \sa indicatorDrawUnder()
    void setIndicatorDrawUnder(bool under, int indicatorNumber = -1);

    //! 将指示器 \a indicatorNumber 的前景颜色设置为 \a col。
    //! 如果 \a indicatorNumber 为 -1，则设置所有指示器的颜色。
    void setIndicatorForegroundColor(const QColor &col, int indicatorNumber = -1);

    //! 将指示器 \a indicatorNumber 在鼠标悬停或光标移入时的前景颜色设置为 \a col。
    //! 如果 \a indicatorNumber 为 -1，则设置所有指示器的颜色。
    void setIndicatorHoverForegroundColor(const QColor &col, int indicatorNumber = -1);

    //! 将指示器 \a indicatorNumber 在鼠标悬停或光标移入时的样式设置为 \a style。
    //! 如果 \a indicatorNumber 为 -1，则设置所有指示器的样式。
    void setIndicatorHoverStyle(IndicatorStyle style, int indicatorNumber = -1);

    //! 将指示器 \a indicatorNumber 的轮廓颜色设置为 \a col。
    //! 如果 \a indicatorNumber 为 -1，则设置所有指示器的颜色。
    //! 目前只有颜色的 alpha 值有任何影响。
    void setIndicatorOutlineColor(const QColor &col, int indicatorNumber = -1);

    //! 将边距 \a margin 的背景颜色设置为 \a col。
    //!
    //! \sa marginBackgroundColor()
    void setMarginBackgroundColor(int margin, const QColor &col);

    //! 设置边距选项为 \a options。
    //!
    //! \sa marginOptions(), MoNone, MoSublineSelect.
    void setMarginOptions(int options);

    //! 使用样式编号 \a style 设置行 \a line 的边距文本为 \a text。
    void setMarginText(int line, const QString &text, int style);

    //! 使用样式 \a style 设置行 \a line 的边距文本为 \a text。
    void setMarginText(int line, const QString &text, const QsciStyle &style);

    //! 设置行 \a line 的边距文本为带样式的文本 \a text。
    void setMarginText(int line, const QsciStyledText &text);

    //! 设置行 \a line 的边距文本为带样式的文本列表 \a text。
    void setMarginText(int line, const QList<QsciStyledText> &text);

    //! 设置边距 \a margin 的类型为 \a type。
    //!
    //! \sa marginType(), SCI_SETMARGINTYPEN
    void setMarginType(int margin, MarginType type);

    //! 移除行 \a line 上的边距文本。如果 \a line 为负值，则移除所有边距文本。
    void clearMarginText(int line = -1);

    //! 设置边距的数量为 \a margins。
    //!
    //! \sa margins()
    void setMargins(int margins);

    //! 设置标记 \a markerNumber 的背景颜色（包括 alpha 通道）为 \a col。
    //! 如果 \a markerNumber 为 -1，则设置所有标记的颜色。默认值为白色。
    //!
    //! \sa setMarkerForegroundColor()
    void setMarkerBackgroundColor(const QColor &col, int markerNumber = -1);

    //! 设置标记 \a markerNumber 的前景颜色为 \a col。如果 \a markerNumber 为 -1，
    //! 则设置所有标记的颜色。默认值为黑色。
    //!
    //! \sa setMarkerBackgroundColor()
    void setMarkerForegroundColor(const QColor &col, int markerNumber = -1);

    //! 设置用于显示匹配括号的背景颜色为 \a col。如果使用指示器，则忽略此设置。
    //! 默认值为白色。
    //!
    //! \sa setMatchedBraceForegroundColor(), setMatchedBraceIndicator()
    void setMatchedBraceBackgroundColor(const QColor &col);

    //! 设置用于显示匹配括号的前景颜色为 \a col。如果使用指示器，则忽略此设置。
    //! 默认值为红色。
    //!
    //! \sa setMatchedBraceBackgroundColor(), setMatchedBraceIndicator()
    void setMatchedBraceForegroundColor(const QColor &col);

    //! 设置用于显示匹配括号的指示器为 \a indicatorNumber。默认不使用指示器。
    //!
    //! \sa resetMatchedBraceIndicator(), setMatchedBraceBackgroundColor()
    void setMatchedBraceIndicator(int indicatorNumber);

    //! 停止使用指示器来显示匹配括号。
    //!
    //! \sa setMatchedBraceIndicator()
    void resetMatchedBraceIndicator();

    //! 出于性能考虑，QScintilla 不会测量文档的显示宽度来确定水平滚动条的属性。
    //! 相反，它使用一个假定的宽度。此函数将 QScintilla 假定的文档宽度（以像素为单位）设置为 \a pixelWidth。
    //! 默认值为
    //! 2000.
    //!
    //! \sa scrollWidth(), setScrollWidthTracking()
    void setScrollWidth(int pixelWidth);

    //! 如果启用了滚动宽度跟踪，则会调整滚动宽度以确保当前显示的所有行都可以完全滚动。
    //! 此模式永远不会将滚动宽度调整为更窄。此函数设置滚动宽度跟踪为 \a enabled。
    //!
    //! \sa setScrollWidth(), scrollWidthTracking()
    void setScrollWidthTracking(bool enabled);

    //! 设置当空白可见时绘制制表符的模式为 \a mode。默认使用箭头。
    //!
    //! \sa tabDrawMode()
    void setTabDrawMode(TabDrawMode mode);

    //! 设置用于显示不匹配括号的背景颜色为 \a col。如果使用指示器，则忽略此设置。
    //! 默认值为白色。
    //!
    //! \sa setUnmatchedBraceForegroundColor(), setUnmatchedBraceIndicator()
    void setUnmatchedBraceBackgroundColor(const QColor &col);

    //! 设置用于显示不匹配括号的前景颜色为 \a col。如果使用指示器，则忽略此设置。
    //! 默认值为蓝色。
    //!
    //! \sa setUnmatchedBraceBackgroundColor(), setUnmatchedBraceIndicator()
    void setUnmatchedBraceForegroundColor(const QColor &col);

    //! 设置用于显示不匹配括号的指示器为 \a indicatorNumber。默认不使用指示器。
    //!
    //! \sa resetUnmatchedBraceIndicator(), setUnmatchedBraceBackgroundColor()
    void setUnmatchedBraceIndicator(int indicatorNumber);

    //! 停止使用指示器来显示不匹配括号。
    //!
    //! \sa setUnmatchedBraceIndicator()
    void resetUnmatchedBraceIndicator();

    //! 设置行换行时显示的视觉标志。\a endFlag 确定行尾标志是否显示以及显示位置。
    //! \a startFlag 确定行首标志是否显示以及显示位置。\a indent 是换行缩进的字符数。
    //! 默认不显示任何视觉标志。
    void setWrapVisualFlags(WrapVisualFlag endFlag,
            WrapVisualFlag startFlag = WrapFlagNone, int indent = 0);

    //! 返回选中文本，如果当前没有选中文本则返回空字符串。
    //!
    //! \sa hasSelectedText()
    QString selectedText() const;

    //! Returns whether or not the selection is drawn up to the right hand
    //! border.
    //!
    //! \sa setSelectionToEol()
    bool selectionToEol() const;

    //! 设置活动热点区域的背景颜色为 \a col。
    //!
    //! \sa resetHotspotBackgroundColor(), setHotspotForegroundColor()
    void setHotspotBackgroundColor(const QColor &col);

    //! 设置活动热点区域的前景颜色为 \a col。
    //!
    //! \sa resetHotspotForegroundColor(), setHotspotBackgroundColor()
    void setHotspotForegroundColor(const QColor &col);

    //! 根据 \a enable 启用或禁用活动热点区域的下划线。默认值为 false。
    void setHotspotUnderline(bool enable);

    //! 根据 \a enable 启用或禁用热点区域换行到后续行。默认值为 true。
    void setHotspotWrap(bool enable);

    //! 设置选择是否绘制到右侧边界。如果选择绘制到边界，则设置 \a filled。
    //!
    //! \sa selectionToEol()
    void setSelectionToEol(bool filled);

    //! 设置添加到文本基线上方行高的额外空间为 \a extra。
    //!
    //! \sa extraAscent(), setExtraDescent()
    void setExtraAscent(int extra);

    //! 设置添加到文本基线下方行高的额外空间为 \a extra。
    //!
    //! \sa extraDescent(), setExtraAscent()
    void setExtraDescent(int extra);

    //! 如果 \a overwrite 为 true，则用户输入的文本将覆盖现有文本。
    //!
    //! \sa overwriteMode()
    void setOverwriteMode(bool overwrite);

    //! 设置可见空白的背景颜色为 \a col。如果 \a col 是无效颜色（默认），则使用当前词法分析器指定的颜色。
    void setWhitespaceBackgroundColor(const QColor &col);

    //! 设置可见空白的前景颜色为 \a col。如果 \a col 是无效颜色（默认），则使用当前词法分析器指定的
    //! current lexer is used.
    void setWhitespaceForegroundColor(const QColor &col);

    //! Sets the size of the dots used to represent visible whitespace.
    //!
    //! \sa whitespaceSize()
    void setWhitespaceSize(int size);

    //! 设置行换行缩进模式为 \a mode。默认值为 WrapIndentFixed。
    //!
    //! \sa wrapIndentMode()
    void setWrapIndentMode(WrapIndentMode mode);

    //! 显示用户定义的列表，该列表可以像自动完成列表一样进行交互。\a id 是列表的标识符，
    //! 它作为参数传递给 userListActivated() 信号，并且必须至少为 1。\a list 是填充列表的文本。
    //!
    //! \sa cancelList(), isListActive(), userListActivated()
    void showUserList(int id, const QStringList &list);

    //! 返回标准命令集。
    QsciCommandSet *standardCommands() const {return stdCmds;}

    //! 返回当空白可见时绘制制表符的模式。
    //!
    //! \sa setTabDrawMode()
    TabDrawMode tabDrawMode() const;

    //! 如果制表键缩进一行而不是插入制表符，则返回 true。默认值为 true。
    //!
    //! \sa setTabIndents(), backspaceUnindents(), setBackspaceUnindents()
    bool tabIndents() const;

    //! 返回制表符宽度（以字符为单位）。默认值为 8。
    //!
    //! \sa setTabWidth()
    int tabWidth() const;

    //! 返回当前文档的文本。
    //!
    //! \sa setText()
    QString text() const;

    //! \overload
    //!
    //! 返回行 \a line 的文本。
    //!
    //! \sa setText()
    QString text(int line) const;

    //! \overload
    //!
    //! 返回位置 \a start 和 \a end 之间的文本。这通常由 QsciLexerCustom::styleText() 使用。
    //!
    //! \sa bytes(), setText()
    QString text(int start, int end) const;

    //! Returns the height in pixels of the text in line number \a linenr.
    int textHeight(int linenr) const;

    //! 返回用于表示可见空白的点的大小。
    //!
    //! \sa setWhitespaceSize()
    int whitespaceSize() const;

    //! 返回空白的可见性。
    //!
    //! \sa setWhitespaceVisibility()
    WhitespaceVisibility whitespaceVisibility() const;

    //! 返回位于行号 \a line 和字符索引 \a index 处的单词。
    QString wordAtLineIndex(int line, int index) const;

    //! 返回位于像素坐标 \a point 处的单词。
    QString wordAtPoint(const QPoint &point) const;

    //! 返回当前语言词法分析器定义的有效单词字符集。如果没有当前词法分析器，则该集合包含
    //! 下划线、数字和所有大小写字母字符。
    //!
    //! \sa isWordCharacter()
    const char *wordCharacters() const;

    //! 返回行换行模式。
    //!
    //! \sa setWrapMode()
    WrapMode wrapMode() const;

    //! 返回行换行缩进模式。
    //!
    //! \sa setWrapIndentMode()
    WrapIndentMode wrapIndentMode() const;

    //! 将当前文档写入 \a io 设备，如果没有错误则返回 true。
    //!
    //! \sa read()
    bool write(QIODevice *io) const;

public slots:
    //! 将文本 \a text 追加到文本编辑器的末尾。请注意，此函数会清除撤销/重做历史记录。
    virtual void append(const QString &text);

    //! 基于任何已安装的 API、文档的当前内容以及光标左侧的字符显示自动完成列表。
    //!
    //! \sa autoCompleteFromAPIs(), autoCompleteFromDocument()
    virtual void autoCompleteFromAll();

    //! Display an auto-completion list based on any installed APIs and the
    //! characters immediately to the left of the cursor.
    //!
    //! \sa autoCompleteFromAll(), autoCompleteFromDocument(),
    //! setAutoCompletionAPIs()
    virtual void autoCompleteFromAPIs();

    //! 基于文档的当前内容和光标左侧的字符显示自动完成列表。
    //!
    //! \sa autoCompleteFromAll(), autoCompleteFromAPIs()
    virtual void autoCompleteFromDocument();

    //! 基于光标左侧的字符显示调用提示。
    virtual void callTip();

    //! 删除文本编辑器中的所有文本。
    virtual void clear();

    //! 将任何选中文本复制到剪贴板。
    //!
    //! \sa copyAvailable(), cut(), paste()
    virtual void copy();

    //! 将任何选中文本复制到剪贴板，然后删除该文本。
    //!
    //! \sa copy(), paste()
    virtual void cut();

    //! 确保光标可见。
    virtual void ensureCursorVisible();

    //! 确保行号 \a line 可见。
    virtual void ensureLineVisible(int line);

    //! 如果当前有任何行被折叠，则展开所有行。否则折叠所有行。这与按住 Shift 和 Control 键
    //! 并在折叠边距中单击具有相同的效果。如果未设置 \a children（默认），则只影响顶级折叠点，
    //! 否则所有折叠点的状态都会改变。
    virtual void foldAll(bool children = false);

    //! 如果行 \a line 被折叠，则展开它。否则折叠它。这与在折叠边距中单击具有相同的效果。
    virtual void foldLine(int line);

    //! 将行 \a line 的缩进增加一个缩进宽度。
    //!
    //! \sa unindent()
    virtual void indent(int line);

    //! Insert the text \a text at the current position.
    virtual void insert(const QString &text);

    //! Insert the text \a text in the line \a line at the position
    //! \a index.
    virtual void insertAt(const QString &text, int line, int index);

    //! 如果光标位于括号字符的任一侧，则将其移动到对应括号的位置。
    virtual void moveToMatchingBrace();

    //! 将剪贴板中的任何文本粘贴到文本编辑器的当前光标位置。
    //!
    //! \sa copy(), cut()
    virtual void paste();

    //! 重做最后一次更改或更改序列。
    //!
    //! \sa isRedoAvailable()
    virtual void redo();

    //! 移除任何选中文本。
    //!
    //! \sa replaceSelectedText()
    virtual void removeSelectedText();

    //! 用 \a text 替换任何选中文本。
    //!
    //! \sa removeSelectedText()
    virtual void replaceSelectedText(const QString &text);

    //! 将选中文本的背景颜色重置为默认值。
    //!
    //! \sa setSelectionBackgroundColor(), resetSelectionForegroundColor()
    virtual void resetSelectionBackgroundColor();

    //! 将选中文本的前景颜色重置为默认值。
    //!
    //! \sa setSelectionForegroundColor(), resetSelectionBackgroundColor()
    virtual void resetSelectionForegroundColor();

    //! 如果 \a select 为 true（默认），则选中所有文本。如果 \a select 为 false，
    //! 则取消选中当前的任何选中文本。
    virtual void selectAll(bool select = true);

    //! 如果光标位于括号字符的任一侧，则将其移动到对应括号的位置，并选中括号之间的文本。
    virtual void selectToMatchingBrace();

    //! 如果 \a cs 为 true，则自动完成列表区分大小写。默认值为 true。请注意，设置词法分析器
    //! 可能会更改大小写敏感性。
    //!
    //! \sa autoCompletionCaseSensitivity()
    virtual void setAutoCompletionCaseSensitivity(bool cs);

    //! If \a replace is true then when an item from an auto-completion list is
    //! selected, the rest of the word to the right of the current cursor is
    //! removed.  The default is false.
    //!
    //! \sa autoCompletionReplaceWord()
    virtual void setAutoCompletionReplaceWord(bool replace);

    //! 如果 \a single 为 true，则当自动完成列表中只有一个条目时，它会被自动使用且不显示列表。
    //! 这仅在显式请求自动完成（使用 autoCompleteFromAPIs() 和 autoCompleteFromDocument()）时生效，
    //! 在用户输入触发自动完成时无效。默认值为 false。请注意，此函数已弃用，应使用
    //! setAutoCompletionUseSingle() 代替。
    //!
    //! \sa autoCompletionShowSingle()
    virtual void setAutoCompletionShowSingle(bool single);

    //! 设置在用户输入时自动显示自动完成列表的来源为 \a source。默认值为 AcsNone，即禁用状态。
    //!
    //! \sa autoCompletionSource()
    virtual void setAutoCompletionSource(AutoCompletionSource source);

    //! 设置在用户输入时自动显示自动完成列表的阈值为 \a thresh。阈值是用户必须输入的字符数，
    //! 达到此数量后才显示列表。如果阈值小于或等于 0，则列表被禁用。默认值为 -1。
    //!
    //! \sa autoCompletionThreshold(), setAutoCompletionWordSeparators()
    virtual void setAutoCompletionThreshold(int thresh);

    //! 设置自动完成列表只有一个条目时的行为。默认值为 AcusNever。
    //!
    //! \sa autoCompletionUseSingle()
    virtual void setAutoCompletionUseSingle(AutoCompletionUseSingle single);

    //! 如果 \a autoindent 为 true，则启用自动缩进。默认值为 false。
    //!
    //! \sa autoIndent()
    virtual void setAutoIndent(bool autoindent);

    //! 设置括号匹配模式为 \a bm。默认值为 NoBraceMatching。
    //!
    //! \sa braceMatching()
    virtual void setBraceMatching(BraceMatch bm);

    //! 如果 \a deindent 为 true，则退格键将取消一行的缩进，而不是删除字符。
    //!
    //! \sa backspaceUnindents(), tabIndents(), setTabIndents()
    virtual void setBackspaceUnindents(bool unindent);

    //! Sets the foreground colour of the caret to \a col.
    virtual void setCaretForegroundColor(const QColor &col);

    //! Sets the background colour, including the alpha component, of the line
    //! containing the caret to \a col.
    //!
    //! \sa setCaretLineVisible()
    virtual void setCaretLineBackgroundColor(const QColor &col);

    //! 设置包含光标的行的边框宽度为 \a width。
    virtual void setCaretLineFrameWidth(int width);

    //! 根据 \a enable 启用或禁用包含光标的行的背景颜色。
    //!
    //! \sa setCaretLineBackgroundColor()
    virtual void setCaretLineVisible(bool enable);

    //! 设置光标的宽度为 \a width 像素。\a width 为 0 时使光标不可见。
    virtual void setCaretWidth(int width);

    //! 小部件的文本（即前景）颜色设置为 \a c。如果已设置语言词法分析器，则此设置无效。
    //!
    //! \sa color()
    virtual void setColor(const QColor &c);

    //! 将光标设置到行 \a line 的位置 \a index 处。
    //!
    //! \sa getCursorPosition()
    virtual void setCursorPosition(int line, int index);

    //! 设置行尾模式为 \a mode。默认值为平台的自然模式。
    //!
    //! \sa eolMode()
    virtual void setEolMode(EolMode mode);

    //! 如果 \a visible 为 true，则显示行尾标记。默认情况下它们是不可见的。
    //!
    //! \sa eolVisibility()
    virtual void setEolVisibility(bool visible);

    //! 设置边距 \a margin 的折叠样式为 \a fold。默认样式为 NoFoldStyle（即禁用折叠），
    //! 默认边距为 2。
    //!
    //! \sa folding()
    virtual void setFolding(FoldStyle fold, int margin = 2);

    //! 设置行 \a line 的缩进为 \a indentation 个字符。
    //!
    //! \sa indentation()
    virtual void setIndentation(int line, int indentation);

    //! Enables or disables, according to \a enable, this display of
    //! indentation guides.
    //!
    //! \sa indentationGuides()
    virtual void setIndentationGuides(bool enable);

    //! 设置缩进指南的背景颜色为 \a col。
    //!
    //! \sa setIndentationGuidesForegroundColor()
    virtual void setIndentationGuidesBackgroundColor(const QColor &col);

    //! 设置缩进指南的前景颜色为 \a col。
    //!
    //! \sa setIndentationGuidesBackgroundColor()
    virtual void setIndentationGuidesForegroundColor(const QColor &col);

    //! 如果 \a tabs 为 true，则使用制表符和空格创建缩进，而不仅仅是空格。
    //!
    //! \sa indentationsUseTabs()
    virtual void setIndentationsUseTabs(bool tabs);

    //! 设置缩进宽度为 \a width 个字符。如果 \a width 为 0，则使用 tabWidth() 返回的值。
    //!
    //! \sa indentationWidth(), tabWidth()
    virtual void setIndentationWidth(int width);

    //! 设置用于为文本设置样式的特定语言词法分析器为 \a lex。如果 \a lex 为 0，
    //! 则禁用语法样式。
    //!
    //! \sa lexer()
    virtual void setLexer(QsciLexer *lexer = 0);

    //! 设置所有边距的背景颜色为 \a col。默认值为灰色。
    //!
    //! \sa setMarginsForegroundColor()
    virtual void setMarginsBackgroundColor(const QColor &col);

    //! 设置所有边距中使用的字体为 \a f。
    virtual void setMarginsFont(const QFont &f);

    //! 设置所有边距的前景颜色为 \a col。默认值为黑色。
    //!
    //! \sa setMarginsBackgroundColor()
    virtual void setMarginsForegroundColor(const QColor &col);

    //! 根据 \a lnrs 启用或禁用在边距 \a margin 中显示行号。
    //!
    //! \sa marginLineNumbers(), setMarginType(), SCI_SETMARGINTYPEN
    virtual void setMarginLineNumbers(int margin, bool lnrs);

    //! Sets the marker mask of margin \a margin to \a mask.  Only those
    //! markers whose bit is set in the mask are displayed in the margin.
    //!
    //! \sa marginMarkerMask(), QsciMarker, SCI_SETMARGINMASKN
    virtual void setMarginMarkerMask(int margin, int mask);

    //! 根据 \a sens 启用或禁用边距 \a margin 对鼠标点击的敏感性。如果用户点击敏感边距，
    //! 将发出 marginClicked() 信号。
    //!
    //! \sa marginSensitivity(), marginClicked(), SCI_SETMARGINSENSITIVEN
    virtual void setMarginSensitivity(int margin, bool sens);

    //! 设置边距 \a margin 的宽度为 \a width 像素。如果边距的宽度为 0，则不显示。
    //!
    //! \sa marginWidth(), SCI_SETMARGINWIDTHN
    virtual void setMarginWidth(int margin, int width);

    //! 设置边距 \a margin 的宽度，使其足够宽以在当前边距字体中显示 \a s。
    //!
    //! \sa marginWidth(), SCI_SETMARGINWIDTHN
    virtual void setMarginWidth(int margin, const QString &s);

    //! 将文本编辑器的修改状态设置为 \a m。请注意，只能清除修改状态（当 \a m 为 false 时）。
    //! 尝试设置修改状态（当 \a m 为 true 时）将被忽略。
    //!
    //! \sa isModified(), modificationChanged()
    virtual void setModified(bool m);

    //! 小部件的纸张（即背景）颜色设置为 \a c。如果已设置语言词法分析器，则此设置无效。
    //!
    //! \sa paper()
    virtual void setPaper(const QColor &c);

    //! 将文本编辑器的只读状态设置为 \a ro。
    //!
    //! \sa isReadOnly()
    virtual void setReadOnly(bool ro);

    //! 设置选择区域，从行 \a lineFrom 的位置 \a indexFrom 开始，到行 \a lineTo 的
    //! 位置 \a indexTo 结束。光标移动到行 \a lineTo 的位置 \a indexTo 处。
    //!
    //! \sa getSelection()
    virtual void setSelection(int lineFrom, int indexFrom, int lineTo,
            int indexTo);

    //! 设置选中文本的背景颜色（包括 alpha 组件）为 \a col。
    //!
    //! \sa resetSelectionBackgroundColor(), setSelectionForegroundColor()
    virtual void setSelectionBackgroundColor(const QColor &col);

    //! Sets the foreground colour of selected text to \a col.
    //!
    //! \sa resetSelectionForegroundColor(), setSelectionBackgroundColor()
    virtual void setSelectionForegroundColor(const QColor &col);

    //! 如果 \a indent 为 true，则制表键将缩进一行，而不是插入制表符。
    //!
    //! \sa tabIndents(), backspaceUnindents(), setBackspaceUnindents()
    virtual void setTabIndents(bool indent);

    //! 设置制表符宽度为 \a width 个字符。
    //!
    //! \sa tabWidth()
    virtual void setTabWidth(int width);

    //! 用 \a text 替换当前所有文本。请注意，此函数会清除撤销/重做历史记录。
    //!
    //! \sa text()
    virtual void setText(const QString &text);

    //! 设置当前文本编码。如果 \a cp 为 true，则使用 UTF8，否则使用 Latin1。
    //!
    //! \sa isUtf8()
    virtual void setUtf8(bool cp);

    //! 设置空白的可见性模式为 \a mode。默认情况下空白是不可见的。
    //!
    //! \sa whitespaceVisibility()
    virtual void setWhitespaceVisibility(WhitespaceVisibility mode);

    //! 设置行换行模式为 \a mode。默认情况下不换行。
    //!
    //! \sa wrapMode()
    virtual void setWrapMode(WrapMode mode);

    //! 撤销最后一次更改或更改序列。
    //!
    //! Scintilla 支持多级撤销和重做。它会继续记录可撤销操作，直到内存耗尽。
    //! 输入或删除的序列被压缩为单个操作，以便在合理的细节级别上更容易撤销和重做。
    //! 操作序列可以组合成作为一个单元撤销的操作。这些序列发生在调用 beginUndoAction()
    //! 和 endUndoAction() 之间。这些序列可以嵌套，只有顶层序列作为单元撤销。
    //!
    //! \sa beginUndoAction(), endUndoAction(), isUndoAvailable()
    virtual void undo();

    //! 将行 \a line 的缩进减少一个缩进宽度。
    //!
    //! \sa indent()
    virtual void unindent(int line);

    //! Zooms in on the text by by making the base font size \a range points
    //! larger and recalculating all font sizes.
    //!
    //! \sa zoomOut(), zoomTo()
    virtual void zoomIn(int range);

    //! \overload
    //!
    //! 通过将基础字体大小增加一磅并重新计算所有字体大小来放大文本。
    virtual void zoomIn();

    //! 通过将基础字体大小减小 \a range 磅并重新计算所有字体大小来缩小文本。
    //!
    //! \sa zoomIn(), zoomTo()
    virtual void zoomOut(int range);

    //! \overload
    //!
    //! 通过将基础字体大小减小一磅并重新计算所有字体大小来缩小文本。
    virtual void zoomOut();

    //! 通过将基础字体大小设置为 \a size 磅并重新计算所有字体大小来缩放文本。
    //!
    //! \sa zoomIn(), zoomOut()
    virtual void zoomTo(int size);

signals:
    //! 每当光标位置改变时，会发出此信号。\a line 包含行号，\a index 包含行内的字符索引。
    void cursorPositionChanged(int line, int index);

    //! 每当文本被选中或取消选中时，会发出此信号。如果文本已被选中，\a yes 为 true；
    //! 如果文本已被取消选中，\a yes 为 false。如果 \a yes 为 true，则可以使用 copy()
    //! 将选择内容复制到剪贴板。如果 \a yes 为 false，则 copy() 不执行任何操作。
    //!
    //! \sa copy(), selectionChanged()
    void copyAvailable(bool yes);

    //! 每当用户点击指示器时，会发出此信号。\a line 是用户点击的行号。\a index 是行内的
    //! 字符索引。\a state 是用户点击时修饰键（Qt::ShiftModifier、Qt::ControlModifier、
    //! Qt::AltModifier 和 Qt::MetaModifier）的状态。
    //!
    //! \sa indicatorReleased()
    void indicatorClicked(int line, int index, Qt::KeyboardModifiers state);

    //! 每当用户在指示器上释放鼠标时，会发出此信号。\a line 是用户点击的行号。
    //! \a index 是行内的字符索引。\a state 是状态
    //! of the modifier keys (Qt::ShiftModifier, Qt::ControlModifier,
    //! Qt::AltModifer and Qt::MetaModifier) when the user released the mouse.
    //!
    //! \sa indicatorClicked()
    void indicatorReleased(int line, int index, Qt::KeyboardModifiers state);

    //! This signal is emitted whenever the number of lines of text changes.
    void linesChanged();

    //! This signal is emitted whenever the user clicks on a sensitive margin.
    //! \a margin 是边距。\a line 是用户点击的行号。\a state 是用户点击时修饰键
    //! （Qt::ShiftModifier、Qt::ControlModifier、Qt::AltModifier 和 Qt::MetaModifier）的状态。
    //!
    //! \sa marginSensitivity(), setMarginSensitivity()
    void marginClicked(int margin, int line, Qt::KeyboardModifiers state);

    //! 每当用户右键点击敏感边距时，会发出此信号。\a margin 是边距。\a line 是用户点击的行号。
    //! \a state 是用户点击时修饰键（Qt::ShiftModifier、Qt::ControlModifier、Qt::AltModifier 和
    //! Qt::MetaModifier）的状态。
    //!
    //! \sa marginSensitivity(), setMarginSensitivity()
    void marginRightClicked(int margin, int line, Qt::KeyboardModifiers state);

    //! 每当用户尝试修改只读文本时，会发出此信号。
    //!
    //! \sa isReadOnly(), setReadOnly()
    void modificationAttempted();

    //! 每当文本的修改状态改变时，会发出此信号。如果文本已被修改，\a m 为 true。
    //!
    //! \sa isModified(), setModified()
    void modificationChanged(bool m);

    //! 每当选择区域改变时，会发出此信号。
    //!
    //! \sa copyAvailable()
    void selectionChanged();

    //! 每当文本编辑器中的文本改变时，会发出此信号。
    void textChanged();

    //! 当用户定义列表中的项目被激活（选中）时，会发出此信号。\a id 是列表标识符。
    //! \a string 是项目的文本。
    //!
    //! \sa showUserList()
    void userListActivated(int id, const QString &string);

protected:
    //! \reimp
    virtual bool event(QEvent *e);

    //! \reimp
    virtual void changeEvent(QEvent *e);

    //! \reimp
    virtual void contextMenuEvent(QContextMenuEvent *e);

    //! \reimp
    virtual void wheelEvent(QWheelEvent *e);

private slots:
    void handleCallTipClick(int dir);
    void handleCharAdded(int charadded);
    void handleIndicatorClick(int pos, int modifiers);
    void handleIndicatorRelease(int pos, int modifiers);
    void handleMarginClick(int pos, int margin, int modifiers);
    void handleMarginRightClick(int pos, int margin, int modifiers);
    void handleModified(int pos, int mtype, const char *text, int len,
            int added, int line, int foldNow, int foldPrev, int token,
            int annotationLinesAdded);
    void handlePropertyChange(const char *prop, const char *val);
    void handleSavePointReached();
    void handleSavePointLeft();
    void handleSelectionChanged(bool yes);
    void handleAutoCompletionSelection();
    void handleUserListSelection(const char *text, int id);

    void handleStyleColorChange(const QColor &c, int style);
    void handleStyleEolFillChange(bool eolfill, int style);
    void handleStyleFontChange(const QFont &f, int style);
    void handleStylePaperChange(const QColor &c, int style);

    void handleUpdateUI(int updated);

    void delete_selection();

private:
    void detachLexer();

    enum IndentState {
        isNone,
        isKeywordStart,
        isBlockStart,
        isBlockEnd
    };

    void maintainIndentation(char ch, long pos);
    void autoIndentation(char ch, long pos);
    void autoIndentLine(long pos, int line, int indent);
    int blockIndent(int line);
    IndentState getIndentState(int line);
    bool rangeIsWhitespace(long spos, long epos);
    int findStyledWord(const char *text, int style, const char *words);

    void checkMarker(int &markerNumber);
    void checkIndicator(int &indicatorNumber);
    static void allocateId(int &id, unsigned &allocated, int min, int max);
    int currentIndent() const;
    int indentWidth() const;
    bool doFind();
    int simpleFind();
    void foldClick(int lineClick, int bstate);
    void foldChanged(int line, int levelNow, int levelPrev);
    void foldExpand(int &line, bool doExpand, bool force = false,
            int visLevels = 0, int level = -1);
    void setFoldMarker(int marknr, int mark = SC_MARK_EMPTY);
    void setLexerStyle(int style);
    void setStylesFont(const QFont &f, int style);
    void setEnabledColors(int style, QColor &fore, QColor &back);

    void braceMatch();
    long checkBrace(long pos, int brace_style, bool &colonMode);
    void gotoMatchingBrace(bool select);

    void startAutoCompletion(AutoCompletionSource acs, bool checkThresh,
            bool choose_single);

    int adjustedCallTipPosition(int ctshift) const;
    bool getSeparator(int &pos) const;
    QString getWord(int &pos) const;
    char getCharacter(int &pos) const;
    bool isStartChar(char ch) const;

    bool ensureRW();
    void insertAtPos(const QString &text, int pos);
    static int mapModifiers(int modifiers);

    QString wordAtPosition(int position) const;

    QByteArray styleText(const QList<QsciStyledText> &styled_text,
            char **styles, int style_offset = 0);

    struct FindState
    {
        enum Status
        {
            Finding,
            FindingInSelection,
            Idle
        };

        FindState() : status(Idle) {}

        Status status;
        QString expr;
        bool wrap;
        bool forward;
        int flags;
        long startpos, startpos_orig;
        long endpos, endpos_orig;
        bool show;
    };

    FindState findState;

    unsigned allocatedMarkers;
    unsigned allocatedIndicators;
    int oldPos;
    int ctPos;
    bool selText;
    FoldStyle fold;
    int foldmargin;
    bool autoInd;
    BraceMatch braceMode;
    AutoCompletionSource acSource;
    int acThresh;
    QStringList wseps;
    const char *wchars;
    CallTipsPosition call_tips_position;
    CallTipsStyle call_tips_style;
    int maxCallTips;
    QStringList ct_entries;
    int ct_cursor;
    QList<int> ct_shifts;
    AutoCompletionUseSingle use_single;
    QPointer<QsciLexer> lex;
    QsciCommandSet *stdCmds;
    QsciDocument doc;
    QColor nl_text_colour;
    QColor nl_paper_colour;
    QByteArray explicit_fillups;
    bool fillups_enabled;

    // 以下允许 QsciListBoxQt 区分自动完成列表和用户列表，并返回自动完成列表的完整选择。
    friend class QsciListBoxQt;

    QString acSelection;
    bool isAutoCompletionList() const;

    void set_shortcut(QAction *action, QsciCommand::Command cmd_id) const;

    QsciScintilla(const QsciScintilla &);
    QsciScintilla &operator=(const QsciScintilla &);
};

#endif
