// Scintilla source code edit control
/** @file ScintillaBase.cxx
 ** An enhanced subclass of Editor with calltips, autocomplete and context menu.
 **/
// Copyright 1998-2003 by Neil Hodgson <neilh@scintilla.org>
// The License.txt file describes the conditions under which this software may be distributed.

#include <cstddef>
#include <cstdlib>
#include <cassert>
#include <cstring>

#include <iostream>
#include <ostream>
#include <qdebug.h>
#include <qglobal.h>
#include <stdexcept>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <memory>

#include "Platform.h"

#include "ILoader.h"
#include "ILexer.h"
#include "Scintilla.h"

#ifdef SCI_LEXER
#include "SciLexer.h"
#endif

// #include "PropSetSimple.h"

#ifdef SCI_LEXER
#include "LexerModule.h"
#include "Catalogue.h"
#endif

#include "Position.h"
#include "UniqueString.h"
#include "SplitVector.h"
#include "Partitioning.h"
#include "RunStyles.h"
#include "ContractionState.h"
#include "CellBuffer.h"
#include "CallTip.h"
#include "KeyMap.h"
#include "Indicator.h"
#include "LineMarker.h"
#include "Style.h"
#include "ViewStyle.h"
#include "CharClassify.h"
#include "Decoration.h"
#include "CaseFolder.h"
#include "Document.h"
#include "Selection.h"
#include "PositionCache.h"
#include "EditModel.h"
#include "MarginView.h"
#include "EditView.h"
#include "Editor.h"
#include "AutoComplete.h"
#include "ScintillaBase.h"

using namespace Scintilla;

ScintillaBase::ScintillaBase() {
	displayPopupMenu = SC_POPUP_ALL;
	listType = 0;
	maxListWidth = 0;
	multiAutoCMode = SC_MULTIAUTOC_ONCE;
}

ScintillaBase::~ScintillaBase() {
}

void ScintillaBase::Finalise() {
	Editor::Finalise();
	popup.Destroy();
}

void ScintillaBase::AddCharUTF(const char *s, unsigned int len, bool treatAsDBCS) {
	const bool isFillUp = ac.Active() && ac.IsFillUpChar(*s);
	if (!isFillUp) {
		Editor::AddCharUTF(s, len, treatAsDBCS);
	}
	if (ac.Active()) {
		AutoCompleteCharacterAdded(s[0]);
		// For fill ups add the character after the autocompletion has
		// triggered so containers see the key so can display a calltip.
		if (isFillUp) {
			Editor::AddCharUTF(s, len, treatAsDBCS);
		}
	}
}

void ScintillaBase::Command(int cmdId) {

	switch (cmdId) {

	case idAutoComplete:  	// Nothing to do

		break;

	case idCallTip:  	// Nothing to do

		break;

	case idcmdUndo:
		WndProc(SCI_UNDO, 0, 0);
		break;

	case idcmdRedo:
		WndProc(SCI_REDO, 0, 0);
		break;

	case idcmdCut:
		WndProc(SCI_CUT, 0, 0);
		break;

	case idcmdCopy:
		WndProc(SCI_COPY, 0, 0);
		break;

	case idcmdPaste:
		WndProc(SCI_PASTE, 0, 0);
		break;

	case idcmdDelete:
		WndProc(SCI_CLEAR, 0, 0);
		break;

	case idcmdSelectAll:
		WndProc(SCI_SELECTALL, 0, 0);
		break;
	}
}

int ScintillaBase::KeyCommand(unsigned int iMessage) {
	// Most key commands cancel autocompletion mode
	if (ac.Active()) {
		switch (iMessage) {
			// Except for these
		case SCI_LINEDOWN:
			AutoCompleteMove(1);
			return 0;
		case SCI_LINEUP:
			AutoCompleteMove(-1);
			return 0;
		case SCI_PAGEDOWN:
			AutoCompleteMove(ac.lb->GetVisibleRows());
			return 0;
		case SCI_PAGEUP:
			AutoCompleteMove(-ac.lb->GetVisibleRows());
			return 0;
		case SCI_VCHOME:
			AutoCompleteMove(-5000);
			return 0;
		case SCI_LINEEND:
			AutoCompleteMove(5000);
			return 0;
		case SCI_DELETEBACK:
			DelCharBack(true);
			AutoCompleteCharacterDeleted();
			EnsureCaretVisible();
			return 0;
		case SCI_DELETEBACKNOTLINE:
			DelCharBack(false);
			AutoCompleteCharacterDeleted();
			EnsureCaretVisible();
			return 0;
		case SCI_TAB:
			AutoCompleteCompleted(0, SC_AC_TAB);
			return 0;
		case SCI_NEWLINE:
			AutoCompleteCompleted(0, SC_AC_NEWLINE);
			return 0;

		default:
			AutoCompleteCancel();
		}
	}

	if (ct.inCallTipMode) {
		if (
		    (iMessage != SCI_CHARLEFT) &&
		    (iMessage != SCI_CHARLEFTEXTEND) &&
		    (iMessage != SCI_CHARRIGHT) &&
		    (iMessage != SCI_CHARRIGHTEXTEND) &&
		    (iMessage != SCI_EDITTOGGLEOVERTYPE) &&
		    (iMessage != SCI_DELETEBACK) &&
		    (iMessage != SCI_DELETEBACKNOTLINE)
		) {
			ct.CallTipCancel();
		}
		if ((iMessage == SCI_DELETEBACK) || (iMessage == SCI_DELETEBACKNOTLINE)) {
			if (sel.MainCaret() <= ct.posStartCallTip) {
				ct.CallTipCancel();
			}
		}
	}
	return Editor::KeyCommand(iMessage);
}

void ScintillaBase::ListNotify(ListBoxEvent *plbe) {
	switch (plbe->event) {
	case ListBoxEvent::EventType::selectionChange:
		AutoCompleteSelection();
		break;
	case ListBoxEvent::EventType::doubleClick:
		AutoCompleteCompleted(0, SC_AC_DOUBLECLICK);
		break;
	}
}

void ScintillaBase::AutoCompleteInsert(Sci::Position startPos, Sci::Position removeLen, const char *text, Sci::Position textLen) {
	UndoGroup ug(pdoc);
	if (multiAutoCMode == SC_MULTIAUTOC_ONCE) {
		pdoc->DeleteChars(startPos, removeLen);
		const Sci::Position lengthInserted = pdoc->InsertString(startPos, text, textLen);
		SetEmptySelection(startPos + lengthInserted);
	} else {
		// SC_MULTIAUTOC_EACH
		for (size_t r=0; r<sel.Count(); r++) {
			if (!RangeContainsProtected(sel.Range(r).Start().Position(),
				sel.Range(r).End().Position())) {
				Sci::Position positionInsert = sel.Range(r).Start().Position();
				positionInsert = RealizeVirtualSpace(positionInsert, sel.Range(r).caret.VirtualSpace());
				if (positionInsert - removeLen >= 0) {
					positionInsert -= removeLen;
					pdoc->DeleteChars(positionInsert, removeLen);
				}
				const Sci::Position lengthInserted = pdoc->InsertString(positionInsert, text, textLen);
				if (lengthInserted > 0) {
					sel.Range(r).caret.SetPosition(positionInsert + lengthInserted);
					sel.Range(r).anchor.SetPosition(positionInsert + lengthInserted);
				}
				sel.Range(r).ClearVirtualSpace();
			}
		}
	}
}

void ScintillaBase::AutoCompleteStart(Sci::Position lenEntered, const char *list) {
	//Platform::DebugPrintf("AutoComplete %s\n", list);
	ct.CallTipCancel();

	if (ac.chooseSingle && (listType == 0)) {
		if (list && !strchr(list, ac.GetSeparator())) {
			const char *typeSep = strchr(list, ac.GetTypesep());
			const Sci::Position lenInsert = typeSep ?
				(typeSep-list) : strlen(list);
			if (ac.ignoreCase) {
				// May need to convert the case before invocation, so remove lenEntered characters
				AutoCompleteInsert(sel.MainCaret() - lenEntered, lenEntered, list, lenInsert);
			} else {
				AutoCompleteInsert(sel.MainCaret(), 0, list + lenEntered, lenInsert - lenEntered);
			}
			ac.Cancel();
			return;
		}
	}
	ac.Start(wMain, idAutoComplete, sel.MainCaret(), PointMainCaret(),
				lenEntered, vs.lineHeight, IsUnicodeMode(), technology);

	const PRectangle rcClient = GetClientRectangle();
	Point pt = LocationFromPosition(sel.MainCaret() - lenEntered);
	PRectangle rcPopupBounds = wMain.GetMonitorRect(pt);
	if (rcPopupBounds.Height() == 0)
		rcPopupBounds = rcClient;

	int heightLB = ac.heightLBDefault;
	int widthLB = ac.widthLBDefault;
	if (pt.x >= rcClient.right - widthLB) {
		HorizontalScrollTo(static_cast<int>(xOffset + pt.x - rcClient.right + widthLB));
		Redraw();
		pt = PointMainCaret();
	}
	if (wMargin.Created()) {
		const Point ptOrigin = GetVisibleOriginInMain();
		pt.x += ptOrigin.x;
		pt.y += ptOrigin.y;
	}
	PRectangle rcac;
	rcac.left = pt.x - ac.lb->CaretFromEdge();
	if (pt.y >= rcPopupBounds.bottom - heightLB &&  // Won't fit below.
	        pt.y >= (rcPopupBounds.bottom + rcPopupBounds.top) / 2) { // and there is more room above.
		rcac.top = pt.y - heightLB;
		if (rcac.top < rcPopupBounds.top) {
			heightLB -= static_cast<int>(rcPopupBounds.top - rcac.top);
			rcac.top = rcPopupBounds.top;
		}
	} else {
		rcac.top = pt.y + vs.lineHeight;
	}
	rcac.right = rcac.left + widthLB;
	rcac.bottom = static_cast<XYPOSITION>(std::min(static_cast<int>(rcac.top) + heightLB, static_cast<int>(rcPopupBounds.bottom)));
	ac.lb->SetPositionRelative(rcac, &wMain);
	ac.lb->SetFont(vs.styles[STYLE_DEFAULT].font);
	const unsigned int aveCharWidth = static_cast<unsigned int>(vs.styles[STYLE_DEFAULT].aveCharWidth);
	ac.lb->SetAverageCharWidth(aveCharWidth);
	ac.lb->SetDelegate(this);

	ac.SetList(list ? list : "");

	// Fiddle the position of the list so it is right next to the target and wide enough for all its strings
	PRectangle rcList = ac.lb->GetDesiredRect();
	const int heightAlloced = static_cast<int>(rcList.bottom - rcList.top);
	widthLB = std::max(widthLB, static_cast<int>(rcList.right - rcList.left));
	if (maxListWidth != 0)
		widthLB = std::min(widthLB, static_cast<int>(aveCharWidth)*maxListWidth);
	// Make an allowance for large strings in list
	rcList.left = pt.x - ac.lb->CaretFromEdge();
	rcList.right = rcList.left + widthLB;
	if (((pt.y + vs.lineHeight) >= (rcPopupBounds.bottom - heightAlloced)) &&  // Won't fit below.
	        ((pt.y + vs.lineHeight / 2) >= (rcPopupBounds.bottom + rcPopupBounds.top) / 2)) { // and there is more room above.
		rcList.top = pt.y - heightAlloced;
	} else {
		rcList.top = pt.y + vs.lineHeight;
	}
	rcList.bottom = rcList.top + heightAlloced;
	ac.lb->SetPositionRelative(rcList, &wMain);
	ac.Show(true);
	if (lenEntered != 0) {
		AutoCompleteMoveToCurrentWord();
	}
}

void ScintillaBase::AutoCompleteCancel() {
	if (ac.Active()) {
		SCNotification scn = {};
		scn.nmhdr.code = SCN_AUTOCCANCELLED;
		scn.wParam = 0;
		scn.listType = 0;
		NotifyParent(scn);
	}
	ac.Cancel();
}

void ScintillaBase::AutoCompleteMove(int delta) {
	ac.Move(delta);
}

void ScintillaBase::AutoCompleteMoveToCurrentWord() {
	std::string wordCurrent = RangeText(ac.posStart - ac.startLen, sel.MainCaret());
	ac.Select(wordCurrent.c_str());
}

void ScintillaBase::AutoCompleteSelection() {
	const int item = ac.GetSelection();
	std::string selected;
	if (item != -1) {
		selected = ac.GetValue(item);
	}

	SCNotification scn = {};
	scn.nmhdr.code = SCN_AUTOCSELECTIONCHANGE;
	scn.message = 0;
	scn.wParam = listType;
	scn.listType = listType;
	const Sci::Position firstPos = ac.posStart - ac.startLen;
	scn.position = firstPos;
	scn.lParam = firstPos;
	scn.text = selected.c_str();
	NotifyParent(scn);
}

void ScintillaBase::AutoCompleteCharacterAdded(char ch) {
	if (ac.IsFillUpChar(ch)) {
		AutoCompleteCompleted(ch, SC_AC_FILLUP);
	} else if (ac.IsStopChar(ch)) {
		AutoCompleteCancel();
	} else {
		AutoCompleteMoveToCurrentWord();
	}
}

