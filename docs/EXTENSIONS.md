# 拡張機能の対応状況

vanilla で Chrome 拡張（Manifest V3）がどこまで動くかを、拡張の作者と利用者が期待値を合わせるためにまとめる。
仕組みは [ARCHITECTURE.md](ARCHITECTURE.md)「拡張機能」にある。

## 前提

- **導入できるのは展開済みのフォルダだけ。** Chrome ウェブストアや CRX からは入れられない。登録・有効 / 無効の切り替え・ピン留めは、アドレスバー右のパズルのボタンから行う
- 拡張は、ページを表示するエンジンが用意する仕組みの上で動く。エンジンは 2 つあり、拡張 API の出どころが違う
  - Edge WebView2（Windows の既定）: API の大部分は WebView2 自身のもの。vanilla が答えるのは、アプリの木構造に関わる部分（タブ・ウィンドウ・ブックマーク・履歴）と、ボタンやサイドパネルなどアプリの画面に出るもの
  - Qt WebEngine（Windows 以外の既定。Windows でもディレクトリ単位で選べる）: エンジン自身が持つ API が少ないため、vanilla は拡張のコピーに互換レイヤー（シム）を入れて足りない API を補う（設定 `network/@ExtensionShims`）。Windows 以外の OS については、Linux でビルドとテストを通しているが、実際の拡張の動作は確認していない。macOS ではビルドもしていない
- Qt WebEngine では、次の機能に Qt WebEngine へのパッチが要る（[BUILD.md](BUILD.md)「Qt WebEngine へのパッチ」）
  - `scripting.executeScript` を使う（SingleFile での保存、uBlock Origin Lite の要素選択など）
  - ページに埋め込まれた拡張のページ（Vimium の Vomnibar など）に、日本語などを IME で入力する
  - ページから拡張のリソース（`web_accessible_resources`）を読む（Qt WebEngine 6.140.0 以前だけ。6.140.1 からはパッチなしで動く）
- private（OTR）のプロファイルでは拡張を動かさない
- 開発中に実機で使って確かめてきた拡張は Vimium、uBlock Origin Lite、Stands、SingleFile、Dark Reader。どこまで動くかは拡張のバージョンとエンジンによる

## QuickWebEngineView での制限

Qt WebEngine のビューのうち `QuickWebEngineView`（ディレクトリ名の `;qwev`）では、上の前提と下の表にある制限に加えて、次の制限がある。

- 拡張の worker が受け取る `sender.tab.id` が本物のタブ id にならない（文書ごとの番号になる）。worker からそのタブへ送る操作（`tabs.sendMessage` など）は `No tab with id` で失敗する。Vimium では、スクロールなどページの中で済む操作は動くが、リンクのヒント（`f`）は出ない。Vimium のポップアップには「Vimium is not allowed to run on this page」と出る。Vimium の `<a-p>`（タブのピン留め）は、今のタブではなく別のタブをピン留めする
- `sidePanel` は使えない。サイドパネルを開く拡張のボタンは、代わりにポップアップの窓を開く
- `offscreen`・`downloads`・`identity` は使えない（`not available in this view`）。SingleFile は保存まで進まず、DeepL はログインできない
- 休止中の worker を、ボタン・右クリックの項目・ショートカットのイベントでは起動しない。worker が休止している間は、これらのイベントはその場では届かない

## Chrome と動きが違うところ

- ピン留めしたタブはフォルダごとにその中の先頭へ並ぶ。そのため、設定「拡張機能に見せるタブ」が「すべてのタブ」（既定）などのときは、`tabs.query` の一覧で `pinned: true` のタブが先頭にまとまるとは限らない
- Qt WebEngine
  - `scripting.insertCSS` に `origin: 'USER'` を指定した CSS は、文書と、その拡張の content script が作った shadow root に適用される。ページ自身が作った shadow root の中には適用されない
  - `scripting.removeCSS` で外れるのは、入れたときと同じ `origin` を指定した CSS だけ
  - `downloads.search` は `id` を指定したときだけ答える。ほかの条件で探すと空の配列を返す
  - `declarativeNetRequest` の規則のうち、次のものは機能しない。ヘッダーを書き換える規則（`modifyHeaders`）、`regexSubstitution` の redirect、拡張のページへの `transform`、タブを指定した規則、応答ヘッダーを条件にする規則
- Edge WebView2
  - 拡張が `chrome.downloads` で保存するファイルは vanilla の保存先へ出る。「ダウンロードごとに尋ねる」の設定でも尋ねない。保存先を変えた直後は、新しくタブを開くまで前の保存先へ出ることがある
  - タブの中に埋め込まれた拡張のページ（Vimium の Vomnibar など）から worker へ送ったメッセージの `sender.tab.id` は、拡張に `scripting` の権限があるときだけ vanilla のタブの id になる。権限が無いときは WebView2 自身の id のままで、その id を `tabs` の操作に使うと `No tab with id` で失敗する
  - `window.close()` でポップアップは閉じるが、サイドパネルは閉じない

## 名前空間ごとの対応（Qt WebEngine）

