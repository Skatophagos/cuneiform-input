/* All wording, in the three interface languages. Save this file as UTF-8.
   The English column must stay free of Chinese. */
#ifndef TP_LANG_H
#define TP_LANG_H

enum { ZHS, ZHT, ENG, NLANG };          /* also the value stored in HKCU\Software\Tupsarru\Lang */

enum {
    T_TITLE, T_APP, T_HK_LABEL, T_CHANGE, T_CANCEL, T_PRESS, T_PARA, T_HELP, T_NEED2, T_TAKEN, T_LOST, T_CHANGED,
    T_ONNOW, T_NONE, T_SEP, T_MODE_LABEL, T_VAR_LABEL,
    T_MODE0, T_MODE1, T_MODE2,
    T_VAR0, T_VAR1, T_VAR2, T_VAR3, T_VAR4,
    T_VARS0, T_VARS1, T_VARS2, T_VARS3, T_VARS4,
    T_HELP0, T_HELP1, T_HELP2,
    T_HINT0, T_HINT1, T_HINT2,
    T_UNDO, T_CLEAR, T_NOSIGN, T_FONTNOTE, T_FONTDIR, T_AUTORUN,
    T_TOAST_ON, T_TOAST_OFF, T_TIP_ON, T_TIP_OFF, T_FIRST, T_MENU_TOGGLE, T_MENU_OPEN, T_MENU_EXIT, T_STILL, T_COUNT
};

static const wchar_t *const LANG_TAB[NLANG] = { L"简体", L"繁體", L"English" };