void ScintillaBase::AutoCompleteCharacterDeleted() {
	if (sel.MainCaret() < ac.posStart - ac.startLen) {
		AutoCompleteCancel();
	} else if (ac.cancelAtStartPos && (sel.MainCaret() <= ac.posStart)) {
		AutoCompleteCancel();
	} else {
		AutoCompleteMoveToCurrentWord();
	}
	SCNotification scn = {};
	scn.nmhdr.code = SCN_AUTOCCHARDELETED;
	scn.wParam = 0;
	scn.listType = 0;
	NotifyParent(scn);
}

void ScintillaBase::AutoCompleteCompleted(char ch, unsigned int completionMethod) {
	const int item = ac.GetSelection();
	if (item == -1) {
		AutoCompleteCancel();
		return;
	}
	const std::string selected = ac.GetValue(item);

	ac.Show(false);

	SCNotification scn = {};
	scn.nmhdr.code = listType > 0 ? SCN_USERLISTSELECTION : SCN_AUTOCSELECTION;
	scn.message = 0;
	scn.ch = ch;
	scn.listCompletionMethod = completionMethod;
	scn.wParam = listType;
	scn.listType = listType;
	const Sci::Position firstPos = ac.posStart - ac.startLen;
	scn.position = firstPos;
	scn.lParam = firstPos;
	scn.text = selected.c_str();
	NotifyParent(scn);

	if (!ac.Active())
		return;
	ac.Cancel();

	if (listType > 0)
		return;

	Sci::Position endPos = sel.MainCaret();
	if (ac.dropRestOfWord)
		endPos = pdoc->ExtendWordSelect(endPos, 1, true);
	if (endPos < firstPos)
		return;
	AutoCompleteInsert(firstPos, endPos - firstPos, selected.c_str(), selected.length());
	SetLastXChosen();

	scn.nmhdr.code = SCN_AUTOCCOMPLETED;
	NotifyParent(scn);

}

int ScintillaBase::AutoCompleteGetCurrent() const {
	if (!ac.Active())
		return -1;
	return ac.GetSelection();
}

int ScintillaBase::AutoCompleteGetCurrentText(char *buffer) const {
	if (ac.Active()) {
		const int item = ac.GetSelection();
		if (item != -1) {
			const std::string selected = ac.GetValue(item);
			if (buffer)
				memcpy(buffer, selected.c_str(), selected.length()+1);
			return static_cast<int>(selected.length());
		}
	}
	if (buffer)
		*buffer = '\0';
	return 0;
}

void ScintillaBase::CallTipShow(Point pt, const char *defn) {
	ac.Cancel();
	// If container knows about STYLE_CALLTIP then use it in place of the
	// STYLE_DEFAULT for the face name, size and character set. Also use it
	// for the foreground and background colour.
	const int ctStyle = ct.UseStyleCallTip() ? STYLE_CALLTIP : STYLE_DEFAULT;
	if (ct.UseStyleCallTip()) {
		ct.SetForeBack(vs.styles[STYLE_CALLTIP].fore, vs.styles[STYLE_CALLTIP].back);
	}
	if (wMargin.Created()) {
		const Point ptOrigin = GetVisibleOriginInMain();
		pt.x += ptOrigin.x;
		pt.y += ptOrigin.y;
	}
	PRectangle rc = ct.CallTipStart(sel.MainCaret(), pt,
		vs.lineHeight,
		defn,
		vs.styles[ctStyle].fontName,
		vs.styles[ctStyle].sizeZoomed,
		CodePage(),
		vs.styles[ctStyle].characterSet,
		vs.technology,
		wMain);
	// If the call-tip window would be out of the client
	// space
	const PRectangle rcClient = GetClientRectangle();
	const int offset = vs.lineHeight + static_cast<int>(rc.Height());
	// adjust so it displays above the text.
	if (rc.bottom > rcClient.bottom && rc.Height() < rcClient.Height()) {
		rc.top -= offset;
		rc.bottom -= offset;
	}
	// adjust so it displays below the text.
	if (rc.top < rcClient.top && rc.Height() < rcClient.Height()) {
		rc.top += offset;
		rc.bottom += offset;
	}
	// Now display the window.
	CreateCallTipWindow(rc);
	ct.wCallTip.SetPositionRelative(rc, &wMain);
	ct.wCallTip.Show();
}

void ScintillaBase::CallTipClick() {
	SCNotification scn = {};
	scn.nmhdr.code = SCN_CALLTIPCLICK;
	scn.position = ct.clickPlace;
	NotifyParent(scn);
}

bool ScintillaBase::ShouldDisplayPopup(Point ptInWindowCoordinates) const {
	return (displayPopupMenu == SC_POPUP_ALL ||
		(displayPopupMenu == SC_POPUP_TEXT && !PointInSelMargin(ptInWindowCoordinates)));
}

void ScintillaBase::ContextMenu(Point pt) {
	if (displayPopupMenu) {
		const bool writable = !WndProc(SCI_GETREADONLY, 0, 0);
		popup.CreatePopUp();
		AddToPopUp("Undo", idcmdUndo, writable && pdoc->CanUndo());
		AddToPopUp("Redo", idcmdRedo, writable && pdoc->CanRedo());
		AddToPopUp("");
		AddToPopUp("Cut", idcmdCut, writable && !sel.Empty());
		AddToPopUp("Copy", idcmdCopy, !sel.Empty());
		AddToPopUp("Paste", idcmdPaste, writable && WndProc(SCI_CANPASTE, 0, 0));
		AddToPopUp("Delete", idcmdDelete, writable && !sel.Empty());
		AddToPopUp("");
		AddToPopUp("Select All", idcmdSelectAll);
		popup.Show(pt, wMain);
	}
}

void ScintillaBase::CancelModes() {
	AutoCompleteCancel();
	ct.CallTipCancel();
	Editor::CancelModes();
}

void ScintillaBase::ButtonDownWithModifiers(Point pt, unsigned int curTime, int modifiers) {
	CancelModes();
	Editor::ButtonDownWithModifiers(pt, curTime, modifiers);
}

void ScintillaBase::RightButtonDownWithModifiers(Point pt, unsigned int curTime, int modifiers) {
	CancelModes();
	Editor::RightButtonDownWithModifiers(pt, curTime, modifiers);
}

#ifdef SCI_LEXER

namespace Scintilla {

class LexState : public LexInterface {
	const LexerModule *lexCurrent;
	void SetLexerModule(const LexerModule *lex);
	PropSetSimple props;
	int interfaceVersion;
public:
	int lexLanguage;

	explicit LexState(Document *pdoc_);
	// Deleted so LexState objects can not be copied.
	LexState(const LexState &) = delete;
	LexState(LexState &&) = delete;
	LexState &operator=(const LexState &) = delete;
	LexState &operator=(LexState &&) = delete;
	~LexState() override;
	void SetLexer(uptr_t wParam);
	void SetLexerLanguage(const char *languageName);
	const char *DescribeWordListSets();
	void SetWordList(int n, const char *wl);
	const char *GetName() const;
	void *PrivateCall(int operation, void *pointer);
	const char *PropertyNames();
	int PropertyType(const char *name);
	const char *DescribeProperty(const char *name);
	void PropSet(const char *key, const char *val);
	const char *PropGet(const char *key) const;
	int PropGetInt(const char *key, int defaultValue=0) const;
	int PropGetExpanded(const char *key, char *result) const;

	int LineEndTypesSupported() override;
	int AllocateSubStyles(int styleBase, int numberStyles);
	int SubStylesStart(int styleBase);
	int SubStylesLength(int styleBase);
	int StyleFromSubStyle(int subStyle);
	int PrimaryStyleFromStyle(int style);
	void FreeSubStyles();
	void SetIdentifiers(int style, const char *identifiers);
	int DistanceToSecondaryStyles();
	const char *GetSubStyleBases();
	int NamedStyles();
	const char *NameOfStyle(int style);
	const char *TagsOfStyle(int style);
	const char *DescriptionOfStyle(int style);
};

}

LexState::LexState(Document *pdoc_) : LexInterface(pdoc_) {
	lexCurrent = nullptr;
	performingStyle = false;
	interfaceVersion = lvOriginal;
	lexLanguage = SCLEX_CONTAINER;
}

LexState::~LexState() {
	if (instance) {
		instance->Release();
		instance = nullptr;
	}
}

LexState *ScintillaBase::DocumentLexState() {
	if (!pdoc->GetLexInterface()) {
		pdoc->SetLexInterface(new LexState(pdoc));
	}
	return static_cast<LexState *>(pdoc->GetLexInterface());
}

void LexState::SetLexerModule(const LexerModule *lex) {
	if (lex != lexCurrent) {
		if (instance) {
			instance->Release();
			instance = nullptr;
		}
		interfaceVersion = lvOriginal;
		lexCurrent = lex;
		if (lexCurrent) {
			instance = lexCurrent->Create();
			interfaceVersion = instance->Version();
		}
		pdoc->LexerChanged();
	}
}

void LexState::SetLexer(uptr_t wParam) {
	lexLanguage = static_cast<int>(wParam);
	if (lexLanguage == SCLEX_CONTAINER) {
		SetLexerModule(nullptr);
	} else {
		const LexerModule *lex = Catalogue::Find(lexLanguage);
		if (!lex)
			lex = Catalogue::Find(SCLEX_NULL);
		SetLexerModule(lex);
	}
}

void LexState::SetLexerLanguage(const char *languageName) {
	const LexerModule *lex = Catalogue::Find(languageName);
	if (!lex)
		lex = Catalogue::Find(SCLEX_NULL);
	if (lex)
		lexLanguage = lex->GetLanguage();
	SetLexerModule(lex);
}

const char *LexState::DescribeWordListSets() {
	if (instance) {
		return instance->DescribeWordListSets();
	} else {
		return nullptr;
	}
}

void LexState::SetWordList(int n, const char *wl) {
	if (instance) {
		const Sci_Position firstModification = instance->WordListSet(n, wl);
		if (firstModification >= 0) {
			pdoc->ModifiedAt(firstModification);
		}
	}
}

const char *LexState::GetName() const {
	return lexCurrent ? lexCurrent->languageName : "";
}

void *LexState::PrivateCall(int operation, void *pointer) {
	if (pdoc && instance) {
		return instance->PrivateCall(operation, pointer);
	} else {
		return nullptr;
	}
}

const char *LexState::PropertyNames() {
	if (instance) {
		return instance->PropertyNames();
	} else {
		return nullptr;
	}
}

int LexState::PropertyType(const char *name) {
	if (instance) {
		return instance->PropertyType(name);
	} else {
		return SC_TYPE_BOOLEAN;
	}
}

const char *LexState::DescribeProperty(const char *name) {
	if (instance) {
		return instance->DescribeProperty(name);
	} else {
		return nullptr;
	}
}

void LexState::PropSet(const char *key, const char *val) {
	props.Set(key, val, strlen(key), strlen(val));
	if (instance) {
		const Sci_Position firstModification = instance->PropertySet(key, val);
		if (firstModification >= 0) {
			pdoc->ModifiedAt(firstModification);
		}
	}
}

const char *LexState::PropGet(const char *key) const {
	return props.Get(key);
}

int LexState::PropGetInt(const char *key, int defaultValue) const {
	return props.GetInt(key, defaultValue);
}

int LexState::PropGetExpanded(const char *key, char *result) const {
	return props.GetExpanded(key, result);
}

int LexState::LineEndTypesSupported() {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->LineEndTypesSupported();
	}
	return 0;
}

int LexState::AllocateSubStyles(int styleBase, int numberStyles) {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->AllocateSubStyles(styleBase, numberStyles);
	}
	return -1;
}

int LexState::SubStylesStart(int styleBase) {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->SubStylesStart(styleBase);
	}
	return -1;
}

int LexState::SubStylesLength(int styleBase) {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->SubStylesLength(styleBase);
	}
	return 0;
}

int LexState::StyleFromSubStyle(int subStyle) {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->StyleFromSubStyle(subStyle);
	}
	return 0;
}

int LexState::PrimaryStyleFromStyle(int style) {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->PrimaryStyleFromStyle(style);
	}
	return 0;
}

void LexState::FreeSubStyles() {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		static_cast<ILexerWithSubStyles *>(instance)->FreeSubStyles();
	}
}

void LexState::SetIdentifiers(int style, const char *identifiers) {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		static_cast<ILexerWithSubStyles *>(instance)->SetIdentifiers(style, identifiers);
		pdoc->ModifiedAt(0);
	}
}

int LexState::DistanceToSecondaryStyles() {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->DistanceToSecondaryStyles();
	}
	return 0;
}

const char *LexState::GetSubStyleBases() {
	if (instance && (interfaceVersion >= lvSubStyles)) {
		return static_cast<ILexerWithSubStyles *>(instance)->GetSubStyleBases();
	}
	return "";
}

int LexState::NamedStyles() {
	if (instance && (interfaceVersion >= lvMetaData)) {
		return static_cast<ILexerWithMetaData *>(instance)->NamedStyles();
	} else {
		return -1;
	}
}

const char *LexState::NameOfStyle(int style) {
	if (instance && (interfaceVersion >= lvMetaData)) {
		return static_cast<ILexerWithMetaData *>(instance)->NameOfStyle(style);
	} else {
		return nullptr;
	}
}

