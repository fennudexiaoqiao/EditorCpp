cmake_minimum_required(VERSION 3.16)

project(EditorCpp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets PrintSupport)
find_package(Qt5 REQUIRED COMPONENTS LinguistTools)
# 设置源文件编码为 UTF-8
if(MSVC)
    # 设置源代码编码为 UTF-8
    add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
    add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
endif()
set(PROJECT_SOURCES
        main.cpp
        MainWindow.cpp
        MainWindow.h
        MainWindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(EditorCpp
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET EditorCpp APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(EditorCpp SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(EditorCpp
            ${PROJECT_SOURCES}
            scripttools_debugging.qrc
            src/InputMethod.cpp src/ListBoxQt.cpp src/ListBoxQt.h src/MacPasteboardMime.cpp src/PlatQt.cpp src/qsciabstractapis.cpp src/qsciapis.cpp src/qscicommand.cpp src/qscicommandset.cpp src/qscidocument.cpp src/qscilexer.cpp src/qscilexercpp.cpp src/qscimacro.cpp src/qsciprinter.cpp src/qsciscintilla.cpp src/qsciscintillabase.cpp src/qscistyle.cpp src/qscistyledtext.cpp src/SciAccessibility.cpp src/SciAccessibility.h src/SciClasses.cpp src/SciClasses.h src/ScintillaQt.cpp src/ScintillaQt.h
            scintilla/src/AutoComplete.cpp scintilla/src/AutoComplete.h scintilla/src/CallTip.cpp scintilla/src/CallTip.h scintilla/src/CaseConvert.cpp scintilla/src/CaseConvert.h scintilla/src/CaseFolder.cpp scintilla/src/CaseFolder.h scintilla/src/Catalogue.cpp scintilla/src/Catalogue.h scintilla/src/CellBuffer.cpp scintilla/src/CellBuffer.h scintilla/src/CharacterCategory.cpp scintilla/src/CharacterCategory.h scintilla/src/CharacterSet.cpp scintilla/src/CharacterSet.h scintilla/src/CharClassify.cpp scintilla/src/CharClassify.h scintilla/src/ContractionState.cpp scintilla/src/ContractionState.h scintilla/src/DBCS.cpp scintilla/src/DBCS.h scintilla/src/Decoration.cpp scintilla/src/Decoration.h scintilla/src/Document.cpp scintilla/src/Document.h scintilla/src/EditModel.cpp scintilla/src/EditModel.h scintilla/src/Editor.cpp scintilla/src/Editor.h scintilla/src/EditView.cpp scintilla/src/EditView.h scintilla/src/ElapsedPeriod.h scintilla/src/FontQuality.h scintilla/src/Indicator.cpp scintilla/src/Indicator.h scintilla/src/IntegerRectangle.h scintilla/src/KeyMap.cpp scintilla/src/KeyMap.h scintilla/src/LexerModule.cpp scintilla/src/LexerModule.h  scintilla/src/LineMarker.cpp scintilla/src/LineMarker.h scintilla/src/MarginView.cpp scintilla/src/MarginView.h scintilla/src/Partitioning.h scintilla/src/PerLine.cpp scintilla/src/PerLine.h scintilla/src/Position.h scintilla/src/PositionCache.cpp scintilla/src/PositionCache.h scintilla/src/RESearch.cpp scintilla/src/RESearch.h scintilla/src/RunStyles.cpp scintilla/src/RunStyles.h scintilla/src/ScintillaBase.cpp scintilla/src/ScintillaBase.h scintilla/src/Selection.cpp scintilla/src/Selection.h scintilla/src/SparseVector.h scintilla/src/SplitVector.h scintilla/src/StringCopy.h scintilla/src/Style.cpp scintilla/src/Style.h scintilla/src/UniConversion.cpp scintilla/src/UniConversion.h scintilla/src/UniqueString.h scintilla/src/ViewStyle.cpp scintilla/src/ViewStyle.h scintilla/src/XPM.cpp scintilla/src/XPM.h
            src/Qsci/qsciabstractapis.h src/Qsci/qsciapis.h
            src/Qsci/qscicommand.h src/Qsci/qscicommandset.h
            src/Qsci/qscidocument.h src/Qsci/qsciglobal.h
            src/Qsci/qscilexer.h src/Qsci/qscilexercpp.h  src/Qsci/qscilexercustom.h src/Qsci/qscimacro.h src/Qsci/qsciprinter.h src/Qsci/qsciscintilla.h src/Qsci/qsciscintillabase.h src/Qsci/qscistyle.h src/Qsci/qscistyledtext.h
            src/qscilexercustom.cpp
            scintilla/src/DefaultLexer.cpp scintilla/src/DefaultLexer.h
        )
endif()
endif()

target_link_libraries(EditorCpp PRIVATE Qt${QT_VERSION_MAJOR}::Widgets  Qt${QT_VERSION_MAJOR}::PrintSupport)
target_include_directories(EditorCpp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/include ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/src)
# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.EditorCpp)
endif()
set_target_properties(EditorCpp PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS EditorCpp
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(EditorCpp)
endif()