static const wchar_t *const TR[T_COUNT][NLANG] = {
[T_TITLE]    = { L"Ṭupšarru 楔形文字输入", L"Ṭupšarru 楔形文字輸入", L"Ṭupšarru Cuneiform Input" },
[T_APP]      = { L"Ṭupšarru", L"Ṭupšarru", L"Ṭupšarru" },
[T_HK_LABEL] = { L"开关快捷键", L"開關快速鍵", L"On/off shortcut" },
[T_CHANGE]   = { L"更改", L"變更", L"Change" },
[T_CANCEL]   = { L"取消", L"取消", L"Cancel" },
[T_PRESS]    = { L"按新的组合键…", L"按新的組合鍵…", L"Press new keys…" },
[T_PARA]     = {
    L"所有程序一开始都是关的。先点到要打字的程序里，按一下快捷键就开：屏幕上出现候选小窗，打的字变成楔形文字；再按一下就关。每个程序分开记；浏览器在电脑重启后会变回关的，免得打密码时被接管。",
    L"所有程式一開始都是關的。先點到要打字的程式裡，按一下快速鍵就開：螢幕上出現候選小視窗，打的字變成楔形文字；再按一下就關。每個程式分開記；瀏覽器在電腦重新開機後會變回關的，以免打密碼時被接管。",
    L"Every program starts switched off. Click into the program you want to type in and press the shortcut: a small candidate panel appears and what you type turns into cuneiform. Press it again to switch off. Each program keeps its own setting, but browsers go back to off after a restart so that passwords are left alone." },
[T_HELP]     = {
    L"按下想用的组合键。字母和数字要跟 Ctrl、Alt、Shift 里的两个一起按，F1 到 F11 可以单独用。默认是 Ctrl+Alt+X。按 Esc 取消。",
    L"按下想用的組合鍵。字母和數字要跟 Ctrl、Alt、Shift 其中兩個一起按，F1 到 F11 可以單獨用。預設是 Ctrl+Alt+X。按 Esc 取消。",
    L"Press the keys you want. Letters and digits need two of Ctrl, Alt and Shift; F1 to F11 also work alone. The default is Ctrl+Alt+X. Press Esc to cancel." },
[T_NEED2]    = {
    L"这样会抢走别的程序的快捷键。字母和数字要跟 Ctrl、Alt、Shift 里的两个一起按，F1 到 F11 可以单独用。按 Esc 取消。",
    L"這樣會搶走別的程式的快速鍵。字母和數字要跟 Ctrl、Alt、Shift 其中兩個一起按，F1 到 F11 可以單獨用。按 Esc 取消。",
    L"That would block a shortcut other programs use. Letters and digits need two of Ctrl, Alt and Shift; F1 to F11 also work alone. Press Esc to cancel." },
[T_TAKEN]    = {
    L"%s 已经被别的程序占用了。换一个组合键，或者按 Esc 取消。",
    L"%s 已經被別的程式占用了。換一組按鍵，或按 Esc 取消。",
    L"%s is already used by another program. Press different keys, or Esc to cancel." },
[T_LOST]     = {
    L"快捷键 %s 被别的程序占用了，现在不起作用。点“更改”换一个就好。",
    L"快速鍵 %s 被別的程式占用了，目前沒有作用。按「變更」換一個就好。",
    L"Another program is using %s, so the shortcut does not work right now. Click Change to pick another one." },
[T_CHANGED]  = { L"快捷键改好了：%s", L"快速鍵改好了：%s", L"Shortcut is now %s" },
[T_ONNOW]    = { L"现在开着：", L"目前開著：", L"On now: " },
[T_NONE]     = { L"还没有", L"還沒有", L"none yet" },
[T_SEP]      = { L"、", L"、", L", " },
[T_MODE_LABEL] = { L"输入方式", L"輸入方式", L"Input" },
[T_VAR_LABEL]  = { L"文字时期", L"文字時期", L"Script" },
[T_MODE0]    = { L"读音", L"讀音", L"Reading" },
[T_MODE1]    = { L"笔画", L"筆畫", L"Strokes" },
[T_MODE2]    = { L"手写", L"手寫", L"Draw" },
[T_VAR0]     = { L"参考字形", L"參考字形", L"Reference" },
[T_VAR1]     = { L"古巴比伦", L"古巴比倫", L"Old Babylonian" },
[T_VAR2]     = { L"赫梯", L"西臺", L"Hittite" },
[T_VAR3]     = { L"新亚述", L"新亞述", L"Neo-Assyrian" },
[T_VAR4]     = { L"新巴比伦", L"新巴比倫", L"Neo-Babylonian" },
[T_VARS0]    = { L"参考", L"參考", L"Ref" },
[T_VARS1]    = { L"古巴", L"古巴", L"OB" },
[T_VARS2]    = { L"赫梯", L"西臺", L"Hit" },
[T_VARS3]    = { L"新亚", L"新亞", L"NA" },
[T_VARS4]    = { L"新巴", L"新巴", L"NB" },
[T_HELP0]    = {
    L"打转写，候选出现在小窗里：空格或回车选第一个，Shift+数字选第几个，← → 移动，↑ ↓ 翻页。数字是下标（du3 = du₃）；sz = š，s, = ṣ，t, = ṭ，h = ḫ，j = ŋ。打 - 或 . 会把当前的字送出去，接着打下一个。大写按字名找（LUGAL、KAxME）。Esc 取消。",
    L"打轉寫，候選字出現在小視窗裡：空白鍵或 Enter 選第一個，Shift+數字選第幾個，← → 移動，↑ ↓ 翻頁。數字是下標（du3 = du₃）；sz = š，s, = ṣ，t, = ṭ，h = ḫ，j = ŋ。打 - 或 . 會把目前的字送出去，接著打下一個。大寫按字名找（LUGAL、KAxME）。Esc 取消。",
    L"Type a transliteration; the candidates show in the panel. Space or Enter takes the first, Shift+digit the n-th, ← → move, ↑ ↓ turn the page. A digit is the index (du3 = du₃); sz = š, s, = ṣ, t, = ṭ, h = ḫ, j = ŋ. A hyphen or full stop enters the sign and lets you go on with the next one. Capitals search sign names (LUGAL, KAxME). Esc cancels." },
[T_HELP1]    = {
    L"数一数这个字有几个什么样的楔，按数字键：1 横，2 竖，3 撇（/），4 捺（\\），5 折（Winkelhaken），6 代表任意一个。顺序不限，比的是各种楔的个数，对的是所选时期那套字体里的写法。空格或回车选第一个，Shift+数字选第几个，Esc 取消。",
    L"數一數這個字有幾個什麼樣的楔，按數字鍵：1 橫，2 豎，3 撇（/），4 捺（\\），5 折（Winkelhaken），6 代表任意一個。順序不限，比的是各種楔的個數，對的是所選時期那套字型裡的寫法。空白鍵或 Enter 選第一個，Shift+數字選第幾個，Esc 取消。",
    L"Count the wedges and press: 1 horizontal, 2 vertical, 3 oblique /, 4 oblique \\, 5 Winkelhaken, 6 any wedge. Order does not matter: the search compares how many of each kind a sign has, in the forms of the chosen script's font. Space or Enter takes the first candidate, Shift+digit the n-th, Esc cancels." },
[T_HELP2]    = {
    L"在小窗的画板上用鼠标画：一笔一个楔，直线是楔，画一个 < 或点一下是折，顺序不限。画完点候选字，或按回车选第一个；退格撤销一笔，Esc 清空。其他时候键盘照常打字。",
    L"在小視窗的畫板上用滑鼠畫：一筆一個楔，直線是楔，畫一個 < 或點一下是折，順序不限。畫完點候選字，或按 Enter 選第一個；Backspace 復原一筆，Esc 清除。其他時候鍵盤照常打字。",
    L"Draw on the pad in the panel with the mouse, one wedge per stroke: a line for a wedge, < or a tap for a Winkelhaken, in any order. Then click a candidate, or press Enter for the first one; Backspace undoes a stroke, Esc clears the pad. Otherwise the keyboard types as usual." },
[T_HINT0]    = { L"打读音，空格选字", L"打讀音，空白鍵選字", L"Type a reading, Space picks" },
[T_HINT1]    = { L"1 横  2 竖  3 撇  4 捺  5 折  6 任意", L"1 橫  2 豎  3 撇  4 捺  5 折  6 任意", L"1 –   2 |   3 /   4 \\   5 <   6 any" },
[T_HINT2]    = { L"在画板上一笔画一个楔", L"在畫板上一筆畫一個楔", L"One stroke per wedge on the pad" },
[T_UNDO]     = { L"撤销一笔", L"復原一筆", L"Undo" },
[T_CLEAR]    = { L"清空", L"清除", L"Clear" },
[T_NOSIGN]   = { L"没有对得上的字", L"沒有對得上的字", L"No sign matches" },
[T_FONTNOTE] = {
    L"打出来的是标准的 Unicode 楔形文字。要让 Word 把它显示成某个时期的写法，得在 Word 里选那套字体（Assurbanipal、Esagil、Santakku、UllikummiA），而且这套字体要先装进 Windows：打开字体文件夹，双击字体文件，点“安装”。",
    L"打出來的是標準的 Unicode 楔形文字。要讓 Word 把它顯示成某個時期的寫法，得在 Word 裡選那套字型（Assurbanipal、Esagil、Santakku、UllikummiA），而且這套字型要先裝進 Windows：開啟字型資料夾，按兩下字型檔，再按「安裝」。",
    L"What you type is standard Unicode cuneiform. For Word to show it in a period's forms, choose that font in Word (Assurbanipal, Esagil, Santakku, UllikummiA); the font has to be installed in Windows first: open the fonts folder, double-click a font file and click Install." },
[T_FONTDIR]  = { L"打开字体文件夹", L"開啟字型資料夾", L"Open fonts folder" },
[T_AUTORUN]  = { L"开机自动启动", L"開機時自動啟動", L"Start with Windows" },
[T_TOAST_ON] = { L"%s　楔形文字：开", L"%s　楔形文字：開", L"%s: cuneiform on" },
[T_TOAST_OFF]= { L"%s　楔形文字：关", L"%s　楔形文字：關", L"%s: cuneiform off" },
[T_TIP_ON]   = { L"Ṭupšarru　%s：开", L"Ṭupšarru　%s：開", L"Ṭupšarru – %s: on" },
[T_TIP_OFF]  = { L"Ṭupšarru　%s：关", L"Ṭupšarru　%s：關", L"Ṭupšarru – %s: off" },
[T_FIRST]    = { L"先点到要打字的程序里，再按快捷键", L"先點到要打字的程式裡，再按快速鍵", L"Click into the program you want to type in first" },
[T_MENU_TOGGLE] = { L"在“%s”里打楔形文字", L"在「%s」裡打楔形文字", L"Cuneiform in %s" },
[T_MENU_OPEN]= { L"打开窗口", L"開啟視窗", L"Open window" },
[T_MENU_EXIT]= { L"退出", L"結束", L"Quit" },
[T_STILL]    = {
    L"我还在后台工作。点右下角的图标可以再打开，右键可以退出。",
    L"我還在背景執行。點右下角的圖示可以再開啟，按右鍵可以結束。",
    L"Ṭupšarru is still running. Click its icon near the clock to open it again, or right-click it to quit." },
};