const char *LexState::TagsOfStyle(int style) {
	if (instance && (interfaceVersion >= lvMetaData)) {
		return static_cast<ILexerWithMetaData *>(instance)->TagsOfStyle(style);
	} else {
		return nullptr;
	}
}

const char *LexState::DescriptionOfStyle(int style) {
	if (instance && (interfaceVersion >= lvMetaData)) {
		return static_cast<ILexerWithMetaData *>(instance)->DescriptionOfStyle(style);
	} else {
		return nullptr;
	}
}

#endif

void ScintillaBase::NotifyStyleToNeeded(Sci::Position endStyleNeeded) {
#ifdef SCI_LEXER
	if (DocumentLexState()->lexLanguage != SCLEX_CONTAINER) {
		const Sci::Line lineEndStyled =
			pdoc->SciLineFromPosition(pdoc->GetEndStyled());
		const Sci::Position endStyled =
			pdoc->LineStart(lineEndStyled);
		DocumentLexState()->Colourise(endStyled, endStyleNeeded);
		return;
	}
#endif
	Editor::NotifyStyleToNeeded(endStyleNeeded);
}

void ScintillaBase::NotifyLexerChanged(Document *, void *) {
#ifdef SCI_LEXER
	vs.EnsureStyle(0xff);
#endif
}
// 静态初始化，确保只初始化一次
static std::string getCommandMap(int command) {
    static std::unordered_map<int, std::string> commandMap;
    static bool init{false};
    if(init) return  commandMap.at(command);
    init = true;
    // 基本命令
    commandMap[INVALID_POSITION] = R"("无效位置")";
    commandMap[SCI_START] = R"("命令起始值")";
    commandMap[SCI_OPTIONAL_START] = R"("可选命令起始值")";
    commandMap[SCI_LEXER_START] = R"("词法分析器命令起始值")";
    commandMap[SCI_ADDTEXT] = R"("添加文本")";
    commandMap[SCI_ADDSTYLEDTEXT] = R"("添加带样式的文本")";
    commandMap[SCI_INSERTTEXT] = R"("插入文本")";
    commandMap[SCI_CHANGEINSERTION] = R"("更改插入模式")";
    commandMap[SCI_CLEARALL] = R"("清空所有内容")";
    commandMap[SCI_DELETERANGE] = R"("删除文本范围")";	
    commandMap[SCI_CLEARDOCUMENTSTYLE] = R"("清除文档样式")";
    commandMap[SCI_GETLENGTH] = R"("获取文本长度")";
    commandMap[SCI_GETCHARAT] = R"("获取指定位置的字符")";
    commandMap[SCI_GETCURRENTPOS] = R"("获取当前光标位置")";
    commandMap[SCI_GETANCHOR] = R"("获取锚点位置")";
    commandMap[SCI_GETSTYLEAT] = R"("获取指定位置的样式")";
    commandMap[SCI_REDO] = R"("重做操作")";
    commandMap[SCI_SETUNDOCOLLECTION] = R"("设置撤销收集")";
    commandMap[SCI_SELECTALL] = R"("全选")";
    commandMap[SCI_SETSAVEPOINT] = R"("设置保存点")";
    commandMap[SCI_GETSTYLEDTEXT] = R"("获取带样式的文本")";
    commandMap[SCI_CANREDO] = R"("检查是否可以重做")";
    commandMap[SCI_MARKERLINEFROMHANDLE] = R"("从句柄获取标记行")";
    commandMap[SCI_MARKERDELETEHANDLE] = R"("删除标记句柄")";
    commandMap[SCI_GETUNDOCOLLECTION] = R"("获取撤销收集状态")";
    commandMap[SCI_GETVIEWWS] = R"("获取空白字符显示模式")";
    commandMap[SCI_SETVIEWWS] = R"("设置空白字符显示模式")";
    commandMap[SCI_GETTABDRAWMODE] = R"("获取制表符绘制模式")";
    commandMap[SCI_SETTABDRAWMODE] = R"("设置制表符绘制模式")";
    commandMap[SCI_POSITIONFROMPOINT] = R"("从坐标点获取位置")";
    commandMap[SCI_POSITIONFROMPOINTCLOSE] = R"("从坐标点获取最近位置")";
    commandMap[SCI_GOTOLINE] = R"("跳转到指定行")";
    commandMap[SCI_GOTOPOS] = R"("跳转到指定位置")";
    commandMap[SCI_SETANCHOR] = R"("设置锚点")";
    commandMap[SCI_GETCURLINE] = R"("获取当前行")";
    commandMap[SCI_GETENDSTYLED] = R"("获取已设置样式的结束位置")";
    commandMap[SCI_CONVERTEOLS] = R"("转换行尾格式")";
    commandMap[SCI_GETEOLMODE] = R"("获取行尾模式")";
    commandMap[SCI_SETEOLMODE] = R"("设置行尾模式")";
    commandMap[SCI_STARTSTYLING] = R"("开始设置样式")";
    commandMap[SCI_SETSTYLING] = R"("设置样式")";
    commandMap[SCI_GETBUFFEREDDRAW] = R"("获取缓冲绘制状态")";
    commandMap[SCI_SETBUFFEREDDRAW] = R"("设置缓冲绘制状态")";
    commandMap[SCI_SETTABWIDTH] = R"("设置制表符宽度")";
    commandMap[SCI_GETTABWIDTH] = R"("获取制表符宽度")";
    commandMap[SCI_CLEARTABSTOPS] = R"("清除制表位")";
    commandMap[SCI_ADDTABSTOP] = R"("添加制表位")";
    commandMap[SCI_GETNEXTTABSTOP] = R"("获取下一个制表位")";
    commandMap[SCI_SETCODEPAGE] = R"("设置编码页")";
    commandMap[SCI_GETIMEINTERACTION] = R"("获取IME交互模式")";
    commandMap[SCI_SETIMEINTERACTION] = R"("设置IME交互模式")";
    commandMap[SCI_MARKERDEFINE] = R"("定义标记样式")";
    commandMap[SCI_MARKERSETFORE] = R"("设置标记前景色")";
    commandMap[SCI_MARKERSETBACK] = R"("设置标记背景色")";
    commandMap[SCI_MARKERSETBACKSELECTED] = R"("设置选中时标记背景色")";
    commandMap[SCI_MARKERENABLEHIGHLIGHT] = R"("启用标记高亮")";
    commandMap[SCI_MARKERADD] = R"("添加标记")";
    commandMap[SCI_MARKERDELETE] = R"("删除标记")";
    commandMap[SCI_MARKERDELETEALL] = R"("删除所有标记")";
    commandMap[SCI_MARKERGET] = R"("获取标记")";
    commandMap[SCI_MARKERNEXT] = R"("获取下一个标记")";
    commandMap[SCI_MARKERPREVIOUS] = R"("获取上一个标记")";
    commandMap[SCI_MARKERDEFINEPIXMAP] = R"("定义像素图标记")";
    commandMap[SCI_MARKERADDSET] = R"("添加一组标记")";
    commandMap[SCI_MARKERSETALPHA] = R"("设置标记透明度")";
    commandMap[SCI_SETMARGINTYPEN] = R"("设置边距类型")";
    commandMap[SCI_GETMARGINTYPEN] = R"("获取边距类型")";
    commandMap[SCI_SETMARGINWIDTHN] = R"("设置边距宽度")";
    commandMap[SCI_GETMARGINWIDTHN] = R"("获取边距宽度")";
    commandMap[SCI_SETMARGINMASKN] = R"("设置边距掩码")";
    commandMap[SCI_GETMARGINMASKN] = R"("获取边距掩码")";
    commandMap[SCI_SETMARGINSENSITIVEN] = R"("设置边距是否敏感")";
    commandMap[SCI_GETMARGINSENSITIVEN] = R"("获取边距敏感状态")";
    commandMap[SCI_SETMARGINCURSORN] = R"("设置边距光标")";
    commandMap[SCI_GETMARGINCURSORN] = R"("获取边距光标")";
    commandMap[SCI_SETMARGINBACKN] = R"("设置边距背景色")";
    commandMap[SCI_GETMARGINBACKN] = R"("获取边距背景色")";
    commandMap[SCI_SETMARGINS] = R"("设置边距数量")";
    commandMap[SCI_GETMARGINS] = R"("获取边距数量")";
    commandMap[SCI_STYLECLEARALL] = R"("清除所有样式")";
    commandMap[SCI_STYLESETFORE] = R"("设置样式前景色")";
    commandMap[SCI_STYLESETBACK] = R"("设置样式背景色")";
    commandMap[SCI_STYLESETBOLD] = R"("设置样式粗体")";
    commandMap[SCI_STYLESETITALIC] = R"("设置样式斜体")";
    commandMap[SCI_STYLESETSIZE] = R"("设置样式字体大小")";
    commandMap[SCI_STYLESETFONT] = R"("设置样式字体")";
    commandMap[SCI_STYLESETEOLFILLED] = R"("设置样式行尾填充")";
    commandMap[SCI_STYLERESETDEFAULT] = R"("重置默认样式")";
    commandMap[SCI_STYLESETUNDERLINE] = R"("设置样式下划线")";
    commandMap[SCI_STYLEGETFORE] = R"("获取样式前景色")";
    commandMap[SCI_STYLEGETBACK] = R"("获取样式背景色")";
    commandMap[SCI_STYLEGETBOLD] = R"("获取样式粗体状态")";
    commandMap[SCI_STYLEGETITALIC] = R"("获取样式斜体状态")";
    commandMap[SCI_STYLEGETSIZE] = R"("获取样式字体大小")";
    commandMap[SCI_STYLEGETFONT] = R"("获取样式字体")";
    commandMap[SCI_STYLEGETEOLFILLED] = R"("获取样式行尾填充状态")";
    commandMap[SCI_STYLEGETUNDERLINE] = R"("获取样式下划线状态")";
    commandMap[SCI_STYLEGETCASE] = R"("获取样式大小写")";
    commandMap[SCI_STYLEGETCHARACTERSET] = R"("获取样式字符集")";
    commandMap[SCI_STYLEGETVISIBLE] = R"("获取样式可见性")";
    commandMap[SCI_STYLEGETCHANGEABLE] = R"("获取样式可修改性")";
    commandMap[SCI_STYLEGETHOTSPOT] = R"("获取样式热点状态")";
    commandMap[SCI_STYLESETCASE] = R"("设置样式大小写")";
    commandMap[SCI_STYLESETSIZEFRACTIONAL] = R"("设置样式字体大小（分数）")";
    commandMap[SCI_STYLEGETSIZEFRACTIONAL] = R"("获取样式字体大小（分数）")";
    commandMap[SCI_STYLESETWEIGHT] = R"("设置样式字体粗细")";
    commandMap[SCI_STYLEGETWEIGHT] = R"("获取样式字体粗细")";
    commandMap[SCI_STYLESETCHARACTERSET] = R"("设置样式字符集")";
    commandMap[SCI_STYLESETHOTSPOT] = R"("设置样式热点")";
    commandMap[SCI_SETSELFORE] = R"("设置选中文本前景色")";
    commandMap[SCI_SETSELBACK] = R"("设置选中文本背景色")";
    commandMap[SCI_GETSELALPHA] = R"("获取选中区域透明度")";
    commandMap[SCI_SETSELALPHA] = R"("设置选中区域透明度")";
    commandMap[SCI_GETSELEOLFILLED] = R"("获取选中行尾填充状态")";
    commandMap[SCI_SETSELEOLFILLED] = R"("设置选中行尾填充")";
    commandMap[SCI_SETCARETFORE] = R"("设置光标前景色")";
    commandMap[SCI_ASSIGNCMDKEY] = R"("分配命令键")";
    commandMap[SCI_CLEARCMDKEY] = R"("清除命令键")";
    commandMap[SCI_CLEARALLCMDKEYS] = R"("清除所有命令键")";
    commandMap[SCI_SETSTYLINGEX] = R"("扩展设置样式")";
    commandMap[SCI_STYLESETVISIBLE] = R"("设置样式可见性")";
    commandMap[SCI_GETCARETPERIOD] = R"("获取光标闪烁周期")";
    commandMap[SCI_SETCARETPERIOD] = R"("设置光标闪烁周期")";
    commandMap[SCI_SETWORDCHARS] = R"("设置单词字符集")";
    commandMap[SCI_GETWORDCHARS] = R"("获取单词字符集")";
    commandMap[SCI_BEGINUNDOACTION] = R"("开始撤销操作")";
    commandMap[SCI_ENDUNDOACTION] = R"("结束撤销操作")";
    commandMap[SCI_INDICSETSTYLE] = R"("设置指示器样式")";
    commandMap[SCI_INDICGETSTYLE] = R"("获取指示器样式")";
    commandMap[SCI_INDICSETFORE] = R"("设置指示器前景色")";
    commandMap[SCI_INDICGETFORE] = R"("获取指示器前景色")";
    commandMap[SCI_INDICSETUNDER] = R"("设置指示器下划线")";
    commandMap[SCI_INDICGETUNDER] = R"("获取指示器下划线状态")";
    commandMap[SCI_INDICSETHOVERSTYLE] = R"("设置指示器悬停样式")";
    commandMap[SCI_INDICGETHOVERSTYLE] = R"("获取指示器悬停样式")";
    commandMap[SCI_INDICSETHOVERFORE] = R"("设置指示器悬停前景色")";
    commandMap[SCI_INDICGETHOVERFORE] = R"("获取指示器悬停前景色")";
    commandMap[SCI_INDICSETFLAGS] = R"("设置指示器标志")";
    commandMap[SCI_INDICGETFLAGS] = R"("获取指示器标志")";
    commandMap[SCI_SETWHITESPACEFORE] = R"("设置空白字符前景色")";
    commandMap[SCI_SETWHITESPACEBACK] = R"("设置空白字符背景色")";
    commandMap[SCI_SETWHITESPACESIZE] = R"("设置空白字符显示大小")";
    commandMap[SCI_GETWHITESPACESIZE] = R"("获取空白字符显示大小")";
    commandMap[SCI_SETLINESTATE] = R"("设置行状态")";
    commandMap[SCI_GETLINESTATE] = R"("获取行状态")";
    commandMap[SCI_GETMAXLINESTATE] = R"("获取最大行状态值")";
    commandMap[SCI_GETCARETLINEVISIBLE] = R"("获取光标行可见性")";
    commandMap[SCI_SETCARETLINEVISIBLE] = R"("设置光标行可见性")";
    commandMap[SCI_GETCARETLINEBACK] = R"("获取光标行背景色")";
    commandMap[SCI_SETCARETLINEBACK] = R"("设置光标行背景色")";
    commandMap[SCI_GETCARETLINEFRAME] = R"("获取光标行边框状态")";
    commandMap[SCI_SETCARETLINEFRAME] = R"("设置光标行边框")";
    commandMap[SCI_STYLESETCHANGEABLE] = R"("设置样式可修改性")";
    commandMap[SCI_AUTOCSHOW] = R"("显示自动完成列表")";
    commandMap[SCI_AUTOCCANCEL] = R"("取消自动完成")";
    commandMap[SCI_AUTOCACTIVE] = R"("检查自动完成是否激活")";
    commandMap[SCI_AUTOCPOSSTART] = R"("获取自动完成起始位置")";
    commandMap[SCI_AUTOCCOMPLETE] = R"("完成自动完成")";
    commandMap[SCI_AUTOCSTOPS] = R"("设置自动完成停止字符")";
    commandMap[SCI_AUTOCSETSEPARATOR] = R"("设置自动完成分隔符")";
    commandMap[SCI_AUTOCGETSEPARATOR] = R"("获取自动完成分隔符")";
    commandMap[SCI_AUTOCSELECT] = R"("选择自动完成项")";
    commandMap[SCI_AUTOCSETCANCELATSTART] = R"("设置在开始位置取消自动完成")";
    commandMap[SCI_AUTOCGETCANCELATSTART] = R"("获取在开始位置取消自动完成设置")";
    commandMap[SCI_AUTOCSETFILLUPS] = R"("设置自动完成填充字符")";
    // commandMap[SCI_AUTOCGETFILLUPS] = R"("获取自动完成填充字符")";
    commandMap[SCI_AUTOCSETCHOOSESINGLE] = R"("设置当只有一项时自动选择")";
    commandMap[SCI_AUTOCGETCHOOSESINGLE] = R"("获取单项自动选择设置")";
    commandMap[SCI_AUTOCSETIGNORECASE] = R"("设置自动完成忽略大小写")";
    commandMap[SCI_AUTOCGETIGNORECASE] = R"("获取自动完成大小写敏感性")";
    commandMap[SCI_USERLISTSHOW] = R"("显示用户列表")";
    commandMap[SCI_AUTOCSETAUTOHIDE] = R"("设置自动完成自动隐藏")";
    commandMap[SCI_AUTOCGETAUTOHIDE] = R"("获取自动完成自动隐藏设置")";
    commandMap[SCI_AUTOCSETDROPRESTOFWORD] = R"("设置是否放弃单词剩余部分")";
    commandMap[SCI_AUTOCGETDROPRESTOFWORD] = R"("获取单词剩余部分处理设置")";
    commandMap[SCI_REGISTERIMAGE] = R"("注册图像")";
    commandMap[SCI_CLEARREGISTEREDIMAGES] = R"("清除已注册图像")";
    commandMap[SCI_AUTOCGETTYPESEPARATOR] = R"("获取自动完成类型分隔符")";
    commandMap[SCI_AUTOCSETTYPESEPARATOR] = R"("设置自动完成类型分隔符")";
    commandMap[SCI_AUTOCSETMAXWIDTH] = R"("设置自动完成最大宽度")";
    commandMap[SCI_AUTOCGETMAXWIDTH] = R"("获取自动完成最大宽度")";
    commandMap[SCI_AUTOCSETMAXHEIGHT] = R"("设置自动完成最大高度")";
    commandMap[SCI_AUTOCGETMAXHEIGHT] = R"("获取自动完成最大高度")";
    commandMap[SCI_SETINDENT] = R"("设置缩进")";
    commandMap[SCI_GETINDENT] = R"("获取缩进")";
    commandMap[SCI_SETUSETABS] = R"("设置是否使用制表符")";
    commandMap[SCI_GETUSETABS] = R"("获取是否使用制表符设置")";
    commandMap[SCI_SETLINEINDENTATION] = R"("设置行缩进")";
    commandMap[SCI_GETLINEINDENTATION] = R"("获取行缩进")";
    commandMap[SCI_GETLINEINDENTPOSITION] = R"("获取行缩进位置")";
    commandMap[SCI_GETCOLUMN] = R"("获取列号")";
    commandMap[SCI_COUNTCHARACTERS] = R"("计算字符数")";
    commandMap[SCI_COUNTCODEUNITS] = R"("计算代码单元数")";
    commandMap[SCI_SETHSCROLLBAR] = R"("设置水平滚动条显示")";
    commandMap[SCI_GETHSCROLLBAR] = R"("获取水平滚动条状态")";
    commandMap[SCI_SETINDENTATIONGUIDES] = R"("设置缩进指南")";
    commandMap[SCI_GETINDENTATIONGUIDES] = R"("获取缩进指南设置")";
    commandMap[SCI_SETHIGHLIGHTGUIDE] = R"("设置高亮指南")";
    commandMap[SCI_GETHIGHLIGHTGUIDE] = R"("获取高亮指南设置")";
    commandMap[SCI_GETLINEENDPOSITION] = R"("获取行结束位置")";
    commandMap[SCI_GETCODEPAGE] = R"("获取编码页")";
    commandMap[SCI_GETCARETFORE] = R"("获取光标前景色")";
    commandMap[SCI_GETREADONLY] = R"("获取只读状态")";
    commandMap[SCI_SETCURRENTPOS] = R"("设置当前位置")";
    commandMap[SCI_SETSELECTIONSTART] = R"("设置选择起始位置")";
    commandMap[SCI_GETSELECTIONSTART] = R"("获取选择起始位置")";
    commandMap[SCI_SETSELECTIONEND] = R"("设置选择结束位置")";
    commandMap[SCI_GETSELECTIONEND] = R"("获取选择结束位置")";
    commandMap[SCI_SETEMPTYSELECTION] = R"("设置空选择")";
    commandMap[SCI_SETPRINTMAGNIFICATION] = R"("设置打印缩放比例")";
    commandMap[SCI_GETPRINTMAGNIFICATION] = R"("获取打印缩放比例")";
    commandMap[SCI_SETPRINTCOLOURMODE] = R"("设置打印颜色模式")";
    commandMap[SCI_GETPRINTCOLOURMODE] = R"("获取打印颜色模式")";
    commandMap[SCI_FINDTEXT] = R"("查找文本")";
    commandMap[SCI_FORMATRANGE] = R"("格式化文本范围")";
    commandMap[SCI_GETFIRSTVISIBLELINE] = R"("获取首可见行")";
    commandMap[SCI_GETLINE] = R"("获取行内容")";
    commandMap[SCI_GETLINECOUNT] = R"("获取行数")";
    commandMap[SCI_SETMARGINLEFT] = R"("设置左边距")";
    commandMap[SCI_GETMARGINLEFT] = R"("获取左边距")";
    commandMap[SCI_SETMARGINRIGHT] = R"("设置右边距")";
    commandMap[SCI_GETMARGINRIGHT] = R"("获取右边距")";
    commandMap[SCI_GETMODIFY] = R"("获取修改状态")";
    commandMap[SCI_SETSEL] = R"("设置选择")";
    commandMap[SCI_GETSELTEXT] = R"("获取选中文本")";
    commandMap[SCI_GETTEXTRANGE] = R"("获取文本范围")";
    commandMap[SCI_HIDESELECTION] = R"("隐藏选择")";
    commandMap[SCI_POINTXFROMPOSITION] = R"("从位置获取X坐标")";
    commandMap[SCI_POINTYFROMPOSITION] = R"("从位置获取Y坐标")";
    commandMap[SCI_LINEFROMPOSITION] = R"("从位置获取行号")";
    commandMap[SCI_POSITIONFROMLINE] = R"("从行号获取位置")";
    commandMap[SCI_LINESCROLL] = R"("行滚动")";
    commandMap[SCI_SCROLLCARET] = R"("滚动到光标位置")";
    commandMap[SCI_SCROLLRANGE] = R"("滚动指定范围")";
    commandMap[SCI_REPLACESEL] = R"("替换选中文本")";
    commandMap[SCI_SETREADONLY] = R"("设置只读状态")";
    commandMap[SCI_NULL] = R"("空命令")";
    commandMap[SCI_CANPASTE] = R"("检查是否可以粘贴")";
    commandMap[SCI_CANUNDO] = R"("检查是否可以撤销")";
    commandMap[SCI_EMPTYUNDOBUFFER] = R"("清空撤销缓冲区")";
    commandMap[SCI_UNDO] = R"("撤销操作")";
    commandMap[SCI_CUT] = R"("剪切操作")";
    commandMap[SCI_COPY] = R"("复制操作")";
    commandMap[SCI_PASTE] = R"("粘贴操作")";
    commandMap[SCI_CLEAR] = R"("清空操作")";
    commandMap[SCI_SETTEXT] = R"("设置文本")";
    commandMap[SCI_GETTEXT] = R"("获取文本")";
    commandMap[SCI_GETTEXTLENGTH] = R"("获取文本长度")";
    commandMap[SCI_GETDIRECTFUNCTION] = R"("获取直接函数")";
    commandMap[SCI_GETDIRECTPOINTER] = R"("获取直接指针")";
    commandMap[SCI_SETOVERTYPE] = R"("设置覆盖模式")";
    commandMap[SCI_GETOVERTYPE] = R"("获取覆盖模式状态")";
    commandMap[SCI_SETCARETWIDTH] = R"("设置光标宽度")";
    commandMap[SCI_GETCARETWIDTH] = R"("获取光标宽度")";
    commandMap[SCI_SETTARGETSTART] = R"("设置目标范围开始位置")";
    commandMap[SCI_GETTARGETSTART] = R"("获取目标范围开始位置")";
    commandMap[SCI_SETTARGETEND] = R"("设置目标范围结束位置")";
    commandMap[SCI_GETTARGETEND] = R"("获取目标范围结束位置")";
    commandMap[SCI_SETTARGETRANGE] = R"("设置目标范围")";
    commandMap[SCI_GETTARGETTEXT] = R"("获取目标文本")";
    commandMap[SCI_TARGETFROMSELECTION] = R"("从选择区域设置目标范围")";
    commandMap[SCI_TARGETWHOLEDOCUMENT] = R"("设置目标范围为整个文档")";
    commandMap[SCI_REPLACETARGET] = R"("替换目标文本")";
    commandMap[SCI_REPLACETARGETRE] = R"("使用正则表达式替换目标文本")";
    commandMap[SCI_SEARCHINTARGET] = R"("在目标范围内搜索")";
    commandMap[SCI_SETSEARCHFLAGS] = R"("设置搜索标志")";
    commandMap[SCI_GETSEARCHFLAGS] = R"("获取搜索标志")";
    commandMap[SCI_CALLTIPSHOW] = R"("显示调用提示")";
    commandMap[SCI_CALLTIPCANCEL] = R"("取消调用提示")";
    commandMap[SCI_CALLTIPACTIVE] = R"("检查调用提示是否激活")";
    commandMap[SCI_CALLTIPPOSSTART] = R"("获取调用提示起始位置")";
    commandMap[SCI_CALLTIPSETPOSSTART] = R"("设置调用提示起始位置")";
    commandMap[SCI_CALLTIPSETHLT] = R"("设置调用提示高亮范围")";
    commandMap[SCI_CALLTIPSETBACK] = R"("设置调用提示背景色")";
    commandMap[SCI_CALLTIPSETFORE] = R"("设置调用提示前景色")";
    commandMap[SCI_CALLTIPSETFOREHLT] = R"("设置调用提示高亮前景色")";
    commandMap[SCI_CALLTIPUSESTYLE] = R"("设置调用提示使用样式")";
    commandMap[SCI_CALLTIPSETPOSITION] = R"("设置调用提示位置")";
    commandMap[SCI_VISIBLEFROMDOCLINE] = R"("从文档行号获取可见行号")";
    commandMap[SCI_DOCLINEFROMVISIBLE] = R"("从可见行号获取文档行号")";
    commandMap[SCI_WRAPCOUNT] = R"("获取文本换行计数")";
    commandMap[SCI_SETFOLDLEVEL] = R"("设置折叠级别")";
    commandMap[SCI_GETFOLDLEVEL] = R"("获取折叠级别")";
    commandMap[SCI_GETLASTCHILD] = R"("获取最后一个子折叠")";
    commandMap[SCI_GETFOLDPARENT] = R"("获取父折叠")";
    commandMap[SCI_SHOWLINES] = R"("显示指定行范围")";
    commandMap[SCI_HIDELINES] = R"("隐藏指定行范围")";
    commandMap[SCI_GETLINEVISIBLE] = R"("获取行可见状态")";
    commandMap[SCI_GETALLLINESVISIBLE] = R"("检查所有行是否可见")";
    commandMap[SCI_SETFOLDEXPANDED] = R"("设置折叠展开状态")";
    commandMap[SCI_GETFOLDEXPANDED] = R"("获取折叠展开状态")";
    commandMap[SCI_TOGGLEFOLD] = R"("切换折叠状态")";
    commandMap[SCI_TOGGLEFOLDSHOWTEXT] = R"("切换折叠显示文本")";
    commandMap[SCI_FOLDDISPLAYTEXTSETSTYLE] = R"("设置折叠显示文本样式")";
    commandMap[SCI_FOLDLINE] = R"("执行行折叠操作")";
    commandMap[SCI_FOLDCHILDREN] = R"("折叠子行")";
    commandMap[SCI_EXPANDCHILDREN] = R"("展开子行")";
    commandMap[SCI_FOLDALL] = R"("折叠所有")";
    commandMap[SCI_ENSUREVISIBLE] = R"("确保指定位置可见")";
    commandMap[SCI_SETAUTOMATICFOLD] = R"("设置自动折叠")";
    commandMap[SCI_GETAUTOMATICFOLD] = R"("获取自动折叠设置")";
    commandMap[SCI_SETFOLDFLAGS] = R"("设置折叠标志")";
    commandMap[SCI_ENSUREVISIBLEENFORCEPOLICY] = R"("确保可见并强制策略")";
    commandMap[SCI_SETTABINDENTS] = R"("设置Tab键缩进")";
    commandMap[SCI_GETTABINDENTS] = R"("获取Tab缩进设置")";
    commandMap[SCI_SETBACKSPACEUNINDENTS] = R"("设置退格取消缩进")";
    commandMap[SCI_GETBACKSPACEUNINDENTS] = R"("获取退格取消缩进设置")";
    commandMap[SCI_SETMOUSEDWELLTIME] = R"("设置鼠标悬停时间")";
    commandMap[SCI_GETMOUSEDWELLTIME] = R"("获取鼠标悬停时间")";
    commandMap[SCI_WORDSTARTPOSITION] = R"("获取单词开始位置")";
    commandMap[SCI_WORDENDPOSITION] = R"("获取单词结束位置")";
    commandMap[SCI_ISRANGEWORD] = R"("检查范围是否为完整单词")";
    commandMap[SCI_SETIDLESTYLING] = R"("设置空闲样式模式")";
    commandMap[SCI_GETIDLESTYLING] = R"("获取空闲样式模式")";
    commandMap[SCI_SETWRAPMODE] = R"("设置换行模式")";
    commandMap[SCI_GETWRAPMODE] = R"("获取换行模式")";
    commandMap[SCI_SETWRAPVISUALFLAGS] = R"("设置换行视觉标志")";
    commandMap[SCI_GETWRAPVISUALFLAGS] = R"("获取换行视觉标志")";
    commandMap[SCI_SETWRAPVISUALFLAGSLOCATION] = R"("设置换行视觉标志位置")";
    commandMap[SCI_GETWRAPVISUALFLAGSLOCATION] = R"("获取换行视觉标志位置")";
    commandMap[SCI_SETWRAPSTARTINDENT] = R"("设置换行起始缩进")";
    commandMap[SCI_GETWRAPSTARTINDENT] = R"("获取换行起始缩进")";
    commandMap[SCI_SETWRAPINDENTMODE] = R"("设置换行缩进模式")";
    commandMap[SCI_GETWRAPINDENTMODE] = R"("获取换行缩进模式")";
    commandMap[SCI_SETLAYOUTCACHE] = R"("设置布局缓存")";
    commandMap[SCI_GETLAYOUTCACHE] = R"("获取布局缓存")";
    commandMap[SCI_SETSCROLLWIDTH] = R"("设置滚动宽度")";
    commandMap[SCI_GETSCROLLWIDTH] = R"("获取滚动宽度")";
    commandMap[SCI_SETSCROLLWIDTHTRACKING] = R"("设置滚动宽度跟踪")";
    commandMap[SCI_GETSCROLLWIDTHTRACKING] = R"("获取滚动宽度跟踪状态")";
    commandMap[SCI_TEXTWIDTH] = R"("获取文本宽度")";
    commandMap[SCI_SETENDATLASTLINE] = R"("设置是否在最后一行结束")";
    commandMap[SCI_GETENDATLASTLINE] = R"("获取是否在最后一行结束状态")";
    commandMap[SCI_TEXTHEIGHT] = R"("获取文本高度")";
    commandMap[SCI_SETVSCROLLBAR] = R"("设置垂直滚动条")";
    commandMap[SCI_GETVSCROLLBAR] = R"("获取垂直滚动条状态")";
    commandMap[SCI_APPENDTEXT] = R"("追加文本")";
    commandMap[SCI_GETTWOPHASEDRAW] = R"("获取两阶段绘制状态")";
    commandMap[SCI_SETTWOPHASEDRAW] = R"("设置两阶段绘制")";
    commandMap[SCI_GETPHASESDRAW] = R"("获取绘制阶段")";
    commandMap[SCI_SETPHASESDRAW] = R"("设置绘制阶段")";
    commandMap[SCI_SETFONTQUALITY] = R"("设置字体质量")";
    commandMap[SCI_GETFONTQUALITY] = R"("获取字体质量")";
    commandMap[SCI_SETFIRSTVISIBLELINE] = R"("设置第一个可见行")";
    commandMap[SCI_SETMULTIPASTE] = R"("设置多粘贴模式")";
    commandMap[SCI_GETMULTIPASTE] = R"("获取多粘贴模式")";
    commandMap[SCI_GETTAG] = R"("获取标签")";
    commandMap[SCI_LINESJOIN] = R"("合并行")";
    commandMap[SCI_LINESSPLIT] = R"("分割行")";
    commandMap[SCI_SETFOLDMARGINCOLOUR] = R"("设置折叠边距颜色")";
    commandMap[SCI_SETFOLDMARGINHICOLOUR] = R"("设置折叠边距高亮颜色")";
    commandMap[SCI_SETACCESSIBILITY] = R"("设置辅助功能")";
    commandMap[SCI_GETACCESSIBILITY] = R"("获取辅助功能状态")";
    commandMap[SCI_LINEDOWN] = R"("向下滚动一行")";
    commandMap[SCI_LINEDOWNEXTEND] = R"("向下滚动一行并扩展选择")";
    commandMap[SCI_LINEUP] = R"("向上滚动一行")";
    commandMap[SCI_LINEUPEXTEND] = R"("向上滚动一行并扩展选择")";
    commandMap[SCI_CHARLEFT] = R"("向左移动一个字符")";
    commandMap[SCI_CHARLEFTEXTEND] = R"("向左移动一个字符并扩展选择")";
    commandMap[SCI_CHARRIGHT] = R"("向右移动一个字符")";
    commandMap[SCI_CHARRIGHTEXTEND] = R"("向右移动一个字符并扩展选择")";
    commandMap[SCI_WORDLEFT] = R"("向左移动一个单词")";
    commandMap[SCI_WORDLEFTEXTEND] = R"("向左移动一个单词并扩展选择")";
    commandMap[SCI_WORDRIGHT] = R"("向右移动一个单词")";
    commandMap[SCI_WORDRIGHTEXTEND] = R"("向右移动一个单词并扩展选择")";
    commandMap[SCI_HOME] = R"("移动到行首")";
    commandMap[SCI_HOMEEXTEND] = R"("移动到行首并扩展选择")";
    commandMap[SCI_LINEEND] = R"("移动到行尾")";
    commandMap[SCI_LINEENDEXTEND] = R"("移动到行尾并扩展选择")";
    commandMap[SCI_DOCUMENTSTART] = R"("移动到文档开头")";
    commandMap[SCI_DOCUMENTSTARTEXTEND] = R"("移动到文档开头并扩展选择")";
    commandMap[SCI_DOCUMENTEND] = R"("移动到文档结尾")";
    commandMap[SCI_DOCUMENTENDEXTEND] = R"("移动到文档结尾并扩展选择")";
    commandMap[SCI_PAGEUP] = R"("向上翻页")";
    commandMap[SCI_PAGEUPEXTEND] = R"("向上翻页并扩展选择")";
    commandMap[SCI_PAGEDOWN] = R"("向下翻页")";
    commandMap[SCI_PAGEDOWNEXTEND] = R"("向下翻页并扩展选择")";
    commandMap[SCI_EDITTOGGLEOVERTYPE] = R"("切换覆盖模式")";
    commandMap[SCI_CANCEL] = R"("取消操作")";
    commandMap[SCI_DELETEBACK] = R"("删除前面的字符（退格）")";
    commandMap[SCI_TAB] = R"("Tab键")";
    commandMap[SCI_BACKTAB] = R"("Shift+Tab键（反向Tab）")";
    commandMap[SCI_NEWLINE] = R"("换行符")";
    commandMap[SCI_FORMFEED] = R"("换页符")";
    commandMap[SCI_VCHOME] = R"("垂直滚动到首页")";
    commandMap[SCI_VCHOMEEXTEND] = R"("垂直滚动到首页并扩展选择")";
    commandMap[SCI_ZOOMIN] = R"("放大")";
    commandMap[SCI_ZOOMOUT] = R"("缩小")";
    commandMap[SCI_DELWORDLEFT] = R"("删除左侧单词")";
    commandMap[SCI_DELWORDRIGHT] = R"("删除右侧单词")";
    commandMap[SCI_DELWORDRIGHTEND] = R"("删除右侧单词（到单词结尾）")";
    commandMap[SCI_LINECUT] = R"("剪切当前行")";
    commandMap[SCI_LINEDELETE] = R"("删除当前行")";
    commandMap[SCI_LINETRANSPOSE] = R"("交换当前行和下一行")";
    commandMap[SCI_LINEDUPLICATE] = R"("复制当前行")";
    commandMap[SCI_LOWERCASE] = R"("转换为小写")";
    commandMap[SCI_UPPERCASE] = R"("转换为大写")";
    commandMap[SCI_LINESCROLLDOWN] = R"("向下滚动一行")";
    commandMap[SCI_LINESCROLLUP] = R"("向上滚动一行")";
    commandMap[SCI_DELETEBACKNOTLINE] = R"("删除前面字符但不删除行")";
    commandMap[SCI_HOMEDISPLAY] = R"("移动到显示行的开始")";
    commandMap[SCI_HOMEDISPLAYEXTEND] = R"("移动到显示行的开始并扩展选择")";
    commandMap[SCI_LINEENDDISPLAY] = R"("移动到显示行的结束")";
    commandMap[SCI_LINEENDDISPLAYEXTEND] = R"("移动到显示行的结束并扩展选择")";
    commandMap[SCI_HOMEWRAP] = R"("移动到折行的开始")";
    commandMap[SCI_HOMEWRAPEXTEND] = R"("移动到折行的开始并扩展选择")";
    commandMap[SCI_LINEENDWRAP] = R"("移动到折行的结束")";
    commandMap[SCI_LINEENDWRAPEXTEND] = R"("移动到折行的结束并扩展选择")";
    commandMap[SCI_VCHOMEWRAP] = R"("垂直滚动到折行的首页")";
    commandMap[SCI_VCHOMEWRAPEXTEND] = R"("垂直滚动到折行的首页并扩展选择")";
    commandMap[SCI_LINECOPY] = R"("复制当前行")";
    commandMap[SCI_MOVECARETINSIDEVIEW] = R"("将光标移动到视图内")";
    commandMap[SCI_LINELENGTH] = R"("获取行长度")";
    commandMap[SCI_BRACEHIGHLIGHT] = R"("高亮匹配括号")";
    commandMap[SCI_BRACEHIGHLIGHTINDICATOR] = R"("设置括号高亮指示器")";
    commandMap[SCI_BRACEBADLIGHT] = R"("高亮不匹配括号")";
    commandMap[SCI_BRACEBADLIGHTINDICATOR] = R"("设置不匹配括号高亮指示器")";
    commandMap[SCI_BRACEMATCH] = R"("匹配括号")";
    commandMap[SCI_GETVIEWEOL] = R"("获取行尾显示状态")";
    commandMap[SCI_SETVIEWEOL] = R"("设置行尾显示状态")";
    commandMap[SCI_GETDOCPOINTER] = R"("获取文档指针")";
    commandMap[SCI_SETDOCPOINTER] = R"("设置文档指针")";
    commandMap[SCI_SETMODEVENTMASK] = R"("设置修改事件掩码")";
    commandMap[SCI_GETEDGECOLUMN] = R"("获取边缘列位置")";
    commandMap[SCI_SETEDGECOLUMN] = R"("设置边缘列位置")";
    commandMap[SCI_GETEDGEMODE] = R"("获取边缘模式")";
    commandMap[SCI_SETEDGEMODE] = R"("设置边缘模式")";
    commandMap[SCI_GETEDGECOLOUR] = R"("获取边缘颜色")";
    commandMap[SCI_SETEDGECOLOUR] = R"("设置边缘颜色")";
    commandMap[SCI_MULTIEDGEADDLINE] = R"("添加多行边缘线")";
    commandMap[SCI_MULTIEDGECLEARALL] = R"("清除所有多行边缘线")";
    commandMap[SCI_SEARCHANCHOR] = R"("设置搜索锚点")";
    commandMap[SCI_SEARCHNEXT] = R"("向后搜索文本")";
    commandMap[SCI_SEARCHPREV] = R"("向前搜索文本")";
    commandMap[SCI_LINESONSCREEN] = R"("获取屏幕可视行数")";
    commandMap[SCI_USEPOPUP] = R"("设置弹出菜单使用模式")";
    commandMap[SCI_SELECTIONISRECTANGLE] = R"("检查选择是否为矩形")";
    commandMap[SCI_SETZOOM] = R"("设置缩放级别")";
    commandMap[SCI_GETZOOM] = R"("获取当前缩放级别")";
    commandMap[SCI_CREATEDOCUMENT] = R"("创建文档")";
    commandMap[SCI_ADDREFDOCUMENT] = R"("增加文档引用计数")";
    commandMap[SCI_RELEASEDOCUMENT] = R"("减少文档引用计数")";
    commandMap[SCI_GETDOCUMENTOPTIONS] = R"("获取文档选项")";
    commandMap[SCI_GETMODEVENTMASK] = R"("获取模式事件掩码")";
    commandMap[SCI_SETCOMMANDEVENTS] = R"("设置命令事件")";
    commandMap[SCI_GETCOMMANDEVENTS] = R"("获取命令事件")";
    commandMap[SCI_SETFOCUS] = R"("设置焦点")";
    commandMap[SCI_GETFOCUS] = R"("获取焦点状态")";
    commandMap[SCI_SETSTATUS] = R"("设置状态")";
    commandMap[SCI_GETSTATUS] = R"("获取状态")";
    commandMap[SCI_SETMOUSEDOWNCAPTURES] = R"("设置鼠标按下捕获")";
    commandMap[SCI_GETMOUSEDOWNCAPTURES] = R"("获取鼠标按下捕获状态")";
    commandMap[SCI_SETMOUSEWHEELCAPTURES] = R"("设置鼠标滚轮捕获")";
    commandMap[SCI_GETMOUSEWHEELCAPTURES] = R"("获取鼠标滚轮捕获状态")";
    commandMap[SCI_SETCURSOR] = R"("设置光标类型")";
    commandMap[SCI_GETCURSOR] = R"("获取光标类型")";
    commandMap[SCI_SETCONTROLCHARSYMBOL] = R"("设置控制字符显示符号")";
    commandMap[SCI_GETCONTROLCHARSYMBOL] = R"("获取控制字符显示符号")";
    commandMap[SCI_WORDPARTLEFT] = R"("移动到单词部分的左侧")";
    commandMap[SCI_WORDPARTLEFTEXTEND] = R"("移动到单词部分的左侧并扩展选择")";
    commandMap[SCI_WORDPARTRIGHT] = R"("移动到单词部分的右侧")";
    commandMap[SCI_WORDPARTRIGHTEXTEND] = R"("移动到单词部分的右侧并扩展选择")";
    commandMap[SCI_SETVISIBLEPOLICY] = R"("设置可见性策略")";
    commandMap[SCI_DELLINELEFT] = R"("删除行左侧内容")";
    commandMap[SCI_DELLINERIGHT] = R"("删除行右侧内容")";
    commandMap[SCI_SETXOFFSET] = R"("设置X轴偏移")";
    commandMap[SCI_GETXOFFSET] = R"("获取X轴偏移")";
    commandMap[SCI_CHOOSECARETX] = R"("选择光标X坐标")";
    commandMap[SCI_GRABFOCUS] = R"("获取焦点")";
    commandMap[SCI_SETXCARETPOLICY] = R"("设置X轴光标策略")";
    commandMap[SCI_SETYCARETPOLICY] = R"("设置Y轴光标策略")";
    commandMap[SCI_SETPRINTWRAPMODE] = R"("设置打印换行模式")";
    commandMap[SCI_GETPRINTWRAPMODE] = R"("获取打印换行模式")";
    commandMap[SCI_SETHOTSPOTACTIVEFORE] = R"("设置热点区域激活时前景色")";
    commandMap[SCI_GETHOTSPOTACTIVEFORE] = R"("获取热点区域激活时前景色")";
    commandMap[SCI_SETHOTSPOTACTIVEBACK] = R"("设置热点区域激活时背景色")";
    commandMap[SCI_GETHOTSPOTACTIVEBACK] = R"("获取热点区域激活时背景色")";
    commandMap[SCI_SETHOTSPOTACTIVEUNDERLINE] = R"("设置热点区域激活时下划线")";
    commandMap[SCI_GETHOTSPOTACTIVEUNDERLINE] = R"("获取热点区域激活时下划线")";
    commandMap[SCI_SETHOTSPOTSINGLELINE] = R"("设置热点区域单行模式")";
    commandMap[SCI_GETHOTSPOTSINGLELINE] = R"("获取热点区域单行模式")";
    commandMap[SCI_PARADOWN] = R"("向下移动一个段落")";
    commandMap[SCI_PARADOWNEXTEND] = R"("向下移动一个段落并扩展选择")";
    commandMap[SCI_PARAUP] = R"("向上移动一个段落")";
    commandMap[SCI_PARAUPEXTEND] = R"("向上移动一个段落并扩展选择")";
    commandMap[SCI_POSITIONBEFORE] = R"("获取前一个位置")";
    commandMap[SCI_POSITIONAFTER] = R"("获取后一个位置")";
    commandMap[SCI_POSITIONRELATIVE] = R"("获取相对位置")";
    commandMap[SCI_POSITIONRELATIVECODEUNITS] = R"("获取相对代码单元位置")";
    commandMap[SCI_COPYRANGE] = R"("复制指定范围的文本")";
    commandMap[SCI_COPYTEXT] = R"("复制文本")";
    commandMap[SCI_SETSELECTIONMODE] = R"("设置选择模式")";
    commandMap[SCI_GETSELECTIONMODE] = R"("获取选择模式")";
    commandMap[SCI_GETMOVEEXTENDSSELECTION] = R"("获取移动时是否扩展选择")";
    commandMap[SCI_GETLINESELSTARTPOSITION] = R"("获取行选择起始位置")";
    commandMap[SCI_GETLINESELENDPOSITION] = R"("获取行选择结束位置")";
    commandMap[SCI_LINEDOWNRECTEXTEND] = R"("向下移动一行并扩展矩形选择")";
    commandMap[SCI_LINEUPRECTEXTEND] = R"("向上移动一行并扩展矩形选择")";
    commandMap[SCI_CHARLEFTRECTEXTEND] = R"("向左移动一个字符并扩展矩形选择")";
    commandMap[SCI_CHARRIGHTRECTEXTEND] = R"("向右移动一个字符并扩展矩形选择")";
    commandMap[SCI_HOMERECTEXTEND] = R"("移动到行首并扩展矩形选择")";
    commandMap[SCI_VCHOMERECTEXTEND] = R"("移动到可见区域行首并扩展矩形选择")";
    commandMap[SCI_LINEENDRECTEXTEND] = R"("移动到行尾并扩展矩形选择")";
    commandMap[SCI_PAGEUPRECTEXTEND] = R"("向上翻页并扩展矩形选择")";
    commandMap[SCI_PAGEDOWNRECTEXTEND] = R"("向下翻页并扩展矩形选择")";
    commandMap[SCI_STUTTEREDPAGEUP] = R"("逐行上翻页（不滚动）")";
    commandMap[SCI_STUTTEREDPAGEUPEXTEND] = R"("逐行上翻页并扩展选择")";
    commandMap[SCI_STUTTEREDPAGEDOWN] = R"("逐行下翻页（不滚动）")";
    commandMap[SCI_STUTTEREDPAGEDOWNEXTEND] = R"("逐行下翻页并扩展选择")";
    commandMap[SCI_WORDLEFTEND] = R"("移动到单词左侧边界")";
    commandMap[SCI_WORDLEFTENDEXTEND] = R"("移动到单词左侧边界并扩展选择")";
    commandMap[SCI_WORDRIGHTEND] = R"("移动到单词右侧边界")";
    commandMap[SCI_WORDRIGHTENDEXTEND] = R"("移动到单词右侧边界并扩展选择")";
    commandMap[SCI_SETWHITESPACECHARS] = R"("设置被视为空白字符的字符")";
    commandMap[SCI_GETWHITESPACECHARS] = R"("获取被视为空白字符的字符")";
    commandMap[SCI_SETPUNCTUATIONCHARS] = R"("设置被视为标点符号的字符")";
    commandMap[SCI_GETPUNCTUATIONCHARS] = R"("获取被视为标点符号的字符")";
    commandMap[SCI_SETCHARSDEFAULT] =  R"("将空白字符和标点符号设置为默认值")";
    commandMap[SCI_AUTOCGETCURRENT] = R"("获取当前自动完成选择项")";	
    commandMap[SCI_AUTOCGETCURRENTTEXT] = R"("获取当前自动完成选择项的文本")";
    commandMap[SCI_AUTOCSETCASEINSENSITIVEBEHAVIOUR] = R"("设置自动完成大小写不敏感行为")";
    commandMap[SCI_AUTOCGETCASEINSENSITIVEBEHAVIOUR] = R"("获取自动完成大小写不敏感行为")";
    commandMap[SCI_AUTOCSETMULTI] = R"("设置多自动完成模式")";	
    commandMap[SCI_AUTOCGETMULTI] = R"("获取多自动完成模式")";
    commandMap[SCI_AUTOCSETORDER] = R"("设置自动完成排序方式")";
    commandMap[SCI_AUTOCGETORDER] = R"("获取自动完成排序方式")";
    commandMap[SCI_ALLOCATE] = R"("分配内存")";
    commandMap[SCI_TARGETASUTF8] = R"("将目标文本作为UTF-8处理")";
    commandMap[SCI_SETLENGTHFORENCODE] = R"("设置编码长度")";
    commandMap[SCI_ENCODEDFROMUTF8] = R"("从UTF-8编码")";
    commandMap[SCI_FINDCOLUMN] = R"("查找指定列位置")";
    commandMap[SCI_GETCARETSTICKY] = R"("获取光标粘性状态")";
    commandMap[SCI_SETCARETSTICKY] = R"("设置光标粘性状态")";
    commandMap[SCI_TOGGLECARETSTICKY] = R"("切换光标粘性状态")";
    commandMap[SCI_SETPASTECONVERTENDINGS] = R"("设置粘贴时转换行尾格式")";
    commandMap[SCI_GETPASTECONVERTENDINGS] = R"("获取粘贴时转换行尾格式设置")";
    commandMap[SCI_SELECTIONDUPLICATE] = R"("复制选中的文本")";
    commandMap[SCI_SETCARETLINEBACKALPHA] = R"("设置光标行背景透明度")";
    commandMap[SCI_GETCARETLINEBACKALPHA] = R"("获取光标行背景透明度")";
    commandMap[SCI_SETCARETSTYLE] = R"("设置光标样式")";
    commandMap[SCI_GETCARETSTYLE] = R"("获取光标样式")";
    commandMap[SCI_SETINDICATORCURRENT] = R"("设置当前指示器")";
    commandMap[SCI_GETINDICATORCURRENT] = R"("获取当前指示器")";
    commandMap[SCI_SETINDICATORVALUE] = R"("设置指示器值")";
    commandMap[SCI_GETINDICATORVALUE] = R"("获取指示器值")";
    commandMap[SCI_INDICATORFILLRANGE] = R"("填充指示器范围")";
    commandMap[SCI_INDICATORCLEARRANGE] = R"("清除指示器范围")";
    commandMap[SCI_INDICATORALLONFOR] = R"("对指定范围启用所有指示器")";
    commandMap[SCI_INDICATORVALUEAT] = R"("获取指定位置的指示器值")";
    commandMap[SCI_INDICATORSTART] = R"("获取当前指示器的起始位置")";	
    commandMap[SCI_INDICATOREND] = R"("获取当前指示器的结束位置")";
    commandMap[SCI_SETPOSITIONCACHE] = R"("设置位置缓存")";
    commandMap[SCI_GETPOSITIONCACHE] = R"("获取位置缓存")";
    commandMap[SCI_COPYALLOWLINE] = R"("复制允许跨行")";
    commandMap[SCI_GETCHARACTERPOINTER] = R"("获取字符指针")";
    commandMap[SCI_GETRANGEPOINTER] = R"("获取范围指针")";
    commandMap[SCI_GETGAPPOSITION] = R"("获取间隙位置")";
    commandMap[SCI_INDICSETALPHA] = R"("设置指示器透明度")";
    commandMap[SCI_INDICGETALPHA] = R"("获取指示器透明度")";
    commandMap[SCI_INDICSETOUTLINEALPHA] = R"("设置指示器轮廓透明度")";
    commandMap[SCI_INDICGETOUTLINEALPHA] = R"("获取指示器轮廓透明度")";
    commandMap[SCI_SETEXTRAASCENT] = R"("设置额外上升空间")";
    commandMap[SCI_GETEXTRAASCENT] = R"("获取额外上升空间")";
    commandMap[SCI_SETEXTRADESCENT] = R"("设置额外下降空间")";
    commandMap[SCI_GETEXTRADESCENT] = R"("获取额外下降空间")";
    commandMap[SCI_MARKERSYMBOLDEFINED] = R"("检查标记符号是否已定义")";
    commandMap[SCI_MARGINSETTEXT] = R"("设置边距文本")";
    commandMap[SCI_MARGINGETTEXT] = R"("获取边距文本")";
    commandMap[SCI_MARGINSETSTYLE] = R"("设置边距样式")";
    commandMap[SCI_MARGINGETSTYLE] = R"("获取边距样式")";
    commandMap[SCI_MARGINSETSTYLES] = R"("设置边距样式集合")";
    commandMap[SCI_MARGINGETSTYLES] = R"("获取边距样式集合")";
    commandMap[SCI_MARGINTEXTCLEARALL] = R"("清除所有边距文本")";
    commandMap[SCI_MARGINSETSTYLEOFFSET] = R"("设置边距样式偏移")";	
    commandMap[SCI_MARGINGETSTYLEOFFSET] = R"("获取边距样式偏移")";
    commandMap[SCI_SETMARGINOPTIONS] = R"("设置边距选项")";
    commandMap[SCI_GETMARGINOPTIONS] = R"("获取边距选项")";
    commandMap[SCI_ANNOTATIONSETTEXT] = R"("设置注释文本")";
    commandMap[SCI_ANNOTATIONGETTEXT] = R"("获取注释文本")";
    commandMap[SCI_ANNOTATIONSETSTYLE] = R"("设置注释样式")";
    commandMap[SCI_ANNOTATIONGETSTYLE] = R"("获取注释样式")";
    commandMap[SCI_ANNOTATIONSETSTYLES] = R"("设置注释样式集合")";
    commandMap[SCI_ANNOTATIONGETSTYLES] = R"("获取注释样式集合")";
    commandMap[SCI_ANNOTATIONGETLINES] = R"("获取有注释的行数")";
    commandMap[SCI_ANNOTATIONCLEARALL] = R"("清除所有注释")";
    commandMap[SCI_ANNOTATIONSETVISIBLE] = R"("设置注释可见性")";
    commandMap[SCI_ANNOTATIONGETVISIBLE] = R"("获取注释可见性")";
    commandMap[SCI_ANNOTATIONSETSTYLEOFFSET] = R"("设置注释样式偏移")";
    commandMap[SCI_ANNOTATIONGETSTYLEOFFSET] = R"("获取注释样式偏移")";
    commandMap[SCI_RELEASEALLEXTENDEDSTYLES] = R"("释放所有扩展样式")";
    commandMap[SCI_ALLOCATEEXTENDEDSTYLES] = R"("分配扩展样式")";
    commandMap[SCI_ADDUNDOACTION] = R"("添加撤销操作")";
    commandMap[SCI_CHARPOSITIONFROMPOINT] = R"("从坐标点获取字符位置")";
    commandMap[SCI_CHARPOSITIONFROMPOINTCLOSE] = R"("从坐标点获取最近字符位置")";
    commandMap[SCI_SETMOUSESELECTIONRECTANGULARSWITCH] = R"("设置鼠标矩形选择开关")";
    commandMap[SCI_GETMOUSESELECTIONRECTANGULARSWITCH] = R"("获取鼠标矩形选择开关状态")";
    commandMap[SCI_SETMULTIPLESELECTION] = R"("设置多重选择")";
    commandMap[SCI_GETMULTIPLESELECTION] = R"("获取多重选择状态")";
    commandMap[SCI_SETADDITIONALSELECTIONTYPING] = R"("设置额外选择的输入行为")";
    commandMap[SCI_GETADDITIONALSELECTIONTYPING] = R"("获取额外选择的输入行为")";
    commandMap[SCI_SETADDITIONALCARETSBLINK] = R"("设置额外光标的闪烁状态")";
    commandMap[SCI_GETADDITIONALCARETSBLINK] = R"("获取额外光标的闪烁状态")";
    commandMap[SCI_SETADDITIONALCARETSVISIBLE] = R"("设置额外光标的可见性")";
    commandMap[SCI_GETADDITIONALCARETSVISIBLE] = R"("获取额外光标的可见性")";
    commandMap[SCI_GETSELECTIONS] = R"("获取选中区域数量")";
    commandMap[SCI_GETSELECTIONEMPTY] = R"("检查选中区域是否为空")";
    commandMap[SCI_CLEARSELECTIONS] = R"("清除所有选中区域")";
    commandMap[SCI_SETSELECTION] = R"("设置选中区域")";
    commandMap[SCI_ADDSELECTION] = R"("添加选中区域")";
    commandMap[SCI_DROPSELECTIONN] = R"("移除指定的选中区域")";
    commandMap[SCI_SETMAINSELECTION] = R"("设置主选中区域")";
    commandMap[SCI_GETMAINSELECTION] = R"("获取主选中区域")";
    commandMap[SCI_SETSELECTIONNCARET] = R"("设置指定选中区域的光标位置")";
    commandMap[SCI_GETSELECTIONNCARET] = R"("获取指定选中区域的光标位置")";
    commandMap[SCI_SETSELECTIONNANCHOR] = R"("设置指定选中区域的锚点位置")";
    commandMap[SCI_GETSELECTIONNANCHOR] = R"("获取指定选中区域的锚点位置")";
    commandMap[SCI_SETSELECTIONNCARETVIRTUALSPACE] = R"("设置指定选中区域在虚拟空间中的光标位置")";
    commandMap[SCI_GETSELECTIONNCARETVIRTUALSPACE] = R"("获取指定选中区域在虚拟空间中的光标位置")";
    commandMap[SCI_SETSELECTIONNANCHORVIRTUALSPACE] = R"("设置指定选中区域在虚拟空间中的锚点位置")";
    commandMap[SCI_GETSELECTIONNANCHORVIRTUALSPACE] = R"("获取指定选中区域在虚拟空间中的锚点位置")";
    commandMap[SCI_SETSELECTIONNSTART] = R"("设置指定选中区域的起始位置")";
    commandMap[SCI_GETSELECTIONNSTART] = R"("获取指定选中区域的起始位置")";
    commandMap[SCI_SETSELECTIONNEND] = R"("设置指定选中区域的结束位置")";
    commandMap[SCI_GETSELECTIONNEND] = R"("获取指定选中区域的结束位置")";
    commandMap[SCI_SETRECTANGULARSELECTIONCARET] = R"("设置矩形选择的光标位置")";
    commandMap[SCI_GETRECTANGULARSELECTIONCARET] = R"("获取矩形选择的光标位置")";
    commandMap[SCI_SETRECTANGULARSELECTIONANCHOR] = R"("设置矩形选择的锚点位置")";
    commandMap[SCI_GETRECTANGULARSELECTIONANCHOR] = R"("获取矩形选择的锚点位置")";
    commandMap[SCI_SETRECTANGULARSELECTIONCARETVIRTUALSPACE] = R"("设置矩形选择在虚拟空间中的光标位置")";
    commandMap[SCI_GETRECTANGULARSELECTIONCARETVIRTUALSPACE] = R"("获取矩形选择在虚拟空间中的光标位置")";
    commandMap[SCI_SETRECTANGULARSELECTIONANCHORVIRTUALSPACE] = R"("设置矩形选择在虚拟空间中的锚点位置")";
    commandMap[SCI_GETRECTANGULARSELECTIONANCHORVIRTUALSPACE] = R"("获取矩形选择在虚拟空间中的锚点位置")";
    commandMap[SCI_SETVIRTUALSPACEOPTIONS] = R"("设置虚拟空间选项")";
    commandMap[SCI_GETVIRTUALSPACEOPTIONS] = R"("获取虚拟空间选项")";
    commandMap[SCI_SETRECTANGULARSELECTIONMODIFIER] = R"("设置矩形选择修饰键")";
    commandMap[SCI_GETRECTANGULARSELECTIONMODIFIER] = R"("获取矩形选择修饰键")";
    commandMap[SCI_SETADDITIONALSELFORE] = R"("设置额外选择的前景色")";
    commandMap[SCI_SETADDITIONALSELBACK] = R"("设置额外选择的背景色")";
    commandMap[SCI_SETADDITIONALSELALPHA] = R"("设置额外选择的透明度")";
    commandMap[SCI_GETADDITIONALSELALPHA] = R"("获取额外选择的透明度")";
    commandMap[SCI_SETADDITIONALCARETFORE] = R"("设置额外光标的前景色")";
    commandMap[SCI_GETADDITIONALCARETFORE] = R"("获取额外光标的前景色")";
    commandMap[SCI_ROTATESELECTION] = R"("旋转选择区域")";
    commandMap[SCI_SWAPMAINANCHORCARET] = R"("交换主选择的锚点和光标位置")";
    commandMap[SCI_MULTIPLESELECTADDNEXT] = R"("添加下一个匹配项到多选")";
    commandMap[SCI_MULTIPLESELECTADDEACH] = R"("添加每个匹配项到多选")";
    commandMap[SCI_CHANGELEXERSTATE] = R"("更改词法分析器状态")";
    commandMap[SCI_CONTRACTEDFOLDNEXT] = R"("折叠下一个展开的代码块")";
    commandMap[SCI_VERTICALCENTRECARET] = R"("垂直居中显示光标")";
    commandMap[SCI_MOVESELECTEDLINESUP] = R"("向上移动选中的行")";
    commandMap[SCI_MOVESELECTEDLINESDOWN] = R"("向下移动选中的行")";
    commandMap[SCI_SETIDENTIFIER] = R"("设置标识符")";
    commandMap[SCI_GETIDENTIFIER] = R"("获取标识符")";
    commandMap[SCI_RGBAIMAGESETWIDTH] = R"("设置RGBA图像宽度")";
    commandMap[SCI_RGBAIMAGESETHEIGHT] = R"("设置RGBA图像高度")";
    commandMap[SCI_RGBAIMAGESETSCALE] = R"("设置RGBA图像缩放")";
    commandMap[SCI_MARKERDEFINERGBAIMAGE] = R"("定义RGBA图像标记")";
    commandMap[SCI_REGISTERRGBAIMAGE] = R"("注册RGBA图像")";
    commandMap[SCI_SCROLLTOSTART] = R"("滚动到开始位置")";
    commandMap[SCI_SCROLLTOEND] = R"("滚动到结束位置")";
    commandMap[SCI_SETTECHNOLOGY] = R"("设置渲染技术")";
    commandMap[SCI_GETTECHNOLOGY] = R"("获取渲染技术")";
    commandMap[SCI_CREATELOADER] = R"("创建加载器")";
    commandMap[SCI_FINDINDICATORSHOW] = R"("显示查找指示器")";
    commandMap[SCI_FINDINDICATORFLASH] = R"("闪烁查找指示器")";
    commandMap[SCI_FINDINDICATORHIDE] = R"("隐藏查找指示器")";
    commandMap[SCI_VCHOMEDISPLAY] = R"("垂直居中文本显示")";
    commandMap[SCI_VCHOMEDISPLAYEXTEND] = R"("扩展垂直居中文本显示")";
    commandMap[SCI_GETCARETLINEVISIBLEALWAYS] = R"("获取光标行是否始终可见")";
    commandMap[SCI_SETCARETLINEVISIBLEALWAYS] = R"("设置光标行始终可见")";
    commandMap[SCI_SETLINEENDTYPESALLOWED] = R"("设置允许的行尾类型")";
    commandMap[SCI_GETLINEENDTYPESALLOWED] = R"("获取允许的行尾类型")";
    commandMap[SCI_GETLINEENDTYPESACTIVE] = R"("获取活动的行尾类型")";
    commandMap[SCI_SETREPRESENTATION] = R"("设置文本表示方式")";
    commandMap[SCI_GETREPRESENTATION] = R"("获取文本表示方式")";
    commandMap[SCI_CLEARREPRESENTATION] = R"("清除文本表示方式")";
    commandMap[SCI_STARTRECORD] = R"("开始记录操作")";
    commandMap[SCI_STOPRECORD] = R"("停止记录操作")";
    commandMap[SCI_SETLEXER] = R"("设置词法分析器")";
    commandMap[SCI_GETLEXER] = R"("获取词法分析器")";
    commandMap[SCI_COLOURISE] = R"("为文本着色")";
    commandMap[SCI_SETPROPERTY] = R"("设置属性")";
    commandMap[SCI_SETKEYWORDS] = R"("设置关键字")";
    commandMap[SCI_SETLEXERLANGUAGE] = R"("设置词法分析器语言")";
    commandMap[SCI_LOADLEXERLIBRARY] = R"("加载词法分析器库")";
    commandMap[SCI_GETPROPERTY] = R"("获取属性")";
    commandMap[SCI_GETPROPERTYEXPANDED] = R"("获取展开后的属性")";
    commandMap[SCI_GETPROPERTYINT] = R"("获取整数属性")";
    commandMap[SCI_GETLEXERLANGUAGE] = R"("获取词法分析器语言")";
    commandMap[SCI_PRIVATELEXERCALL] = R"("词法分析器私有调用")";
    commandMap[SCI_PROPERTYNAMES] = R"("获取所有属性名称")";
    commandMap[SCI_PROPERTYTYPE] = R"("获取属性类型")";
    commandMap[SCI_DESCRIBEPROPERTY] = R"("描述属性")";
    commandMap[SCI_DESCRIBEKEYWORDSETS] = R"("描述关键字集")";
    commandMap[SCI_GETLINEENDTYPESSUPPORTED] = R"("获取支持的行尾类型")";
    commandMap[SCI_ALLOCATESUBSTYLES] = R"("分配子样式")";
    commandMap[SCI_GETSUBSTYLESSTART] = R"("获取子样式起始索引")";
    commandMap[SCI_GETSUBSTYLESLENGTH] = R"("获取子样式长度")";
    commandMap[SCI_GETSTYLEFROMSUBSTYLE] = R"("从子样式获取样式")";
    commandMap[SCI_GETPRIMARYSTYLEFROMSTYLE] = R"("从样式获取主要样式")";
    commandMap[SCI_FREESUBSTYLES] = R"("释放子样式")";
    commandMap[SCI_SETIDENTIFIERS] = R"("设置标识符")";
    commandMap[SCI_DISTANCETOSECONDARYSTYLES] = R"("设置到次要样式的距离")";
    commandMap[SCI_GETSUBSTYLEBASES] = R"("获取子样式基础")";
    commandMap[SCI_GETNAMEDSTYLES] = R"("获取命名样式")";
    commandMap[SCI_NAMEOFSTYLE] = R"("获取样式名称")";
    commandMap[SCI_TAGSOFSTYLE] = R"("获取样式标签")";
    commandMap[SCI_DESCRIPTIONOFSTYLE] = R"("获取样式描述")";
    return  commandMap.at(command);
}