Chrome の拡張 API の名前空間のうち、ChromeOS 専用・Dev チャンネル・型だけのものを除いた 63 を数えた（2026-09-27）。

- 対応（27）: `action` / `alarms` / `bookmarks` / `commands` / `contextMenus` / `declarativeNetRequest` / `downloads` / `extension` / `fontSettings` / `history` / `i18n` / `identity` / `idle` / `notifications` / `offscreen` / `permissions` / `runtime` / `scripting` / `search` / `sessions` / `sidePanel` / `storage` / `tabs` / `topSites` / `userScripts` / `webNavigation` / `windows`。多くは一部のメンバーだけに対応していて、どれが動くかは下の表にある
- エンジン自身が持つ（6）: `management` / `power` / `system.cpu` / `system.memory` / `system.display` / `system.storage`
- 未対応（30）
  - 足さない（27）: `accessibilityFeatures` / `browsingData` / `contentSettings` / `cookies` / `debugger` / `declarativeContent` / `desktopCapture` / `devtools.*`（5）/ `dom` / `enterprise.hardwarePlatform` / `gcm` / `instanceID` / `mimeHandler` / `pageCapture` / `printerProvider` / `privacy` / `proxy` / `readingList` / `tabCapture` / `tabGroups` / `ttsEngine` / `webAuthenticationProxy` / `webRequest`
  - 使う拡張が出たら足す（3）: `omnibox` / `publicSuffix` / `tts`
  - `webRequest` と `cookies` は、遮断を含めてどの機能も無い。広告やリクエストの遮断は `declarativeNetRequest` で動く

Edge WebView2 では WebView2 自身が持つものが多く、名前空間ごとには数えていない。

## メソッド単位の表

印: **○** = 答える / **△** = 一部だけ答える、または確かめきれていない / **×** = 答えない（呼ぶと失敗する）/ **※** = 制限や注意がある。
Chrome で権限の要る名前空間（`alarms` / `scripting` / `userScripts` など）は、Chrome と同じく manifest にその権限があるときだけ使える。
表に出すのは、vanilla が答えるメンバーと、vanilla が答えずにエンジンへ任せるメンバー。Edge 列では、vanilla が答えるものと WebView2 自身が答えるものを区別しない。