/* Programs whose everyday name differs from their file name. Anything else: file name, capitalised. */
static const wchar_t *const NICE[][1 + NLANG] = {
    { L"winword.exe",  L"Word", L"Word", L"Word" },
    { L"powerpnt.exe", L"PowerPoint", L"PowerPoint", L"PowerPoint" },
    { L"onenote.exe",  L"OneNote", L"OneNote", L"OneNote" },
    { L"olk.exe",      L"Outlook", L"Outlook", L"Outlook" },
    { L"wordpad.exe",  L"写字板", L"WordPad", L"WordPad" },
    { L"notepad.exe",  L"记事本", L"記事本", L"Notepad" },
    { L"explorer.exe", L"文件资源管理器", L"檔案總管", L"File Explorer" },
    { L"applicationframehost.exe", L"应用商店程序", L"市集應用程式", L"Store app" },
    { L"soffice.bin",  L"LibreOffice", L"LibreOffice", L"LibreOffice" },
    { L"wps.exe",      L"WPS", L"WPS", L"WPS" },
    { L"msedge.exe",   L"Edge", L"Edge", L"Edge" },
    { L"weixin.exe",   L"微信", L"微信", L"WeChat" },
    { L"wechat.exe",   L"微信", L"微信", L"WeChat" },
    { L"qq.exe",       L"QQ", L"QQ", L"QQ" },
    { 0, 0, 0, 0 } };

#endif
