#include <bits/stdc++.h>
#include <windows.h>
using namespace std;

struct Rec {
    int id;
    string type, name, feature, contact, date, status, place;
};

static vector<Rec> g_recs;
static vector<Rec> g_queryResults;
static bool g_hasQuery = false;
static int g_scroll = 0;
static int g_nav = 0;
static int g_mode = 1;
static int g_focus = 0;
static int g_fieldFocus = -1;
static int g_modal = 0;
static int g_detailId = 0;
static int g_editFocus = -1;
static int g_dropdown = 0;
static int g_sortState = 0; // 0=未排序 1=日期正序 2=日期倒序
static int g_claimId = 0;
static bool g_dragScroll = false;
static int g_dragGrab = 0;
static bool g_caretCreated = false;
static wstring g_pubType;
static wstring g_editType;
static string g_typeFilter = "全部";
static string g_statusFilter = "全部";
static wstring g_keyword;
static wstring g_place;
static wstring g_fields[8];
static wstring g_editFields[6];
static wstring g_editHints[6];
static wstring g_hint;

static const int CW = 1200;
static const int CH = 800;
static const int SIDEBAR = 210;
static const int MX = 240;
static const int MW = 930;
static const int ROW_H = 48;

static const COLORREF C_BG      = RGB(246, 248, 251);
static const COLORREF C_CARD    = RGB(255, 255, 255);
static const COLORREF C_MUTED   = RGB(241, 244, 249);
static const COLORREF C_BORDER  = RGB(224, 230, 240);
static const COLORREF C_TEXT    = RGB(31, 41, 55);
static const COLORREF C_SUB     = RGB(107, 114, 128);
static const COLORREF C_BLUE    = RGB(37, 99, 235);
static const COLORREF C_BLUEBG  = RGB(235, 243, 255);
static const COLORREF C_GREEN   = RGB(16, 150, 110);
static const COLORREF C_GREENBG = RGB(231, 248, 241);
static const COLORREF C_ORANGE  = RGB(200, 120, 20);
static const COLORREF C_ORANGEBG= RGB(255, 245, 230);
static const COLORREF C_PURPLE  = RGB(124, 82, 210);
static const COLORREF C_PURPLEBG= RGB(243, 238, 255);
static const COLORREF C_RED     = RGB(210, 60, 60);
static const COLORREF C_DIM     = RGB(203, 213, 225);

static wstring toW(const string &s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(936, 0, s.c_str(), -1, NULL, 0);
    wstring w(n - 1, L'\0');
    MultiByteToWideChar(936, 0, s.c_str(), -1, &w[0], n);
    return w;
}

