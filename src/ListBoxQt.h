// 这定义了处理 Scintilla 双击回调的 QListBox 专用实现。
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


#include <qmap.h>
#include <qpixmap.h>
#include <qstring.h>

#include "Platform.h"


class QsciSciListBox;


// 这是一个内部类，但由于被公共类引用，因此必须使用 Qsci 前缀而不是放在 Scintilla 命名空间中。
// 不过现在已经没有必要避免这种情况了。
class QsciListBoxQt : public Scintilla::ListBox
{
public:
    // 构造函数
    QsciListBoxQt();

    // 设置列表框的字体
    virtual void SetFont(Scintilla::Font &font);
    
    // 创建列表框
    virtual void Create(Scintilla::Window &parent, int, Scintilla::Point, int,
            bool unicodeMode, int);
    
    // 设置平均字符宽度
    virtual void SetAverageCharWidth(int);
    
    // 设置可见行数
    virtual void SetVisibleRows(int);
    
    // 获取可见行数
    virtual int GetVisibleRows() const;
    
    // 获取期望的矩形区域
    virtual Scintilla::PRectangle GetDesiredRect();
    
    // 获取光标到边缘的距离
    virtual int CaretFromEdge();
    
    // 清空列表
    virtual void Clear();
    
    // 追加项到列表末尾
    virtual void Append(char *s, int type = -1);
    
    // 获取列表长度
    virtual int Length();
    
    // 选择指定索引的项
    virtual void Select(int n);
    
    // 获取当前选中项的索引
    virtual int GetSelection();
    
    // 查找以指定前缀开头的项
    virtual int Find(const char *prefix);
    
    // 获取指定索引项的值
    virtual void GetValue(int n, char *value, int len);
    
    // 对列表项进行排序
    virtual void Sort();
    
    // 注册 XPM 图像
    virtual void RegisterImage(int type, const char *xpm_data);
    
    // 注册 RGBA 图像
    virtual void RegisterRGBAImage(int type, int width, int height,
            const unsigned char *pixelsImage);
    
    // 清除所有注册的图像
    virtual void ClearRegisteredImages();
    
    // 设置列表框委托
    virtual void SetDelegate(Scintilla::IListBoxDelegate *lbDelegate);
    
    // 设置列表内容
    virtual void SetList(const char *list, char separator, char typesep);

    // 处理双击事件
    void handleDoubleClick();
    
    // 处理释放事件
    void handleRelease();

private:
    QsciSciListBox *slb;
    int visible_rows;
    bool utf8;
    Scintilla::IListBoxDelegate *delegate;

    typedef QMap<int, QPixmap> xpmMap;
    xpmMap xset;

    void selectionChanged();
};