<!-- BEGIN: tst_cdpshims::theTableOfWhatIsAnsweredIsTheShimsOwn -->
| 名前空間 | メンバー | Qt WebEngine | Edge WebView2 |
|---|---|---|---|
| `action` | `disable` | ○ | ○ |
|  | `enable` | ○ | ○ |
|  | `getBadgeBackgroundColor` | ○ | ○ |
|  | `getBadgeText` | ○ | ○ |
|  | `getBadgeTextColor` | ○ | ○ |
|  | `getTitle` | ○ | ○ |
|  | `getUserSettings` | ○ | ○ |
|  | `isEnabled` | ○ | ○ |
|  | `onClicked` | ○ | ○ |
|  | `openPopup` | ○ | ○ |
|  | `setBadgeBackgroundColor` | ○ | ○ |
|  | `setBadgeText` | ○ | ○ |
|  | `setBadgeTextColor` | ○ | ○ |
|  | `setIcon` | ○ | ○ |
|  | `setTitle` | ○ | ○ |
| `alarms` | `clear` | ○ | ○ |
|  | `clearAll` | ○ | ○ |
|  | `create` | ○ | ○ |
|  | `onAlarm` | ○ | ○ |
| `bookmarks` | `get` | ○ | ○ |
|  | `getChildren` | ○ | ○ |
|  | `getSubTree` | ○ | ○ |
|  | `getTree` | ○ | ○ |
|  | `search` | ○ | ○ |
| `commands` | `getAll` | ○ | ○ |
|  | `onCommand` | ○ | △※ |
| `contextMenus` | `create` | ○ | ○ |
|  | `onClicked` | ○ | ○ |
|  | `remove` | ○ | ○ |
|  | `removeAll` | ○ | ○ |
|  | `update` | ○ | ○ |
| `declarativeNetRequest` | `getDynamicRules` | ○ | ○ |
|  | `getEnabledRulesets` | ○ | ○ |
|  | `getSessionRules` | ○ | ○ |
|  | `updateDynamicRules` | ○ | ○ |
|  | `updateEnabledRulesets` | ○ | ○ |
|  | `updateSessionRules` | ○ | ○ |
| `downloads` | `cancel` | ○ | ○ |
|  | `download` | ○ | ○※ |
|  | `erase` | ○ | ○ |
|  | `onChanged` | ○ | ○ |
|  | `onCreated` | ○ | ○※ |
|  | `onErased` | ○ | ○ |
|  | `pause` | ○ | ○ |
|  | `resume` | ○ | ○ |
|  | `search` | ○ | ○ |
|  | `show` | ○ | ○ |
| `fontSettings` | `getFontList` | ○ | ○ |
| `history` | `onVisitRemoved` | ○ | ○ |
|  | `onVisited` | ○ | ○ |
|  | `search` | ○ | ○ |
| `identity` | `clearAllCachedAuthTokens` | ○ | × |
|  | `getAuthToken` | ○ | × |
|  | `getProfileUserInfo` | ○ | ○※ |
|  | `getRedirectURL` | ○ | ○ |
|  | `launchWebAuthFlow` | ○ | △※ |
|  | `removeCachedAuthToken` | ○ | × |
| `idle` | `onStateChanged` | ○ | ○ |
|  | `setDetectionInterval` | ○ | ○ |
| `management` | `createAppShortcut` | × | × |
|  | `generateAppForLink` | × | × |
|  | `installReplacementWebApp` | × | × |
|  | `launchApp` | × | × |
|  | `setEnabled` | × | × |
|  | `setLaunchType` | × | × |
|  | `uninstall` | × | × |
|  | `uninstallSelf` | × | × |
| `notifications` | `clear` | ○ | ○ |
|  | `create` | ○ | ○ |
|  | `getAll` | ○ | ○ |
|  | `getPermissionLevel` | ○ | ○ |
|  | `onClicked` | ○ | △※ |
|  | `onClosed` | ○ | ○ |
|  | `update` | ○ | ○ |
| `offscreen` | `closeDocument` | ○ | ○ |
|  | `createDocument` | ○ | ○ |
|  | `hasDocument` | ○ | ○ |
| `permissions` | `contains` | ○ | ○ |
|  | `getAll` | ○ | ○ |
|  | `request` | ○ | ○※ |
| `runtime` | `getContexts` | ○ | ○ |
|  | `onConnect` | ○ | ○ |
|  | `onInstalled` | ○ | ○ |
|  | `onMessage` | ○ | ○ |
|  | `onStartup` | ○ | ○ |
|  | `onUserScriptMessage` | ○ | ×※ |
|  | `openOptionsPage` | ○ | ○ |
| `scripting` | `executeScript` | ○ | ○ |
|  | `getRegisteredContentScripts` | ○ | ○ |
|  | `insertCSS` | ○ | ○ |
|  | `registerContentScripts` | ○ | ○ |
|  | `removeCSS` | ○ | ○ |
|  | `unregisterContentScripts` | ○ | ○ |
| `search` | `query` | ○ | ○ |
| `sessions` | `restore` | ○ | ○ |
| `sidePanel` | `close` | ○ | ○ |
|  | `getOptions` | ○ | ○ |
|  | `getPanelBehavior` | ○ | ○ |
|  | `onClosed` | ○ | ○ |
|  | `onOpened` | ○ | ○ |
|  | `open` | ○ | ○ |
|  | `setOptions` | ○ | ○ |
|  | `setPanelBehavior` | ○ | ○ |
| `storage` | `onChanged` | ○ | ○ |
|  | `sync` | ○ | ○ |
| `tabs` | `captureVisibleTab` | ○ | ○ |
|  | `create` | ○ | ○ |
|  | `duplicate` | ○ | ○ |
|  | `get` | ○ | ○ |
|  | `getZoom` | ○ | ○ |
|  | `move` | ○ | ○ |
|  | `onActivated` | ○ | ○ |
|  | `onCreated` | ○ | ○ |
|  | `onHighlighted` | ○ | ○ |
|  | `onMoved` | ○ | ○ |
|  | `onRemoved` | ○ | ○ |
|  | `onUpdated` | ○ | ○ |
|  | `onZoomChange` | ○ | ○ |
|  | `query` | ○ | ○ |
|  | `reload` | ○ | ○ |
|  | `remove` | ○ | ○ |
|  | `sendMessage` | ○ | ○ |
|  | `setZoom` | ○ | ○ |
|  | `update` | ○ | ○ |
| `topSites` | `get` | ○ | ○ |
| `userScripts` | `configureWorld` | ○ | × |
|  | `getScripts` | ○ | × |
|  | `getWorldConfigurations` | ○ | × |
|  | `register` | ○ | × |
|  | `resetWorldConfiguration` | ○ | × |
|  | `unregister` | ○ | × |
|  | `update` | ○ | × |
| `webNavigation` | `getAllFrames` | ○ | ○ |
|  | `onCommitted` | ○ | ○ |
|  | `onCompleted` | ○ | ○ |
|  | `onDOMContentLoaded` | ○ | ○ |
|  | `onHistoryStateUpdated` | ○ | ○ |
|  | `onReferenceFragmentUpdated` | ○ | ○ |
|  | `onTabReplaced` | ○ | ○ |
| `windows` | `getAll` | ○ | ○ |
|  | `getCurrent` | ○ | ○ |
|  | `onFocusChanged` | ○ | ○ |
|  | `update` | ○ | ○ |
<!-- END -->

注: 表はテスト（`tst_cdpshims`）が互換レイヤーから作って文書と照合している。Edge 列のうち WebView2 自身が答えるものは、2026-10-03 に実機（WebView2 154.0.4258.48）で確かめた。

---

（Deodorized. This tree is published with its source comments
and internal annotations stripped; the diff against the original
is [deodorant.zip](deodorant.zip).）