static string toA(const wstring &w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(936, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    string s(n - 1, '\0');
    WideCharToMultiByte(936, 0, w.c_str(), -1, &s[0], n, NULL, NULL);
    return s;
}

static wstring numW(int n) {
    wchar_t buf[32];
    swprintf(buf, 32, L"%d", n);
    return wstring(buf);
}

static string numA(int n) {
    char buf[32];
    sprintf(buf, "%d", n);
    return string(buf);
}

static wstring getModuleDirW() {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(NULL, buf, MAX_PATH);
    wstring s(buf);
    size_t p = s.find_last_of(L"\\/");
    return s.substr(0, p + 1);
}

struct Fonts {
    HFONT h1, h2, body, sm, num;
    void create() {
        h1   = CreateFontW(-26, 0, 0, 0, 500, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei");
        h2   = CreateFontW(-17, 0, 0, 0, 500, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei");
        body = CreateFontW(-14, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei");
        sm   = CreateFontW(-12, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei");
        num  = CreateFontW(-26, 0, 0, 0, 500, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei");
    }
    void release() {
        DeleteObject(h1); DeleteObject(h2); DeleteObject(body);
        DeleteObject(sm); DeleteObject(num);
    }
};

static void fillRect(HDC hdc, int x, int y, int w, int h, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    RECT rc = {x, y, x + w, y + h};
    FillRect(hdc, &rc, br);
    DeleteObject(br);
}

static void roundBox(HDC hdc, int x, int y, int w, int h,
                     COLORREF fill, COLORREF border, int radius) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    RoundRect(hdc, x, y, x + w, y + h, radius, radius);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBr);
    DeleteObject(pen);
    DeleteObject(br);
}

static void drawText(HDC hdc, const wstring &s, int x, int y, int w, int h,
                     HFONT font, COLORREF c, UINT align = DT_LEFT) {
    HFONT old = (HFONT)SelectObject(hdc, font);
    SetTextColor(hdc, c);
    SetBkMode(hdc, TRANSPARENT);
    RECT rc = {x, y, x + w, y + h};
    DrawTextW(hdc, s.c_str(), -1, &rc,
              DT_SINGLELINE | DT_VCENTER | align | DT_END_ELLIPSIS);
    SelectObject(hdc, old);
}

static void drawBadge(HDC hdc, int x, int y, const wstring &s,
                      COLORREF fg, COLORREF bg, HFONT font) {
    SIZE sz;
    HFONT old = (HFONT)SelectObject(hdc, font);
    GetTextExtentPoint32W(hdc, s.c_str(), (int)s.size(), &sz);
    SelectObject(hdc, old);
    int w = max(48, (int)sz.cx + 20);
    roundBox(hdc, x, y, w, 24, bg, bg, 12);
    drawText(hdc, s, x, y, w, 24, font, fg, DT_CENTER);
}

static void drawDropdownBox(HDC hdc, const Fonts &f, int x, int y, int w, int h,
                            const wstring &val, bool open) {
    roundBox(hdc, x, y, w, h, open ? C_BLUEBG : C_CARD,
             open ? C_BLUE : C_BORDER, 7);
    drawText(hdc, val, x + 12, y, w - 44, h, f.body, C_TEXT);
    drawText(hdc, L"v", x + w - 30, y, 20, h, f.sm, C_SUB, DT_CENTER);
}

static void drawDropdownList(HDC hdc, const Fonts &f, int x, int y, int w,
                             int itemH, const wstring &selected,
                             const wstring *opts, int count) {
    roundBox(hdc, x, y, w, itemH * count, C_CARD, C_BLUE, 7);
    for (int i = 0; i < count; i++) {
        int iy = y + i * itemH;
        if (opts[i] == selected) fillRect(hdc, x + 1, iy + 1, w - 2, itemH - 2, C_BLUEBG);
        if (i > 0) fillRect(hdc, x + 8, iy, w - 16, 1, C_BORDER);
        drawText(hdc, opts[i], x + 12, iy, w - 24, itemH, f.body,
                 opts[i] == selected ? C_BLUE : C_TEXT);
    }
}

static bool parseRecLine(const string &line, Rec &r) {
    istringstream iss(line);
    string typ, nm, ft, ct, dt, st, pl;
    if (!(iss >> r.id >> typ >> nm >> ft >> ct >> dt >> st >> pl)) return false;
    r.type = typ; r.name = nm; r.feature = ft; r.contact = ct;
    r.date = dt; r.status = st; r.place = pl;
    return true;
}

static void loadRecords() {
    g_recs.clear();
    string path = toA(getModuleDirW() + L"data.txt");
    ifstream ifile(path.c_str());
    if (!ifile) return;
    string line;
    while (getline(ifile, line)) {
        if (line.empty()) continue;
        Rec r;
        if (parseRecLine(line, r)) g_recs.push_back(r);
    }
}

static string runTask(const string &commands) {
    wstring dirW = getModuleDirW();
    wstring exeW = dirW + L"task.exe";
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;
    HANDLE hInR = NULL, hInW = NULL, hOutR = NULL, hOutW = NULL;
    if (!CreatePipe(&hInR, &hInW, &sa, 0)) return "";
    SetHandleInformation(hInW, HANDLE_FLAG_INHERIT, 0);
    if (!CreatePipe(&hOutR, &hOutW, &sa, 0)) {
        CloseHandle(hInR); CloseHandle(hInW); return "";
    }
    SetHandleInformation(hOutR, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = hInR;
    si.hStdOutput = hOutW;
    si.hStdError = hOutW;

    wstring cmdW = L"\"" + exeW + L"\"";
    BOOL ok = CreateProcessW(NULL, &cmdW[0], NULL, NULL, TRUE,
                             CREATE_NO_WINDOW, NULL, dirW.c_str(), &si, &pi);
    CloseHandle(hInR);
    CloseHandle(hOutW);
    if (!ok) {
        CloseHandle(hInW); CloseHandle(hOutR);
        return "";
    }
    DWORD written = 0;
    if (!commands.empty()) {
        WriteFile(hInW, commands.data(), (DWORD)commands.size(), &written, NULL);
    }
    CloseHandle(hInW);

    string out;
    char buf[4096];
    DWORD read = 0;
    while (ReadFile(hOutR, buf, sizeof(buf), &read, NULL) && read > 0) {
        out.append(buf, read);
    }
    CloseHandle(hOutR);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return out;
}

static wstring feedbackFrom(const string &out) {
    const char *keys[] = {"成功", "失败", "非法", "无效", "已被认领", "未找到", "暂无数据"};
    istringstream iss(out);
    string line;
    while (getline(iss, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        for (int i = 0; i < 7; i++) {
            if (line.find(keys[i]) != string::npos) {
                if (line.find("请选择功能") != string::npos) break;
                return toW(line);
            }
        }
    }
    return toW("操作已完成");
}

static void parseQueryOutput(const string &out) {
    g_queryResults.clear();
    size_t pos = out.find("查询结果");
    if (pos == string::npos) return;
    pos = out.find('\n', pos);
    if (pos == string::npos) return;
    istringstream iss(out.substr(pos + 1));
    string line;
    while (getline(iss, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.find("共 ") != string::npos) break;
        Rec r;
        if (parseRecLine(line, r)) g_queryResults.push_back(r);
    }
    g_hasQuery = true;
}

static bool hasSpace(const string &s) {
    return s.find(' ') != string::npos;
}

static bool validDate(const string &s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (s[i] < '0' || s[i] > '9') return false;
    }
    int y = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + (s[3] - '0');
    int m = (s[5] - '0') * 10 + (s[6] - '0');
    int d = (s[8] - '0') * 10 + (s[9] - '0');
    if (y < 1 || m < 1 || m > 12 || d < 1) return false;
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = days[m];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) maxDay = 29;
    return d <= maxDay;
}

static void showHint(HWND hwnd, const wstring &s) {
    g_hint = s;
    SetTimer(hwnd, 1, 3200, NULL);
    InvalidateRect(hwnd, NULL, FALSE);
}

// 系统原生插入符：仅在焦点切换时 ShowCaret 让系统开始闪烁，
// 输入/重绘时只 SetCaretPos 移动位置，不打断系统闪烁节奏。
static void syncCaret(HWND hwnd, HDC hdc, HFONT bodyFont, bool restart) {
    int x = -1, y = -1;
    const wstring *txt = NULL;
    if (g_dropdown == 0 && g_modal == 2 && g_editFocus >= 1 && g_editFocus <= 5) {
        int yy = 222 + g_editFocus * 48 + 22;
        x = 342; y = yy + 7; txt = &g_editFields[g_editFocus];
    } else if (g_dropdown == 0 && g_modal == 0 && g_nav == 1
               && g_fieldFocus >= 1 && g_fieldFocus <= 5) {
        int col = g_fieldFocus % 2, row = g_fieldFocus / 2;
        int bx = (col == 0) ? (MX + 24) : (MX + 494);
        int by = 202 + row * 82 + 26;
        x = bx + 12; y = by + 10; txt = &g_fields[g_fieldFocus];
    } else if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2)) {
        int qy = (g_nav == 0) ? 214 : 110;
        if (g_focus == 1) {
            x = MX + 18 + 12; y = qy + 92 + 9; txt = &g_keyword;
        } else if (g_focus == 2) {
            x = MX + 18 + 290 + 12; y = qy + 92 + 9; txt = &g_place;
        }
    }
    if (x < 0) {
        if (g_caretCreated) {
            DestroyCaret();
            g_caretCreated = false;
        }
        return;
    }
    SIZE sz = {0, 0};
    if (txt && !txt->empty()) {
        bool ownFont = false;
        if (!bodyFont) {
            bodyFont = CreateFontW(-14, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET,
                                   0, 0, 0, 0, L"Microsoft YaHei");
            ownFont = true;
        }
        HFONT old = (HFONT)SelectObject(hdc, bodyFont);
        GetTextExtentPoint32W(hdc, txt->c_str(), (int)txt->size(), &sz);
        SelectObject(hdc, old);
        if (ownFont) DeleteObject(bodyFont);
    }
    int cx = x + sz.cx, cy = y;
    if (restart || !g_caretCreated) {
        if (g_caretCreated) DestroyCaret();
        CreateCaret(hwnd, NULL, 2, 20); // 2px 宽，系统原生闪烁
        g_caretCreated = true;
        SetCaretPos(cx, cy);
        ShowCaret(hwnd);                // 之后由系统自动一亮一亮地闪烁
    } else {
        SetCaretPos(cx, cy);            // 只移动，不重置闪烁相位
    }
}

static const Rec* findRecById(int id) {
    for (size_t i = 0; i < g_recs.size(); i++) {
        if (g_recs[i].id == id) return &g_recs[i];
    }
    return NULL;
}

static vector<const Rec*> getViewRecords() {
    vector<const Rec*> out;
    if (g_nav == 3) {
        for (size_t i = 0; i < g_recs.size(); i++)
            if (g_recs[i].status == "未认领") out.push_back(&g_recs[i]);
        return out;
    }
    if (g_nav == 2 && g_hasQuery) {
        for (size_t i = 0; i < g_queryResults.size(); i++) out.push_back(&g_queryResults[i]);
        return out;
    }
    for (size_t i = 0; i < g_recs.size(); i++) out.push_back(&g_recs[i]);
    return out;
}

struct ScrollMetrics {
    int maxVisible, maxScroll;
    int trackY, trackH, thumbY, thumbH;
};

// 计算当前页面列表滚动条的位置与尺寸；无需滚动时返回 false
static bool getScrollMetrics(ScrollMetrics &m) {
    if (g_modal != 0) return false;
    int y, h;
    if (g_nav == 0) { y = 388; h = 382; }
    else if (g_nav == 2) { y = 284; h = 486; }
    else if (g_nav == 3) { y = 206; h = 564; }
    else return false;
    vector<const Rec*> view = getViewRecords();
    m.maxVisible = max(1, (h - 83) / ROW_H);
    m.maxScroll = max(0, (int)view.size() - m.maxVisible);
    if (m.maxScroll <= 0) return false;
    m.trackY = y + 71 + 4;
    m.trackH = (y + h - 10) - m.trackY;
    if (m.trackH <= 20) return false;
    m.thumbH = max(30, m.trackH * m.maxVisible / (int)view.size());
    if (m.thumbH > m.trackH) m.thumbH = m.trackH;
    m.thumbY = m.trackY + (m.trackH - m.thumbH) * g_scroll / m.maxScroll;
    return true;
}

static void execPublish(HWND hwnd) {
    string vals[6];
    const wstring labels[] = {toW("物品名称"), toW("物品特征"), toW("联系人"), toW("发布日期"), toW("地点")};
    vals[0] = toA(g_pubType);
    for (int i = 1; i <= 5; i++) {
        if (g_fields[i].empty()) {
            showHint(hwnd, wstring(labels[i - 1]) + toW("不能为空"));
            return;
        }
        vals[i] = toA(g_fields[i]);
    }
    if (!validDate(vals[4])) {
        showHint(hwnd, toW("日期不合法，应为 YYYY-MM-DD 且年月日有效"));
        return;
    }
    for (int i = 0; i <= 5; i++) {
        if (hasSpace(vals[i])) {
            showHint(hwnd, toW("字段内不能包含空格"));
            return;
        }
    }
    string cmd = "1\n" + vals[0] + "\n" + vals[1] + "\n" + vals[2] + "\n"
               + vals[3] + "\n" + vals[4] + "\n" + vals[5] + "\n0\n";
    string out = runTask(cmd);
    if (out.empty()) {
        showHint(hwnd, toW("未找到 task.exe，请与本程序放在同一文件夹"));
        return;
    }
    loadRecords();
    showHint(hwnd, feedbackFrom(out));
    for (int i = 1; i <= 5; i++) g_fields[i] = L"";
    g_pubType = toW("失物");
    g_fieldFocus = -1;
    g_dropdown = 0;
    g_hasQuery = false;
    g_scroll = 0;
    g_nav = 0;
}

static string buildQueryCmd() {
    string cmd = "3\n";
    if (g_mode == 0) cmd += "1\n" + toA(g_keyword) + "\n";
    else if (g_mode == 1) cmd += "2\n" + toA(g_keyword) + "\n";
    else cmd += "3\n";
    cmd += toA(g_place) + "\n" + g_typeFilter + "\n" + g_statusFilter + "\n0\n";
    return cmd;
}

static void execQuery(HWND hwnd) {
    string cmd = buildQueryCmd();
    string out = runTask(cmd);
    if (out.empty()) {
        showHint(hwnd, toW("未找到 task.exe，请与本程序放在同一文件夹"));
        return;
    }
    parseQueryOutput(out);
    // 在「记录总览」页点查询后切到「查询中心」，直接展示过滤结果
    if (g_nav == 0) {
        g_nav = 2;
        g_focus = 0;
        g_fieldFocus = -1;
        g_dropdown = 0;
    }
    showHint(hwnd, toW("查询完成，共 ") + numW((int)g_queryResults.size()) + toW(" 条"));
    g_scroll = 0;
}

static void execUpdate(HWND hwnd) {
    string vals[6];
    vals[0] = toA(g_editType);
    for (int i = 1; i < 6; i++) {
        wstring cur = g_editFields[i].empty() ? g_editHints[i] : g_editFields[i];
        if (cur.empty()) {
            showHint(hwnd, toW("请填写完整字段"));
            return;
        }
        vals[i] = toA(cur);
    }
    if (!validDate(vals[4])) {
        showHint(hwnd, toW("日期不合法，应为 YYYY-MM-DD 且年月日有效"));
        return;
    }
    for (int i = 0; i < 6; i++) {
        if (hasSpace(vals[i])) {
            showHint(hwnd, toW("字段内不能包含空格"));
            return;
        }
    }
    string cmd = "4\n" + numA(g_detailId) + "\n" + vals[0] + "\n" + vals[1] + "\n"
               + vals[2] + "\n" + vals[3] + "\n" + vals[4] + "\n" + vals[5] + "\n0\n";
    string out = runTask(cmd);
    loadRecords();
    g_modal = 0;
    g_dropdown = 0;
    g_hasQuery = false;
    showHint(hwnd, feedbackFrom(out));
}

static void execClaim(HWND hwnd, int id) {
    string out = runTask("6\n" + numA(id) + "\n0\n");
    loadRecords();
    g_modal = 0;
    g_dropdown = 0;
    g_hasQuery = false;
    showHint(hwnd, feedbackFrom(out));
}

static void execDelete(HWND hwnd, int id) {
    string out = runTask("2\n" + numA(id) + "\n0\n");
    loadRecords();
    g_modal = 0;
    g_dropdown = 0;
    g_hasQuery = false;
    showHint(hwnd, feedbackFrom(out));
}

static void execSort(HWND hwnd, bool desc) {
    string out = runTask(desc ? "5\n2\n0\n" : "5\n1\n0\n");
    loadRecords();
    g_sortState = desc ? 2 : 1;
    // 保留当前查询条件：排序后再按同样的条件查询一次，拿到有序的过滤结果
    if (g_hasQuery) {
        string qout = runTask(buildQueryCmd());
        if (!qout.empty()) parseQueryOutput(qout);
    }
    g_scroll = 0;
    g_dropdown = 0;
    showHint(hwnd, desc ? toW("已按日期倒序排序并保存") : toW("已按日期正序排序并保存"));
}

static void drawShell(HDC hdc, const Fonts &f) {
    fillRect(hdc, 0, 0, CW, CH, C_BG);
    fillRect(hdc, 0, 0, SIDEBAR, CH, C_CARD);
    fillRect(hdc, SIDEBAR - 1, 0, 1, CH, C_BORDER);

    roundBox(hdc, 22, 24, 38, 38, C_BLUE, C_BLUE, 10);
    drawText(hdc, L"SHU", 22, 24, 38, 38, f.body, C_CARD, DT_CENTER);
    drawText(hdc, toW("校园失物招领"), 70, 22, 130, 24, f.body, C_TEXT);
    drawText(hdc, L"Campus Finder", 70, 46, 130, 18, f.sm, C_SUB);

    const wstring nav[] = {toW("记录总览"), toW("发布物品"), toW("查询中心"),
                           toW("认领管理"), toW("数据统计")};
    for (int i = 0; i < 5; i++) {
        int y = 126 + i * 52;
        if (g_nav == i) {
            roundBox(hdc, 14, y, SIDEBAR - 28, 42, C_BLUEBG, C_BLUEBG, 8);
            drawText(hdc, nav[i], 30, y, SIDEBAR - 58, 42, f.body, C_BLUE);
        } else {
            drawText(hdc, nav[i], 30, y, SIDEBAR - 58, 42, f.body, C_SUB);
        }
    }
    fillRect(hdc, 14, 712, SIDEBAR - 28, 1, C_BORDER);
    drawText(hdc, toW("本地数据已连接"), 24, 726, SIDEBAR - 48, 20, f.sm, C_SUB);
    drawText(hdc, toW("data.txt · 自动保存"), 24, 748, SIDEBAR - 48, 20, f.sm, C_GREEN);

    const wstring titles[] = {toW("记录总览"), toW("发布物品"), toW("查询中心"),
                              toW("认领管理"), toW("数据统计")};
    const wstring subs[] = {
        toW("查找失物，登记招领，让每一件物品找到主人。"),
        toW("填写物品信息，提交后自动保存并刷新列表。"),
        toW("按名称、关键词、地点与条件组合检索。"),
        toW("核对未认领记录，登记认领结果。"),
        toW("查看失物、招领与地点分布情况。")
    };
    drawText(hdc, titles[g_nav], MX, 26, 380, 34, f.h1, C_TEXT);
    drawText(hdc, subs[g_nav], MX, 60, 540, 22, f.sm, C_SUB);

    wstring btn = (g_nav == 0) ? toW("+ 发布物品") : toW("返回总览");
    roundBox(hdc, MX + MW - 140, 36, 140, 38, C_BLUE, C_BLUE, 8);
    drawText(hdc, btn, MX + MW - 140, 36, 140, 38, f.body, C_CARD, DT_CENTER);
}

static void drawStatCards(HDC hdc, const Fonts &f, int y) {
    int lost = 0, found = 0, claimed = 0;
    for (size_t i = 0; i < g_recs.size(); i++) {
        if (g_recs[i].type == "失物") lost++;
        if (g_recs[i].type == "招领") found++;
        if (g_recs[i].status == "已认领") claimed++;
    }
    const wstring labels[] = {toW("全部记录"), toW("失物登记"), toW("招领登记"), toW("成功认领")};
    int nums[] = {(int)g_recs.size(), lost, found, claimed};
    COLORREF colors[] = {C_BLUE, C_ORANGE, C_PURPLE, C_GREEN};
    int gap = 12, cardW = (MW - gap * 3) / 4;
    for (int i = 0; i < 4; i++) {
        int x = MX + i * (cardW + gap);
        roundBox(hdc, x, y, cardW, 92, C_CARD, C_BORDER, 10);
        fillRect(hdc, x + 16, y + 16, 3, 16, colors[i]);
        drawText(hdc, labels[i], x + 28, y + 12, cardW - 44, 24, f.sm, C_SUB);
        drawText(hdc, numW(nums[i]), x + 16, y + 42, cardW - 32, 38, f.num, C_TEXT);
    }
}

static void drawQueryPanel(HDC hdc, const Fonts &f, int y) {
    roundBox(hdc, MX, y, MW, 158, C_CARD, C_BORDER, 10);
    drawText(hdc, toW("查询中心"), MX + 18, y + 12, 200, 26, f.h2, C_TEXT);
    roundBox(hdc, MX + MW - 110, y + 10, 92, 30, C_BLUE, C_BLUE, 7);
    drawText(hdc, toW("查询"), MX + MW - 110, y + 10, 92, 30, f.sm, C_CARD, DT_CENTER);

    const wstring tabs[] = {toW("名称精确"), toW("关键词模糊"), toW("不设搜索词")};
    for (int i = 0; i < 3; i++) {
        int x = MX + 18 + i * 108;
        if (g_mode == i) {
            roundBox(hdc, x, y + 48, 100, 30, C_BLUEBG, C_BLUE, 7);
            drawText(hdc, tabs[i], x, y + 48, 100, 30, f.sm, C_BLUE, DT_CENTER);
        } else {
            roundBox(hdc, x, y + 48, 100, 30, C_MUTED, C_MUTED, 7);
            drawText(hdc, tabs[i], x, y + 48, 100, 30, f.sm, C_SUB, DT_CENTER);
        }
    }

    int iy = y + 92, ih = 38;
    int x1 = MX + 18, w1 = 280;
    int x2 = x1 + w1 + 10, w2 = 220;
    int x3 = x2 + w2 + 10, w3 = 170;
    int x4 = x3 + w3 + 10, w4 = (MX + MW - 18) - x4;
    roundBox(hdc, x1, iy, w1, ih, C_CARD, g_focus == 1 ? C_BLUE : C_BORDER, 7);
    bool kwPh = g_keyword.empty() && g_focus != 1;
    drawText(hdc, kwPh ? toW("名称或特征关键词") : g_keyword,
             x1 + 12, iy, w1 - 20, ih, f.body, kwPh ? C_SUB : C_TEXT);
    roundBox(hdc, x2, iy, w2, ih, C_CARD, g_focus == 2 ? C_BLUE : C_BORDER, 7);
    bool plPh = g_place.empty() && g_focus != 2;
    drawText(hdc, plPh ? toW("地点关键词（选填）") : g_place,
             x2 + 12, iy, w2 - 20, ih, f.body, plPh ? C_SUB : C_TEXT);
    drawText(hdc, toW("类型筛选"), x3 + 12, y + 48, w3 - 24, 30, f.sm, C_SUB);
    drawText(hdc, toW("状态筛选"), x4 + 12, y + 48, w4 - 24, 30, f.sm, C_SUB);
    drawDropdownBox(hdc, f, x3, iy, w3, ih, toW(g_typeFilter), g_dropdown == 3);
    drawDropdownBox(hdc, f, x4, iy, w4, ih, toW(g_statusFilter), g_dropdown == 4);
}

static void drawRecordList(HDC hdc, const Fonts &f, int y, int h, const wstring &action) {
    vector<const Rec*> view = getViewRecords();
    int maxVisible = max(1, (h - 83) / ROW_H);
    int maxScroll = max(0, (int)view.size() - maxVisible);
    if (g_scroll > maxScroll) g_scroll = maxScroll;

    roundBox(hdc, MX, y, MW, h, C_CARD, C_BORDER, 10);
    fillRect(hdc, MX + 1, y + 1, MW - 2, 38, C_MUTED);
    drawText(hdc, toW("全部记录"), MX + 18, y + 2, 180, 36, f.body, C_TEXT);
    drawText(hdc, toW("共 ") + numW((int)view.size()) + toW(" 条"),
             MX + 88, y + 2, 100, 36, f.sm, C_SUB);
    int sortX = MX + MW - 200, sortW = 182;
    drawText(hdc, toW("按日期排序"), sortX, y + 2, sortW - 46, 36, f.sm, C_SUB, DT_RIGHT);
    COLORREF cUp = (g_sortState == 2) ? C_BLUE : C_DIM;
    COLORREF cDn = (g_sortState == 1) ? C_BLUE : C_DIM;
    drawText(hdc, L"\u2191", sortX + sortW - 38, y + 2, 18, 36, f.sm, cUp, DT_CENTER);
    drawText(hdc, L"\u2193", sortX + sortW - 20, y + 2, 18, 36, f.sm, cDn, DT_CENTER);

    int hy = y + 39;
    drawText(hdc, toW("物品信息"), MX + 18, hy, 350, 32, f.sm, C_SUB);
    drawText(hdc, toW("类型"), MX + 400, hy, 80, 32, f.sm, C_SUB);
    drawText(hdc, toW("地点"), MX + 500, hy, 110, 32, f.sm, C_SUB);
    drawText(hdc, toW("日期"), MX + 620, hy, 100, 32, f.sm, C_SUB);
    drawText(hdc, toW("状态"), MX + 730, hy, 100, 32, f.sm, C_SUB);
    drawText(hdc, toW("操作"), MX + 850, hy, 70, 32, f.sm, C_SUB);

    int start = y + 71;
    if (view.empty()) {
        drawText(hdc, toW("暂无符合条件的记录"), MX + 18, start + 60, MW - 36, 32,
                 f.body, C_SUB, DT_CENTER);
    }
    for (int i = 0; i < maxVisible && g_scroll + i < (int)view.size(); i++) {
        const Rec *r = view[g_scroll + i];
        int ry = start + i * ROW_H;
        if (i > 0) fillRect(hdc, MX + 18, ry, MW - 36, 1, C_BORDER);
        drawText(hdc, toW(r->name), MX + 18, ry + 4, 360, 22, f.body, C_TEXT);
        drawText(hdc, numW(r->id) + toW(" · ") + toW(r->feature),
                 MX + 18, ry + 25, 360, 18, f.sm, C_SUB);
        if (r->type == "失物") drawBadge(hdc, MX + 400, ry + 12, toW("失物"), C_BLUE, C_BLUEBG, f.sm);
        else drawBadge(hdc, MX + 400, ry + 12, toW("招领"), C_PURPLE, C_PURPLEBG, f.sm);
        drawText(hdc, toW(r->place), MX + 500, ry + 12, 110, 24, f.body, C_TEXT);
        drawText(hdc, toW(r->date), MX + 620, ry + 12, 100, 24, f.sm, C_SUB);
        if (r->status == "已认领") drawBadge(hdc, MX + 730, ry + 12, toW("已认领"), C_GREEN, C_GREENBG, f.sm);
        else drawBadge(hdc, MX + 730, ry + 12, toW("未认领"), C_ORANGE, C_ORANGEBG, f.sm);
        drawText(hdc, action, MX + 850, ry + 12, 60, 24, f.sm, C_BLUE);
    }

    // 记录超过一页时显示滚动条
    if ((int)view.size() > maxVisible) {
        int trackX = MX + MW - 12, trackW = 6;
        int trackY = start + 4;
        int trackH = (y + h - 10) - trackY;
        if (trackH > 20) {
            fillRect(hdc, trackX, trackY, trackW, trackH, C_MUTED);
            int thumbH = max(30, trackH * maxVisible / (int)view.size());
            if (thumbH > trackH) thumbH = trackH;
            int thumbY = trackY;
            if (maxScroll > 0) thumbY += (trackH - thumbH) * g_scroll / maxScroll;
            fillRect(hdc, trackX, thumbY, trackW, thumbH, C_DIM);
        }
    }
}

static void drawPublishView(HDC hdc, const Fonts &f) {
    roundBox(hdc, MX, 110, MW, 660, C_CARD, C_BORDER, 10);
    drawText(hdc, toW("发布登记"), MX + 24, 126, 300, 28, f.h2, C_TEXT);
    drawText(hdc, toW("编号自动分配，字段间用空格保存，特征内使用英文逗号。"),
             MX + 24, 156, 600, 20, f.sm, C_SUB);

    const wstring labels[] = {
        toW("类型"), toW("物品名称"), toW("物品特征"), toW("联系人"),
        toW("发布日期"), toW("发生地点"), toW("状态"), toW("编号")
    };
    const wstring places[] = {
        L"", toW("例如：蓝牙耳机"), toW("例如：黑色,入耳式"),
        toW("请输入联系人"), toW("例如：2026-12-30"), toW("例如：图书馆"),
        L"", L""
    };
    int xs[2] = {MX + 24, MX + 494};
    int ys[4] = {202, 284, 366, 448};
    for (int i = 0; i < 8; i++) {
        int col = i % 2, row = i / 2;
        int x = xs[col], y = ys[row];
        drawText(hdc, labels[i], x, y, 400, 20, f.sm, C_SUB);
        int bx = x, by = y + 26, bw = 412, bh = 42;
        if (i == 0) {
            drawDropdownBox(hdc, f, bx, by, bw, bh, g_pubType, g_dropdown == 1);
        } else if (i == 6) {
            roundBox(hdc, bx, by, bw, bh, C_MUTED, C_BORDER, 7);
            drawText(hdc, toW("未认领"), bx + 12, by, bw - 24, bh, f.body, C_SUB);
        } else if (i == 7) {
            roundBox(hdc, bx, by, bw, bh, C_MUTED, C_BORDER, 7);
            drawText(hdc, toW("自动分配"), bx + 12, by, bw - 24, bh, f.body, C_SUB);
        } else {
            bool active = (g_fieldFocus == i);
            roundBox(hdc, bx, by, bw, bh, active ? C_BLUEBG : C_CARD,
                     active ? C_BLUE : C_BORDER, 7);
            bool ph = g_fields[i].empty() && !active;
            drawText(hdc, ph ? places[i] : g_fields[i], bx + 12, by, bw - 24, bh,
                     f.body, ph ? C_SUB : C_TEXT);
        }
    }
    if (g_dropdown == 1) {
        const wstring opts[] = {toW("失物"), toW("招领")};
        drawDropdownList(hdc, f, xs[0], ys[0] + 26 + 42 + 2, 412, 44, g_pubType, opts, 2);
    }
    roundBox(hdc, MX + 24, 548, MW - 48, 1, C_BORDER, C_BORDER, 0);
    drawText(hdc, toW("提交后将调用 task.exe 发布并自动保存到 data.txt。"),
             MX + 24, 566, 600, 22, f.sm, C_SUB);
    roundBox(hdc, MX + MW - 174, 686, 150, 42, C_BLUE, C_BLUE, 8);
    drawText(hdc, toW("提交发布"), MX + MW - 174, 686, 150, 42, f.body, C_CARD, DT_CENTER);
}

static void drawClaimView(HDC hdc, const Fonts &f) {
    roundBox(hdc, MX, 110, MW, 80, C_CARD, C_BORDER, 10);
    int pending = 0, claimed = 0;
    for (size_t i = 0; i < g_recs.size(); i++) {
        if (g_recs[i].status == "未认领") pending++;
        if (g_recs[i].status == "已认领") claimed++;
    }
    drawText(hdc, toW("待认领 ") + numW(pending) + toW(" 条"),
             MX + 22, 124, 240, 52, f.h2, C_ORANGE);
    drawText(hdc, toW("已认领 ") + numW(claimed) + toW(" 条"),
             MX + 260, 124, 240, 52, f.h2, C_GREEN);
    drawText(hdc, toW("点击「认领」将直接更新状态并保存"),
             MX + MW - 360, 124, 338, 52, f.sm, C_SUB, DT_RIGHT);
    drawRecordList(hdc, f, 206, 564, toW("认领"));
}

static void drawBar(HDC hdc, const Fonts &f, int x, int y, int w,
                    const wstring &label, int value, int maxVal, COLORREF color) {
    drawText(hdc, label, x, y, 92, 24, f.body, C_TEXT);
    int barMax = w - 150;
    int bw = maxVal > 0 ? (int)(barMax * value / maxVal) : 0;
    roundBox(hdc, x + 100, y + 5, barMax, 14, C_MUTED, C_MUTED, 7);
    if (bw > 0) roundBox(hdc, x + 100, y + 5, bw, 14, color, color, 7);
    drawText(hdc, numW(value), x + w - 48, y, 48, 24, f.body, C_TEXT, DT_RIGHT);
}

static void drawStatsView(HDC hdc, const Fonts &f) {
    drawStatCards(hdc, f, 106);
    int lost = 0, found = 0, claimed = 0, pending = 0;
    map<string, int> places;
    for (size_t i = 0; i < g_recs.size(); i++) {
        const Rec &r = g_recs[i];
        if (r.type == "失物") lost++;
        if (r.type == "招领") found++;
        if (r.status == "已认领") claimed++;
        if (r.status == "未认领") pending++;
        places[r.place]++;
    }
    roundBox(hdc, MX, 214, MW, 556, C_CARD, C_BORDER, 10);
    drawText(hdc, toW("数据分布"), MX + 22, 232, 240, 28, f.h2, C_TEXT);
    drawText(hdc, toW("实时统计自 data.txt"), MX + MW - 220, 232, 198, 28, f.sm, C_SUB, DT_RIGHT);
    fillRect(hdc, MX + 22, 274, MW - 44, 1, C_BORDER);

    int leftX = MX + 26, leftW = 420;
    drawText(hdc, toW("类型与状态"), leftX, 296, leftW, 26, f.body, C_TEXT);
    int maxType = max(max(lost, found), max(claimed, pending));
    drawBar(hdc, f, leftX, 342, leftW, toW("失物登记"), lost, maxType, C_ORANGE);
    drawBar(hdc, f, leftX, 390, leftW, toW("招领登记"), found, maxType, C_PURPLE);
    drawBar(hdc, f, leftX, 438, leftW, toW("未认领"), pending, maxType, C_BLUE);
    drawBar(hdc, f, leftX, 486, leftW, toW("已认领"), claimed, maxType, C_GREEN);

    fillRect(hdc, MX + 468, 296, 1, 420, C_BORDER);
    int rightX = MX + 494, rightW = 410;
    drawText(hdc, toW("地点分布"), rightX, 296, rightW, 26, f.body, C_TEXT);
    int maxPlace = 1;
    for (map<string, int>::iterator it = places.begin(); it != places.end(); ++it) {
        if (it->second > maxPlace) maxPlace = it->second;
    }
    int py = 342, shown = 0;
    for (map<string, int>::iterator it = places.begin();
         it != places.end() && shown < 7; ++it, ++shown) {
        drawBar(hdc, f, rightX, py, rightW, toW(it->first),
                it->second, maxPlace, C_BLUE);
        py += 48;
    }
}

static void drawModal(HDC hdc, const Fonts &f) {
    if (g_modal == 0) return;
    fillRect(hdc, 0, 0, CW, CH, RGB(235, 239, 246));
    if (g_modal == 1) {
        const Rec *r = findRecById(g_detailId);
        if (!r) { g_modal = 0; return; }
        roundBox(hdc, 300, 140, 600, 480, C_CARD, C_BORDER, 12);
        drawText(hdc, toW("记录详情") + toW(" · 编号 ") + numW(r->id),
                 330, 162, 500, 30, f.h2, C_TEXT);
        fillRect(hdc, 330, 202, 540, 1, C_BORDER);
        const wstring keys[] = {toW("类型"), toW("物品名称"), toW("物品特征"),
                                toW("联系人"), toW("发布日期"), toW("状态"), toW("地点")};
        const string vals[] = {r->type, r->name, r->feature,
                               r->contact, r->date, r->status, r->place};
        for (int i = 0; i < 7; i++) {
            int y = 220 + i * 42;
            drawText(hdc, keys[i], 330, y, 110, 32, f.sm, C_SUB);
            drawText(hdc, toW(vals[i]), 450, y, 420, 32, f.body, C_TEXT);
            fillRect(hdc, 330, y + 36, 540, 1, C_BORDER);
        }
        int bx[4] = {325, 445, 565, 685};
        const wstring btns[] = {toW("修改"), toW("认领"), toW("删除"), toW("关闭")};
        bool claimed = (r->status == "已认领");
        for (int i = 0; i < 4; i++) {
            COLORREF bg = (i == 2) ? C_RED : ((i == 3) ? C_MUTED : C_BLUE);
            COLORREF fg = (i == 3) ? C_TEXT : C_CARD;
            wstring label = btns[i];
            if (i == 1 && claimed) { bg = C_MUTED; fg = C_SUB; label = toW("已认领"); }
            roundBox(hdc, bx[i], 560, 110, 38, bg, bg, 8);
            drawText(hdc, label, bx[i], 560, 110, 38, f.sm, fg, DT_CENTER);
        }
    } else if (g_modal == 2) {
        roundBox(hdc, 300, 140, 600, 460, C_CARD, C_BORDER, 12);
        drawText(hdc, toW("修改记录 · 编号 ") + numW(g_detailId),
                 330, 162, 500, 30, f.h2, C_TEXT);
        fillRect(hdc, 330, 202, 540, 1, C_BORDER);
        const wstring labels[] = {toW("类型"), toW("物品名称"), toW("物品特征"),
                                  toW("联系人"), toW("发布日期（YYYY-MM-DD）"), toW("地点")};
        for (int i = 0; i < 6; i++) {
            int y = 222 + i * 48;
            drawText(hdc, labels[i], 330, y, 190, 20, f.sm, C_SUB);
            if (i == 0) {
                drawDropdownBox(hdc, f, 330, y + 22, 540, 34, g_editType, g_dropdown == 2);
            } else {
                bool active = (g_editFocus == i);
                roundBox(hdc, 330, y + 22, 540, 34, active ? C_BLUEBG : C_CARD,
                         active ? C_BLUE : C_BORDER, 7);
                bool ph = g_editFields[i].empty() && !active;
                wstring shown = ph ? g_editHints[i] : g_editFields[i];
                drawText(hdc, shown, 342, y + 22, 516, 34, f.body,
                         ph ? C_SUB : C_TEXT);
            }
        }
        if (g_dropdown == 2) {
            const wstring opts[] = {toW("失物"), toW("招领")};
            drawDropdownList(hdc, f, 330, 222 + 22 + 34 + 2, 540, 38, g_editType, opts, 2);
        }
        roundBox(hdc, 640, 530, 120, 38, C_BLUE, C_BLUE, 8);
        drawText(hdc, toW("保存修改"), 640, 530, 120, 38, f.sm, C_CARD, DT_CENTER);
        roundBox(hdc, 780, 530, 90, 38, C_MUTED, C_BORDER, 8);
        drawText(hdc, toW("取消"), 780, 530, 90, 38, f.sm, C_TEXT, DT_CENTER);
    } else if (g_modal == 3) {
        roundBox(hdc, 380, 280, 440, 200, C_CARD, C_BORDER, 12);
        drawText(hdc, toW("确认删除"), 410, 302, 380, 30, f.h2, C_TEXT);
        drawText(hdc, toW("确定要删除编号 ") + numW(g_detailId) + toW(" 的记录吗？"),
                 410, 352, 380, 28, f.body, C_SUB);
        roundBox(hdc, 450, 410, 120, 38, C_RED, C_RED, 8);
        drawText(hdc, toW("确认删除"), 450, 410, 120, 38, f.sm, C_CARD, DT_CENTER);
        roundBox(hdc, 590, 410, 120, 38, C_MUTED, C_BORDER, 8);
        drawText(hdc, toW("取消"), 590, 410, 120, 38, f.sm, C_TEXT, DT_CENTER);
    } else if (g_modal == 4) {
        roundBox(hdc, 380, 280, 440, 200, C_CARD, C_BORDER, 12);
        drawText(hdc, toW("确认认领"), 410, 302, 380, 30, f.h2, C_TEXT);
        drawText(hdc, toW("确定将编号 ") + numW(g_claimId) + toW(" 的记录标记为已认领吗？"),
                 410, 352, 380, 28, f.body, C_SUB);
        roundBox(hdc, 450, 410, 120, 38, C_GREEN, C_GREEN, 8);
        drawText(hdc, toW("确认认领"), 450, 410, 120, 38, f.sm, C_CARD, DT_CENTER);
        roundBox(hdc, 590, 410, 120, 38, C_MUTED, C_BORDER, 8);
        drawText(hdc, toW("取消"), 590, 410, 120, 38, f.sm, C_TEXT, DT_CENTER);
    }
}

static void drawToast(HDC hdc, const Fonts &f) {
    if (g_hint.empty()) return;
    roundBox(hdc, MX + MW - 420, CH - 54, 400, 36, C_BLUEBG, C_BLUE, 8);
    drawText(hdc, g_hint, MX + MW - 420, CH - 54, 400, 36,
             f.sm, C_BLUE, DT_CENTER);
}

static void drawUI(HWND hwnd, HDC hdc) {
    Fonts f;
    f.create();
    drawShell(hdc, f);
    if (g_nav == 0) {
        drawStatCards(hdc, f, 106);
        drawQueryPanel(hdc, f, 214);
        drawRecordList(hdc, f, 388, 382, toW("查看"));
    } else if (g_nav == 1) {
        drawPublishView(hdc, f);
    } else if (g_nav == 2) {
        drawQueryPanel(hdc, f, 110);
        drawRecordList(hdc, f, 284, 486, toW("查看"));
    } else if (g_nav == 3) {
        drawClaimView(hdc, f);
    } else {
        drawStatsView(hdc, f);
    }
    if ((g_dropdown == 3 || g_dropdown == 4) && (g_nav == 0 || g_nav == 2)) {
        int qy = (g_nav == 0) ? 214 : 110;
        int iy = qy + 92, ih = 38;
        int x1 = MX + 18, w1 = 280;
        int x2 = x1 + w1 + 10, w2 = 220;
        int x3 = x2 + w2 + 10, w3 = 170;
        int x4 = x3 + w3 + 10, w4 = (MX + MW - 18) - x4;
        bool isType = (g_dropdown == 3);
        int dx = isType ? x3 : x4;
        int dw = isType ? w3 : w4;
        const wstring topts[] = {toW("全部"), toW("失物"), toW("招领")};
        const wstring sopts[] = {toW("全部"), toW("未认领"), toW("已认领")};
        drawDropdownList(hdc, f, dx, iy + ih + 2, dw, 34,
                         isType ? toW(g_typeFilter) : toW(g_statusFilter),
                         isType ? topts : sopts, 3);
    }
    drawModal(hdc, f);
    drawToast(hdc, f);
    syncCaret(hwnd, hdc, f.body, false);
    f.release();
}

static bool inRect(int x, int y, int rx, int ry, int rw, int rh) {
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        drawUI(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_SETFOCUS) {
        HDC hdc = GetDC(hwnd);
        syncCaret(hwnd, hdc, NULL, true);
        ReleaseDC(hwnd, hdc);
        return 0;
    }
    if (msg == WM_KILLFOCUS) {
        DestroyCaret();
        g_caretCreated = false;
        return 0;
    }
    if (msg == WM_TIMER && wParam == 1) {
        KillTimer(hwnd, 1);
        g_hint = L"";
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) {
        int x = LOWORD(lParam), y = HIWORD(lParam);

        if (g_dropdown == 1) {
            int lx = MX + 24, ly = 202 + 26 + 42 + 2;
            if (inRect(x, y, lx, ly, 412, 88)) {
                g_pubType = (y < ly + 44) ? toW("失物") : toW("招领");
            }
            g_dropdown = 0;
            HDC hdc = GetDC(hwnd);
            syncCaret(hwnd, hdc, NULL, true);
            ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_dropdown == 2) {
            int lx = 330, ly = 222 + 22 + 34 + 2;
            if (inRect(x, y, lx, ly, 540, 76)) {
                g_editType = (y < ly + 38) ? toW("失物") : toW("招领");
            }
            g_dropdown = 0;
            HDC hdc = GetDC(hwnd);
            syncCaret(hwnd, hdc, NULL, true);
            ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_dropdown == 3 || g_dropdown == 4) {
            int qy = (g_nav == 0) ? 214 : 110;
            int iy = qy + 92, ih = 38;
            int x1 = MX + 18, w1 = 280;
            int x2 = x1 + w1 + 10, w2 = 220;
            int x3 = x2 + w2 + 10, w3 = 170;
            int x4 = x3 + w3 + 10, w4 = (MX + MW - 18) - x4;
            bool isType = (g_dropdown == 3);
            int dx = isType ? x3 : x4;
            int dw = isType ? w3 : w4;
            int ly = iy + ih + 2;
            if (inRect(x, y, dx, ly, dw, 34 * 3)) {
                int idx = (y - ly) / 34;
                const string tops[] = {"全部", "失物", "招领"};
                const string sops[] = {"全部", "未认领", "已认领"};
                if (idx >= 0 && idx < 3) {
                    if (isType) g_typeFilter = tops[idx];
                    else g_statusFilter = sops[idx];
                }
            }
            g_dropdown = 0;
            HDC hdc = GetDC(hwnd);
            syncCaret(hwnd, hdc, NULL, true);
            ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_modal == 1) {
            int bx[4] = {325, 445, 565, 685};
            if (inRect(x, y, bx[0], 560, 110, 38)) {
                const Rec *r = findRecById(g_detailId);
                if (r) {
                    g_editHints[0] = toW(r->type);
                    g_editHints[1] = toW(r->name);
                    g_editHints[2] = toW(r->feature);
                    g_editHints[3] = toW(r->contact);
                    g_editHints[4] = toW(r->date);
                    g_editHints[5] = toW(r->place);
                    for (int j = 0; j < 6; j++) g_editFields[j] = L"";
                    g_editType = toW(r->type);
                    g_editFocus = -1;
                    g_dropdown = 0;
                    g_modal = 2;
                }
            } else if (inRect(x, y, bx[1], 560, 110, 38)) {
                const Rec *r = findRecById(g_detailId);
                if (r && r->status != "已认领") {
                    g_claimId = g_detailId;
                    g_modal = 4;
                }
            } else if (inRect(x, y, bx[2], 560, 110, 38)) {
                g_modal = 3;
            } else if (inRect(x, y, bx[3], 560, 110, 38)) {
                g_modal = 0;
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_modal == 2) {
            g_editFocus = -1;
            for (int i = 0; i < 6; i++) {
                int yy = 222 + i * 48 + 22;
                if (inRect(x, y, 330, yy, 540, 34)) {
                    if (i == 0) g_dropdown = (g_dropdown == 2) ? 0 : 2;
                    else { g_editFocus = i; g_dropdown = 0; }
                    break;
                }
            }
            if (inRect(x, y, 640, 530, 120, 38)) execUpdate(hwnd);
            else if (inRect(x, y, 780, 530, 90, 38)) { g_modal = 0; g_dropdown = 0; }
            HDC hdc = GetDC(hwnd);
            syncCaret(hwnd, hdc, NULL, true);
            ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_modal == 3) {
            if (inRect(x, y, 450, 410, 120, 38)) execDelete(hwnd, g_detailId);
            else if (inRect(x, y, 590, 410, 120, 38)) g_modal = 0;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_modal == 4) {
            if (inRect(x, y, 450, 410, 120, 38)) execClaim(hwnd, g_claimId);
            else if (inRect(x, y, 590, 410, 120, 38)) g_modal = 0;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }

        // 滚动条：按住滑块拖动 / 点击轨道跳转
        if (g_dropdown == 0 && g_modal == 0
            && x >= MX + MW - 16 && x <= MX + MW) {
            ScrollMetrics sm;
            if (getScrollMetrics(sm) && y >= sm.trackY && y < sm.trackY + sm.trackH) {
                if (y >= sm.thumbY && y < sm.thumbY + sm.thumbH) {
                    g_dragGrab = y - sm.thumbY;
                } else {
                    int ny = y - sm.thumbH / 2;
                    int minY = sm.trackY, maxY = sm.trackY + sm.trackH - sm.thumbH;
                    if (ny < minY) ny = minY;
                    if (ny > maxY) ny = maxY;
                    int span = sm.trackH - sm.thumbH;
                    g_scroll = (span > 0) ? (ny - sm.trackY) * sm.maxScroll / span : 0;
                    g_dragGrab = sm.thumbH / 2;
                }
                g_dragScroll = true;
                SetCapture(hwnd);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
        }

        if (x < SIDEBAR && y >= 126 && y < 126 + 5 * 52) {
            g_nav = (y - 126) / 52;
            g_scroll = 0; g_focus = 0; g_fieldFocus = -1; g_dropdown = 0;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (inRect(x, y, MX + MW - 140, 36, 140, 38)) {
            g_nav = (g_nav == 0) ? 1 : 0;
            g_scroll = 0; g_fieldFocus = -1; g_dropdown = 0;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_nav == 0 || g_nav == 2) {
            int qy = (g_nav == 0) ? 214 : 110;
            if (inRect(x, y, MX + MW - 110, qy + 10, 92, 30)) {
                execQuery(hwnd);
                return 0;
            }
            if (y >= qy + 48 && y < qy + 78 && x >= MX + 18 && x < MX + 18 + 3 * 108) {
                int idx = (x - MX - 18) / 108;
                if (idx < 3) { g_mode = idx; g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE); }
                return 0;
            }
            int x1 = MX + 18, x2 = x1 + 290, x3 = x2 + 230, x4 = x3 + 180;
            if (y >= qy + 92 && y < qy + 130) {
                if (inRect(x, y, x1, qy + 92, 280, 38)) { g_focus = 1; g_dropdown = 0; }
                else if (inRect(x, y, x2, qy + 92, 220, 38)) { g_focus = 2; g_dropdown = 0; }
                else if (inRect(x, y, x3, qy + 92, 170, 38)) {
                    g_dropdown = (g_dropdown == 3) ? 0 : 3;
                    g_focus = 0;
                } else if (inRect(x, y, x4, qy + 92, 194, 38)) {
                    g_dropdown = (g_dropdown == 4) ? 0 : 4;
                    g_focus = 0;
                } else { g_focus = 0; g_dropdown = 0; }
                HDC hdc = GetDC(hwnd);
                syncCaret(hwnd, hdc, NULL, true);
                ReleaseDC(hwnd, hdc);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            int ly = (g_nav == 0) ? 388 : 284;
            if (inRect(x, y, MX + MW - 200, ly + 2, 182, 36)) {
                bool toDesc = (g_sortState == 1);
                execSort(hwnd, toDesc);
                return 0;
            }
            int lh = (g_nav == 0) ? 382 : 486;
            int maxVisible = max(1, (lh - 83) / ROW_H);
            vector<const Rec*> view = getViewRecords();
            if (y >= ly + 71 && y < ly + 71 + maxVisible * ROW_H
                && x >= MX + 850 && x < MX + 910) {
                int idx = (y - (ly + 71)) / ROW_H + g_scroll;
                if (idx >= 0 && idx < (int)view.size()) {
                    g_detailId = view[idx]->id;
                    g_modal = 1;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                return 0;
            }
        }
        if (g_nav == 1) {
            int xs[2] = {MX + 24, MX + 494};
            int ys[4] = {202, 284, 366, 448};
            g_fieldFocus = -1;
            for (int i = 0; i < 8; i++) {
                int col = i % 2, row = i / 2;
                if (inRect(x, y, xs[col], ys[row] + 26, 412, 42)) {
                    if (i == 0) g_dropdown = (g_dropdown == 1) ? 0 : 1;
                    else if (i >= 1 && i <= 5) { g_fieldFocus = i; g_dropdown = 0; }
                    else g_dropdown = 0;
                    break;
                }
            }
            if (inRect(x, y, MX + MW - 174, 686, 150, 42)) {
                execPublish(hwnd);
                return 0;
            }
            HDC hdc = GetDC(hwnd);
            syncCaret(hwnd, hdc, NULL, true);
            ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_nav == 3) {
            if (inRect(x, y, MX + MW - 200, 206 + 2, 182, 36)) {
                bool toDesc = (g_sortState == 1);
                execSort(hwnd, toDesc);
                return 0;
            }
            int maxVisible = max(1, (564 - 83) / ROW_H);
            vector<const Rec*> view = getViewRecords();
            if (y >= 206 + 71 && y < 206 + 71 + maxVisible * ROW_H
                && x >= MX + 850 && x < MX + 910) {
                int idx = (y - (206 + 71)) / ROW_H + g_scroll;
                if (idx >= 0 && idx < (int)view.size()) {
                    g_claimId = view[idx]->id;
                    g_modal = 4;
                }
                return 0;
            }
        }
        return 0;
    }
    if (msg == WM_CHAR) {
        if (wParam == 8) {
            if (g_dropdown == 0 && g_modal == 2 && g_editFocus >= 1 && g_editFocus <= 5
                && !g_editFields[g_editFocus].empty()) {
                g_editFields[g_editFocus].erase(g_editFields[g_editFocus].size() - 1);
                HDC hdc = GetDC(hwnd); syncCaret(hwnd, hdc, NULL, false); ReleaseDC(hwnd, hdc);
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2) && g_focus == 1 && !g_keyword.empty()) {
                g_keyword.erase(g_keyword.size() - 1); g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2) && g_focus == 2 && !g_place.empty()) {
                g_place.erase(g_place.size() - 1); g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_dropdown == 0 && g_modal == 0 && g_nav == 1
                       && g_fieldFocus >= 1 && g_fieldFocus <= 5 && !g_fields[g_fieldFocus].empty()) {
                g_fields[g_fieldFocus].erase(g_fields[g_fieldFocus].size() - 1);
                HDC hdc = GetDC(hwnd); syncCaret(hwnd, hdc, NULL, false); ReleaseDC(hwnd, hdc);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        if (g_dropdown == 0 && g_modal == 2 && g_editFocus >= 1 && g_editFocus <= 5 && wParam >= 32) {
            g_editFields[g_editFocus] += (wchar_t)wParam;
            HDC hdc = GetDC(hwnd); syncCaret(hwnd, hdc, NULL, false); ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2) && wParam >= 32) {
            if (g_focus == 1) { g_keyword += (wchar_t)wParam; g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE); }
            else if (g_focus == 2) { g_place += (wchar_t)wParam; g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE); }
        } else if (g_dropdown == 0 && g_modal == 0 && g_nav == 1
                   && g_fieldFocus >= 1 && g_fieldFocus <= 5 && wParam >= 32) {
            g_fields[g_fieldFocus] += (wchar_t)wParam;
            HDC hdc = GetDC(hwnd); syncCaret(hwnd, hdc, NULL, false); ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    if (msg == WM_KEYDOWN && wParam == VK_BACK) {
        if (g_dropdown == 0 && g_modal == 2 && g_editFocus >= 1 && g_editFocus <= 5
            && !g_editFields[g_editFocus].empty()) {
            g_editFields[g_editFocus].erase(g_editFields[g_editFocus].size() - 1);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2) && g_focus == 1 && !g_keyword.empty()) {
            g_keyword.erase(g_keyword.size() - 1); g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2) && g_focus == 2 && !g_place.empty()) {
            g_place.erase(g_place.size() - 1); g_scroll = 0; InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_dropdown == 0 && g_modal == 0 && g_nav == 1
                   && g_fieldFocus >= 1 && g_fieldFocus <= 5 && !g_fields[g_fieldFocus].empty()) {
            g_fields[g_fieldFocus].erase(g_fields[g_fieldFocus].size() - 1);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
        // 查询输入框内回车直接执行查询
        if (g_dropdown == 0 && g_modal == 0 && (g_nav == 0 || g_nav == 2)
            && (g_focus == 1 || g_focus == 2)) {
            execQuery(hwnd);
        }
        return 0;
    }
    if (msg == WM_KEYDOWN && wParam == VK_ESCAPE) {
        // Esc：优先收起下拉，其次关闭弹窗，最后清除输入焦点
        bool changed = false;
        if (g_dropdown != 0) {
            g_dropdown = 0;
            changed = true;
        } else if (g_modal != 0) {
            g_modal = 0;
            g_editFocus = -1;
            g_fieldFocus = -1;
            changed = true;
        } else if (g_focus != 0 || g_fieldFocus != -1) {
            g_focus = 0;
            g_fieldFocus = -1;
            changed = true;
        }
        if (changed) {
            HDC hdc = GetDC(hwnd);
            syncCaret(hwnd, hdc, NULL, true);
            ReleaseDC(hwnd, hdc);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    if (msg == WM_KEYDOWN && wParam == VK_TAB) {
        // Tab / Shift+Tab：在发布页与修改弹窗的可输入格之间切换
        bool navTab = (g_modal == 0 && g_nav == 1);
        bool editTab = (g_modal == 2);
        if (navTab || editTab) {
            bool back = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            int step = back ? -1 : 1;
            bool moved = false;
            if (navTab) {
                if (g_dropdown == 1) { g_dropdown = 0; g_fieldFocus = 1; moved = true; }
                else if (g_dropdown == 0) {
                    if (g_fieldFocus < 1 || g_fieldFocus > 5) g_fieldFocus = back ? 5 : 1;
                    else {
                        g_fieldFocus += step;
                        if (g_fieldFocus < 1) g_fieldFocus = 5;
                        if (g_fieldFocus > 5) g_fieldFocus = 1;
                    }
                    moved = true;
                }
            } else if (g_dropdown == 2) {
                g_dropdown = 0;
                g_editFocus = 1;
                moved = true;
            } else if (g_dropdown == 0) {
                if (g_editFocus < 1 || g_editFocus > 5) g_editFocus = back ? 5 : 1;
                else {
                    g_editFocus += step;
                    if (g_editFocus < 1) g_editFocus = 5;
                    if (g_editFocus > 5) g_editFocus = 1;
                }
                moved = true;
            }
            if (moved) {
                HDC hdc = GetDC(hwnd);
                syncCaret(hwnd, hdc, NULL, true);
                ReleaseDC(hwnd, hdc);
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    }
    if (msg == WM_MOUSEMOVE) {
        if (g_dragScroll) {
            ScrollMetrics sm;
            if (getScrollMetrics(sm)) {
                int y = HIWORD(lParam);
                int span = sm.trackH - sm.thumbH;
                int ny = y - g_dragGrab;
                if (ny < sm.trackY) ny = sm.trackY;
                if (ny > sm.trackY + span) ny = sm.trackY + span;
                g_scroll = (span > 0) ? (ny - sm.trackY) * sm.maxScroll / span : 0;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    if (msg == WM_LBUTTONUP) {
        if (g_dragScroll) {
            g_dragScroll = false;
            ReleaseCapture();
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    if (msg == WM_CAPTURECHANGED) {
        g_dragScroll = false;
        return 0;
    }
    if (msg == WM_MOUSEWHEEL) {
        int delta = (short)HIWORD(wParam);
        g_scroll += (delta < 0) ? 1 : -1;
        if (g_scroll < 0) g_scroll = 0;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nCmdShow) {
    (void)hPrev; (void)lpCmd;
    loadRecords();
    g_pubType = toW("失物");
    g_editType = toW("失物");
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"CampusFinderUI";
    RegisterClassExW(&wc);

    DWORD winStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = {0, 0, CW, CH};
    AdjustWindowRectEx(&rc, winStyle, FALSE, 0);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    HWND hwnd = CreateWindowW(wc.lpszClassName,
        toW("校园失物招领登记系统").c_str(),
        winStyle, x, y, w, h, NULL, NULL, hInst, NULL);
    if (!hwnd) return 1;
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