sptr_t ScintillaBase::WndProc(unsigned int iMessage, uptr_t wParam, sptr_t lParam) {
    qDebug() << "iMessage" << QString(getCommandMap(iMessage).c_str()) << "wParam" << wParam << "lParam" << lParam;
	switch (iMessage) {
	case SCI_AUTOCSHOW:
		listType = 0;
		AutoCompleteStart(static_cast<Sci::Position>(wParam), ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_AUTOCCANCEL:
		ac.Cancel();
		break;

	case SCI_AUTOCACTIVE:
		return ac.Active();

	case SCI_AUTOCPOSSTART:
		return ac.posStart;

	case SCI_AUTOCCOMPLETE:
		AutoCompleteCompleted(0, SC_AC_COMMAND);
		break;

	case SCI_AUTOCSETSEPARATOR:
		ac.SetSeparator(static_cast<char>(wParam));
		break;

	case SCI_AUTOCGETSEPARATOR:
		return ac.GetSeparator();

	case SCI_AUTOCSTOPS:
		ac.SetStopChars(ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_AUTOCSELECT:
		ac.Select(ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_AUTOCGETCURRENT:
		return AutoCompleteGetCurrent();

	case SCI_AUTOCGETCURRENTTEXT:
		return AutoCompleteGetCurrentText(CharPtrFromSPtr(lParam));

	case SCI_AUTOCSETCANCELATSTART:
		ac.cancelAtStartPos = wParam != 0;
		break;

	case SCI_AUTOCGETCANCELATSTART:
		return ac.cancelAtStartPos;

	case SCI_AUTOCSETFILLUPS:
		ac.SetFillUpChars(ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_AUTOCSETCHOOSESINGLE:
		ac.chooseSingle = wParam != 0;
		break;

	case SCI_AUTOCGETCHOOSESINGLE:
		return ac.chooseSingle;

	case SCI_AUTOCSETIGNORECASE:
		ac.ignoreCase = wParam != 0;
		break;

	case SCI_AUTOCGETIGNORECASE:
		return ac.ignoreCase;

	case SCI_AUTOCSETCASEINSENSITIVEBEHAVIOUR:
		ac.ignoreCaseBehaviour = static_cast<unsigned int>(wParam);
		break;

	case SCI_AUTOCGETCASEINSENSITIVEBEHAVIOUR:
		return ac.ignoreCaseBehaviour;

	case SCI_AUTOCSETMULTI:
		multiAutoCMode = static_cast<int>(wParam);
		break;

	case SCI_AUTOCGETMULTI:
		return multiAutoCMode;

	case SCI_AUTOCSETORDER:
		ac.autoSort = static_cast<int>(wParam);
		break;

	case SCI_AUTOCGETORDER:
		return ac.autoSort;

	case SCI_USERLISTSHOW:
		listType = static_cast<int>(wParam);
		AutoCompleteStart(0, ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_AUTOCSETAUTOHIDE:
		ac.autoHide = wParam != 0;
		break;

	case SCI_AUTOCGETAUTOHIDE:
		return ac.autoHide;

	case SCI_AUTOCSETDROPRESTOFWORD:
		ac.dropRestOfWord = wParam != 0;
		break;

	case SCI_AUTOCGETDROPRESTOFWORD:
		return ac.dropRestOfWord;

	case SCI_AUTOCSETMAXHEIGHT:
		ac.lb->SetVisibleRows(static_cast<int>(wParam));
		break;

	case SCI_AUTOCGETMAXHEIGHT:
		return ac.lb->GetVisibleRows();

	case SCI_AUTOCSETMAXWIDTH:
		maxListWidth = static_cast<int>(wParam);
		break;

	case SCI_AUTOCGETMAXWIDTH:
		return maxListWidth;

	case SCI_REGISTERIMAGE:
		ac.lb->RegisterImage(static_cast<int>(wParam), ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_REGISTERRGBAIMAGE:
		ac.lb->RegisterRGBAImage(static_cast<int>(wParam), static_cast<int>(sizeRGBAImage.x), static_cast<int>(sizeRGBAImage.y),
			ConstUCharPtrFromSPtr(lParam));
		break;

	case SCI_CLEARREGISTEREDIMAGES:
		ac.lb->ClearRegisteredImages();
		break;

	case SCI_AUTOCSETTYPESEPARATOR:
		ac.SetTypesep(static_cast<char>(wParam));
		break;

	case SCI_AUTOCGETTYPESEPARATOR:
		return ac.GetTypesep();

	case SCI_CALLTIPSHOW:
		CallTipShow(LocationFromPosition(static_cast<Sci::Position>(wParam)),
			ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_CALLTIPCANCEL:
		ct.CallTipCancel();
		break;

	case SCI_CALLTIPACTIVE:
		return ct.inCallTipMode;

	case SCI_CALLTIPPOSSTART:
		return ct.posStartCallTip;

	case SCI_CALLTIPSETPOSSTART:
		ct.posStartCallTip = static_cast<Sci::Position>(wParam);
		break;

	case SCI_CALLTIPSETHLT:
		ct.SetHighlight(static_cast<int>(wParam), static_cast<int>(lParam));
		break;

	case SCI_CALLTIPSETBACK:
		ct.colourBG = ColourDesired(static_cast<int>(wParam));
		vs.styles[STYLE_CALLTIP].back = ct.colourBG;
		InvalidateStyleRedraw();
		break;

	case SCI_CALLTIPSETFORE:
		ct.colourUnSel = ColourDesired(static_cast<int>(wParam));
		vs.styles[STYLE_CALLTIP].fore = ct.colourUnSel;
		InvalidateStyleRedraw();
		break;

	case SCI_CALLTIPSETFOREHLT:
		ct.colourSel = ColourDesired(static_cast<int>(wParam));
		InvalidateStyleRedraw();
		break;

	case SCI_CALLTIPUSESTYLE:
		ct.SetTabSize(static_cast<int>(wParam));
		InvalidateStyleRedraw();
		break;

	case SCI_CALLTIPSETPOSITION:
		ct.SetPosition(wParam != 0);
		InvalidateStyleRedraw();
		break;

	case SCI_USEPOPUP:
		displayPopupMenu = static_cast<int>(wParam);
		break;
    case SCI_GETNAMEDSTYLES:
        qDebug() << "------------SCI_NAMEOFSTYLE";
        break;
    case SCI_NAMEOFSTYLE:
        break;

#ifdef SCI_LEXER
	case SCI_SETLEXER:
		DocumentLexState()->SetLexer(static_cast<int>(wParam));
		break;

	case SCI_GETLEXER:
		return DocumentLexState()->lexLanguage;

	case SCI_COLOURISE:
		if (DocumentLexState()->lexLanguage == SCLEX_CONTAINER) {
			pdoc->ModifiedAt(static_cast<Sci::Position>(wParam));
			NotifyStyleToNeeded((lParam == -1) ? pdoc->Length() : lParam);
		} else {
			DocumentLexState()->Colourise(static_cast<Sci::Position>(wParam), lParam);
		}
		Redraw();
		break;

	case SCI_SETPROPERTY:
		DocumentLexState()->PropSet(ConstCharPtrFromUPtr(wParam),
		          ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_GETPROPERTY:
		return StringResult(lParam, DocumentLexState()->PropGet(ConstCharPtrFromUPtr(wParam)));

	case SCI_GETPROPERTYEXPANDED:
		return DocumentLexState()->PropGetExpanded(ConstCharPtrFromUPtr(wParam),
			CharPtrFromSPtr(lParam));

	case SCI_GETPROPERTYINT:
		return DocumentLexState()->PropGetInt(ConstCharPtrFromUPtr(wParam), static_cast<int>(lParam));

	case SCI_SETKEYWORDS:
		DocumentLexState()->SetWordList(static_cast<int>(wParam), ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_SETLEXERLANGUAGE:
		DocumentLexState()->SetLexerLanguage(ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_GETLEXERLANGUAGE:
		return StringResult(lParam, DocumentLexState()->GetName());

	case SCI_PRIVATELEXERCALL:
		return reinterpret_cast<sptr_t>(
			DocumentLexState()->PrivateCall(static_cast<int>(wParam), reinterpret_cast<void *>(lParam)));

#ifdef INCLUDE_DEPRECATED_FEATURES
	case SCI_GETSTYLEBITSNEEDED:
		return 8;
#endif

	case SCI_PROPERTYNAMES:
		return StringResult(lParam, DocumentLexState()->PropertyNames());

	case SCI_PROPERTYTYPE:
		return DocumentLexState()->PropertyType(ConstCharPtrFromUPtr(wParam));

	case SCI_DESCRIBEPROPERTY:
		return StringResult(lParam,
				    DocumentLexState()->DescribeProperty(ConstCharPtrFromUPtr(wParam)));

	case SCI_DESCRIBEKEYWORDSETS:
		return StringResult(lParam, DocumentLexState()->DescribeWordListSets());

	case SCI_GETLINEENDTYPESSUPPORTED:
		return DocumentLexState()->LineEndTypesSupported();

	case SCI_ALLOCATESUBSTYLES:
		return DocumentLexState()->AllocateSubStyles(static_cast<int>(wParam), static_cast<int>(lParam));

	case SCI_GETSUBSTYLESSTART:
		return DocumentLexState()->SubStylesStart(static_cast<int>(wParam));

	case SCI_GETSUBSTYLESLENGTH:
		return DocumentLexState()->SubStylesLength(static_cast<int>(wParam));

	case SCI_GETSTYLEFROMSUBSTYLE:
		return DocumentLexState()->StyleFromSubStyle(static_cast<int>(wParam));

	case SCI_GETPRIMARYSTYLEFROMSTYLE:
		return DocumentLexState()->PrimaryStyleFromStyle(static_cast<int>(wParam));

	case SCI_FREESUBSTYLES:
		DocumentLexState()->FreeSubStyles();
		break;

	case SCI_SETIDENTIFIERS:
		DocumentLexState()->SetIdentifiers(static_cast<int>(wParam),
						   ConstCharPtrFromSPtr(lParam));
		break;

	case SCI_DISTANCETOSECONDARYSTYLES:
		return DocumentLexState()->DistanceToSecondaryStyles();

	case SCI_GETSUBSTYLEBASES:
		return StringResult(lParam, DocumentLexState()->GetSubStyleBases());

	case SCI_GETNAMEDSTYLES:
		return DocumentLexState()->NamedStyles();

	case SCI_NAMEOFSTYLE:
		return StringResult(lParam, DocumentLexState()->
				    NameOfStyle(static_cast<int>(wParam)));

	case SCI_TAGSOFSTYLE:
		return StringResult(lParam, DocumentLexState()->
				    TagsOfStyle(static_cast<int>(wParam)));

	case SCI_DESCRIPTIONOFSTYLE:
		return StringResult(lParam, DocumentLexState()->
				    DescriptionOfStyle(static_cast<int>(wParam)));

#endif

	default:
		return Editor::WndProc(iMessage, wParam, lParam);
	}
	return 0;
}
