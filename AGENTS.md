# AGENTS.md（岡ゼミ版）

このリポジトリを AI コーディングエージェント（Codex 等）で扱うときの前提です。
**作業を始める前に必ず読んでください。**

`firmware/AGENTS.md` に本家のコーディング規約があります。本ファイルはそれに**優先する**、
岡ゼミ版固有の制約と、実機で確認済みの「触ってはいけない箇所」をまとめたものです。

---

## プロジェクトの目的と制約

- **目的**: M5Stackchan（M5Stack CoreS3）で音声対話。話しかけると Gemini が音声で返答する。
- **構成**: Gemini Live API（WebSocket）。音声 in/out を直接やりとりし、STT/TTS は使わない。
  - PlatformIO env: `m5stack-cores3-realtime`
  - 設定は **SDカードを使わず** `firmware/data/` に置き、本体の内蔵メモリ（SPIFFS）へ書き込む
  - `firmware/data/SC_ExConfig.yaml` で `llm.type: 3`、標準の性格は `character.name: "basic"`
- **制約（厳守）**
  - **有料サービス禁止。** Gemini の無料枠のみで完結させる。課金の有効化は選択肢に入れない。
  - **追加ハードの購入禁止。**
  - 開発者は**プログラミング初学者**。変更理由を日本語で説明する。
- Wi-Fi は**スマホのテザリング**。大学 Wi-Fi はキャプティブポータルのため ESP32 では接続できない。

---

## ⚠️ 絶対に変更してはいけない箇所

過去に実機で問題を起こし、原因特定に数日かかった設定です。
**「新しくする」「整理する」目的で触らないでください。**

### 1. ライブラリのバージョン（`firmware/platformio.ini`）

```ini
m5stack/M5Unified @ 0.2.15
M5GFX=https://github.com/m5stack/M5GFX.git#0.2.22
```

> **⚠️ M5GFX は GitHub のタグを直接指定している。レジストリ指定に戻さないこと。**
> **PlatformIO のレジストリからは 0.2.21 も 0.2.22 も既に取得できない**
> （2026年9月時点で残っているのは 0.2.27 / 0.2.28）。
> レジストリ指定に戻すと、**新規環境でビルドが失敗する**（実際に失敗を確認済み）。
> 0.2.22 は実機で動作確認済みの版で、**GitHub のタグからのみ入手できる。**

本家は M5Unified 0.1.17 かつ M5GFX 無指定。CoreS3 では、この不整合により
**「画面が極端に暗い」「タッチが全く効かない」「首が動かない」が同時に発生**する。

新しい M5GFX は本機を `board_M5StackChan` と検出するが、古い M5Unified はその board を
知らないため `M5.Touch` と `M5.Power`（バックライト = AXP2101 BLDO1）の初期化が噛み合わず、
**パネル描画（SPI）だけ動いてタッチとバックライト（I2C）が死ぬ。**

> **「最新版にアップデートしましょう」は禁止。** この組み合わせは総当たりで確定させたもの。

### 2. 書き込み速度（`firmware/platformio.ini`）

```ini
upload_speed = 460800
```

本家の `1500000` は、**書き込み途中で USB が再列挙されて本体が起動しなくなる**事故を
実際に起こした値。復旧には手動 Download Mode が必要。**上げないこと。**

### 3. Gemini Live のリクエスト形式（`firmware/src/llm/Gemini/GeminiLive.cpp`）

| 箇所 | 正しい形 | 間違えるとどうなるか |
|---|---|---|
| `responseModalities` | **指定しない** | ネイティブ音声モデルでは `code=1007` で切断される |
| 音声の mime | `"mimeType": "audio/pcm;rate=16000"` | `mime_type`（snake_case）だと**返事が返らない** |
| 認証 | URL クエリ `?key=` | ヘッダ `x-goog-api-key` だと接続直後に切断される |
| `realtimeInputConfig` | **追加しない** | 内蔵マイクでは発話開始が検知されず `turnComplete` が返らなくなる |
| `tools` の `googleSearch` | **残す** | 消すと動作実績のある構成が崩れる |

### 4. 音声再生（`firmware/src/llm/RealtimeLLMBase.cpp` / `.h`）

```cpp
while (M5.Speaker.isPlaying(0) > 1) { vTaskDelay(1); }
M5.Speaker.playRaw((int16_t*)buf, len/2, 24000, false, 1, 0);   // ch0 固定
```

- `playRaw()` の第6引数 `channel` の既定は **-1（空きチャンネルへ自動割り当て）**。
  省略すると音声チャンクが別々のチャンネルで**同時に鳴り**、早口かつギザギザに聞こえる。
- `AUDIO_BUF_NUM = 3`。`playRaw()` は**バッファをコピーせずポインタのまま再生する**ため、
  2枚だと再生中の面を上書きして音が飛ぶ（M5Unified のヘッダにも3枚使用が明記されている）。

> **この2つは両方必要。** バッファだけ3枚にしても、チャンネルが -1 のままでは症状は変わらない。

### 5. `Avatar::setSpeechText()` に渡す文字列

**文字列をコピーせずポインタを保持する実装**。渡してよいのは文字列リテラルか static バッファのみ。
`String::c_str()` を渡すとダングリングする。
また吹き出しは**全角8文字が上限**（efontJA_16 を TEXT_SIZE=2 で描画、全角1文字 = 32px）。


### 6. SDカードを使わない指定（`firmware/platformio.ini`）

```ini
build_flags = ... -DCONFIG_FROM_SPIFFS
```

授業用に**SDカードを不要にする**ための指定。設定yamlを本体内蔵メモリ（SPIFFS）から読む。
**外すとSDカードから読む本家の動作に戻り、SDが無いと「SDカードをさしなおして」で再起動を繰り返す。**
関係するコードは `src/main.cpp`（設定の読み込み）と `src/CharacterLoader.cpp`（性格の読み込み）。

### 7. 性格ファイルの空チェック（`firmware/src/CharacterLoader.cpp`）

ファイル全体を読み込み、**0バイトなら解析せずに諦める**処理を消さないこと。

SPIFFS では、**存在しないファイル名を開いても `open()` が失敗せず、中身0バイトのファイルが返る**ことがある。
それを YAML ライブラリに渡すと解析結果が空のまま進み、**ライブラリ内部で空ポインタを読んで
本体が再起動を繰り返す**（実機で確認。`character.name` が存在しない `butler` を指していた）。

---

## ⚠️ 不具合調査の手順（最重要）

**症状からコードを推測して直す前に、必ず無料枠を確認すること。**

https://aistudio.google.com/app/usage

過去に**丸一日を溶かした罠**がある。Gemini Live は**無料枠を使い切っても「枠切れ」と分かる
エラーを返さない。** 実際に出るのは次のような、設定バグにしか見えないメッセージ。

| 実際に出た表示 | 本当の意味 |
|---|---|
| `code=1007 The audio content type (CONTENT_TYPE_AUDIO) is not supported for this model configuration` | **枠切れ**（設定は正しい） |
| `code=1011 Internal error occurred.` | **枠切れ** |
| `[WSc] modelTurn without audio` の連発 | **枠切れ** |
| 1ターン目だけ成功し2ターン目から無応答 | **枠切れ** |

判定方法：使用状況ページで **429 / 500** が出ていれば枠切れ。
また `setupComplete` が出ているなら、接続・キー・モデル名は正しい。

> この罠で、VAD 設定・関数呼び出し・プロンプト長・mime 形式・googleSearch の有無を
> 順に疑って**すべて外した**。同じ回り道をしないこと。

---

## 使えるモデル

`bidiGenerateContent` に対応しているのは以下のみ。他を指定すると `code=1008` で切断される。

```
models/gemini-2.5-flash-native-audio-latest          ← 現在の設定
models/gemini-2.5-flash-native-audio-preview-09-2025
models/gemini-2.5-flash-native-audio-preview-12-2025
models/gemini-3.1-flash-live-preview
```

---

## ビルドと書き込み

> **設定ファイル（`firmware/data/`）を変えたときは、プログラムではなく `-t uploadfs` で書き込む。**
> 詳しくは後述の「設定ファイル」の節。

`pio` は PATH に無いことが多いのでフルパスで呼ぶ。**COM ポートは挿し直すと変わる。**

```powershell
# COMポートの確認（Bluetooth ではなく「USB シリアル デバイス」が本機）
Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match 'COM\d+' } | Select-Object Name

# ビルド＆書き込み（パスは各自の環境に読み替える）
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e m5stack-cores3-realtime -t upload --upload-port COM5
```

- シリアルモニターが COM を掴んでいると**書き込みが失敗する**。事前に閉じる。
- `firmware/.pio/` は自動生成物（約1GB）。`.gitignore` 済み。**コミットしないこと。**
### ⚠️ 初回ビルド後にパッチを当てること

`[WSc][CLOSE]` の切断理由ログは **WebSockets ライブラリ側の改変**で出している。
ライブラリは `.pio/libdeps`（自動ダウンロード領域）にあるため配布物に含まれず、
**ビルドのたびに元へ戻る。** 初回ビルド後に次を実行すること。

```powershell
powershell -ExecutionPolicy Bypass -File my_script\patch_websockets_close_log.ps1
```

何度実行しても安全（適用済みなら何もしない）。実行後に再ビルドで反映。
当てないと、**モデル名不正・権限エラー・枠切れの切断理由が一切見えない。**

- **`.pio/libdeps/` 配下を直接編集しても、`pio pkg update` やクリーンビルドで消える。**
  恒久的な修正は `firmware/src/` か `firmware/lib/` に置く。

---

## 画面のエラー表示

初学者向けに、返事ができなかったことを**画面と表情で**見せる（`RealtimeLLMBase::showError()`）。
悲しい顔になり、吹き出しが2秒ごとに切り替わる。8秒たつか、タップすると消える。

| 状況 | 吹き出し | 検出場所 |
|---|---|---|
| 会話の途中で切断 | エラー発生！ → 接続が切れたよ → つなぎ直し中 | `GeminiLive.cpp` の `WStype_DISCONNECTED` |
| 声が1つも届かずにターン終了 | エラー発生！ → 返事できなかった → もう一度タッチ | `GeminiLive.cpp` の `turnComplete` |

- 吹き出しは**全角8文字以内・文字列リテラルのみ**（第5項）
- **Wi-Fiの自動つなぎ直し（`main.cpp` の `loop()`）を消さないこと。** テザリングが一度消えると、
  ESP32は自分からはWi-Fiにつなぎ直さないことがある（実機で確認：戻しても `DNS Failed` のまま永久に失敗した）。
  `WiFi.status() != WL_CONNECTED` の間、10秒ごとに `WiFi.reconnect()` している
- 会話途中で切断したとき、**録音を自動再開しない**こと。接続が切れているので送信は捨てられ、
  利用者は誰にも届かない相手に話し続けることになる（以前の実装はそうなっていた）

---

## シリアルログの読み方

このアプリは**アイドル時は何も出力しない**。無反応でも故障とは限らない。

| プレフィックス | 意味 |
|---|---|
| `[ALIVE] loop running (N laps) touchCount=` | 5秒ごと。メインループの生存確認（正常時 約9万周/5秒） |
| `[TOUCH] ...` | タッチ検出とガードの状態 |
| `[T <millis>] Start/Stop realtime recording` / `turnComplete` | 会話の各時刻。応答速度の実測に使う |
| `[AUDIO] chunks= starve= audio= wall= wait=` | 1発話ぶんの再生統計。**`starve` が途切れ回数** |
| `[DIAG] PY32(0x6F) probe: ok=1 ...` | 起動時1回。首が動かないとき PY32 かサーボかの切り分け |
| `[Character] Read /characters/〇〇.yaml (N bytes)` | 性格ファイルの読み込み。**0 bytes ならファイルが無い**（名前の打ち間違いか①忘れ） |
| `[ERR] disconnected during conversation` | 会話の途中で接続が切れた。画面に「接続が切れたよ」 |
| `[WiFi] not connected (status=N). reconnecting...` | Wi-Fiが切れている間、10秒ごとにつなぎ直している（`main.cpp` の `loop()`） |
| `[ERR] turn finished without audio` | AIのターンが終わったのに声が来なかった。画面に「返事できなかった」。**続くなら無料枠切れ** |
| `[WSc][CLOSE] code=... reason=...` | サーバ都合の切断理由（**下記パッチの適用が必要**） |
| `[WSc] Unknown event` | ハートビートの ping/pong。**異常ではない** |

### ログ取得（PowerShell）

`ReadLine()` は取りこぼす。`ReadBufferSize` を大きくして `ReadExisting()` で読むこと。

```powershell
$p = New-Object System.IO.Ports.SerialPort "COM5",115200
$p.ReadBufferSize = 262144; $p.ReadTimeout = 300; $p.DtrEnable = $false
$p.Open(); $p.RtsEnable = $true; Start-Sleep -Milliseconds 150; $p.RtsEnable = $false  # リセット
$sb = New-Object System.Text.StringBuilder
$end = (Get-Date).AddSeconds(20)
while ((Get-Date) -lt $end) { try { [void]$sb.Append($p.ReadExisting()) } catch {}; Start-Sleep -Milliseconds 60 }
$p.Close()
$sb.ToString() -split "`n" | Where-Object { $_ -notmatch 'password|Bearer|sk-|AIza|AQ\.|x-goog|[?]key=|Key:|SSID' }
```

> **⚠️ 生ログには Wi-Fi パスワードと API キーが含まれる。** 上の除外フィルタを必ず通すこと。

### ⚠️ 取得スクリプトを自作しないこと

上のスクリプトを**そのまま使う**こと。自作すると次の理由でほぼ失敗する。

- **`DtrEnable = $false` を明示し、RTS は一瞬だけ立てて戻す。**
  RTS を立てっぱなしにすると **ESP32 がリセット状態で固定され、一切出力しなくなる。**
- **生ログを保存すること。** 「出力がありませんでした」等の要約文をファイルに書いて終わらせない。

**アイドル中でも `[ALIVE]` が5秒ごとに出る。** 無出力になることはまず無い。
「出力がない」と思ったら、本体ではなく**取得側を疑う**こと。
実測値の目安：リセットなし8秒で約400文字、リセット直後12秒で約7,000文字。

---

## 設定ファイル（SDカードは使わない）

設定はすべて `firmware/data/` にあり、**本体の内蔵メモリへ書き込んで使う**。

| ファイル | 内容 |
|---|---|
| `SC_SecConfig.yaml` | Wi-Fi と API キー。**git 管理外**（`SC_SecConfig.yaml.example` がひな形） |
| `SC_BasicConfig.yaml` | `servo_type: "M5_SCS"`（首が動く設定） |
| `SC_ExConfig.yaml` | `llm.type: 3`、使用キャラ（標準は `basic`）、スピーカー音量 |
| `characters/*.yaml` | 性格設定（`basic` が標準。`okazemi` / `uranai` は見本） |

### 本体への書き込みは2段階

| | 内容 | コマンド |
|---|---|---|
| ① | 設定ファイル（`data/` の中身） | `pio run -e m5stack-cores3-realtime -t uploadfs --upload-port COMx` |
| ② | プログラム | `pio run -e m5stack-cores3-realtime -t upload --upload-port COMx` |

- `data/` の中だけを変えたときは**①だけ**でよい（約35秒）。プログラムの作り直しは不要
- **①は内蔵メモリを丸ごと上書きする。** `data/` に無いファイルは消える
- 内蔵メモリのファイル名は **`/characters/〇〇.yaml` 全体で31文字まで**。キャラ名は半角英数字で短く

`servo_type` は起動時に読まれて分岐が決まるため、値を変えるだけなら①だけでよい。
首が動かない場合は `"SCS"` にすると PY32 を通らずに起動する（音声対話のみ動作）。

> **⚠️ `SC_SecConfig.yaml` の中身（APIキー・パスワード）は表示・送信しないこと。**
> 性格づくりなどの作業には不要。
---

## 「いちばん易しいマニュアル」専用の対話案内

以下は、学生が「いちばん易しいマニュアル」での準備・開発・再開を指定したときだけ、同じチャットで継続する。文書の編集・参照や「こんなスタックチャンを作りたい」という希望だけでは開始しない。授業版を指定したらこの案内を終了する。**授業版や通常の開発に、以下の作業場所、Wi-Fi、操作順、確認待ちを適用しない。** 上記の共通の技術的制約はどちらでも守る。

手順番号は「いちばん易しいスタックチャンAI会話マニュアル.md」に対応する。日本語で短く、学生の操作は一度に1つだけ案内して結果を待つ。済んだ手順は繰り返さない。再開時は記録を確認し、不足する情報だけ聞く。授業用Wi-Fiを使う。GitHubへの公開・送信はしない。SC_SecConfig.yaml は存在とGit管理状態だけを確認し、中身の閲覧・比較・表示・チャットへの貼り付け依頼・コミットをしない。ログも秘密情報を除外する。

### 手順2　教材の準備

1. このPCの C:\stackchan2 を確認し、別のworktreeは作らない。既存作品を削除・上書きしない。既存教材があれば直下と firmware/AGENTS.md を読み、直下を優先する。
2. 配布元 https://github.com/okana2ki/AI_StackChan_Ex_OkaSeminar2 の main から doc/20261027_PC安全対策_学生用_Windows.md をブラウザ等で読み、取得できなければ止まる。Git、VS Code、PlatformIOはまず導入状況だけ確認する。不足時は同文書1-4に従い先生への確認事項を示して待ち、先生の案内の範囲でのみ導入を支援する。
3. 安全対策文書の手順7まで実施し結果をチャットに記録する。クリック・再起動は学生を案内する。通信の安全確認を無効にしない。未確認・失敗が残れば先生への確認事項を示して止まる。完了まで通常のGit送受信、部品取得、ビルド、書き込みは禁止。
4. 完了後、空の作業先には配布元mainをクローンする。既存教材なら配布元を確認してmainを取得する。取得した直下と firmware/AGENTS.md を読み、直下を優先する。配布元mainのコミット番号を控える。
5. **配布版の比較**では、この番号を基準にプログラム、ビルド設定、公開設定を未追跡分も含めて確認する。秘密ファイルと firmware/.pio 等の自動生成物は除く。動作に影響しない文書差分は許容する。古い版や改造などの差があれば更新・削除・上書きせず先生への相談事項を伝えて止まる。確認したmainからローカルの my-project を作って使う。既存の my-project も使用前に同じ比較を行う。
6. 作業場所、基準コミット、ブランチ、比較結果、安全対策の結果を短く報告し、すべて確認できたら「教材の準備ができました」と伝える。ここでは改造・ビルド・書き込みをしない。

### 手順3〜5　接続の準備

無料枠・追加確認の有無と接続情報は学生自身が確認する。手順4を頼まれたら firmware/data/SC_SecConfig.yaml がGitで無視され、追跡されていないことを確認する。問題があれば作業を止める。存在しない場合だけ同じ場所の SC_SecConfig.yaml.example をコピーする。学生が入力できるようにVS Codeで開き、開けなければ開き方を案内する。保存とUSB接続は学生に任せる。

### 手順6・9　書き込み

- 共通で、作業場所、my-project、安全対策完了、USB接続を確認する。現在のUSBシリアルポートを特定し、シリアルモニターを閉じる。上記の固定設定と初回ビルド後のパッチ・再ビルドを守る。uploadfs の前に必要なファイル一式が firmware/data にあるか確認し、本体だけにある必要な設定を消すおそれがあれば相談する。各処理のSUCCESSを確認し、失敗時は先に進まず原因を調べる。
- **手順6の配布版のみ**、学生が保存・無料枠・追加確認なしを確認済みか確かめ、手順2の基準で配布版を再比較する。環境 m5stack-cores3-realtime、llm.type 3、character.name basic、servo_type M5_SCS、固定ライブラリ、速度、CONFIG_FROM_SPIFFS を確認する。相違時は書き込まず説明して止まる。ライブラリ更新や改造で解決しない。uploadfs → upload の両方が成功したら「両方の書き込みが成功したので、本体の画面を確認してください」と伝え、手順7の会話を案内する。
- **手順9の作品**では配布版との一致を求めず、学生と決めた変更を確認する。設定のみは uploadfs、プログラムのみは upload、両方ならこの順で行う。

### 手順8〜9　希望を聞いて作品を作る

1. 音声会話ができたら、学生の希望を優先する。番号で希望されたら易しい版の手順8を参照する。迷っていたら、ロボットのいる暮らし、高校生が作りたくなるデモ、体やセンサ・画面・カメラ・音声の活用から問いを1つ選び、答えに合わせて案を2つ出す。独自案も歓迎する。
2. 今の教材と手元の機材、無料枠でできる範囲を調べる。未確認の機能は小さな実験から始める。「誰がいつ使うか」「今回変えること1つ」「成功の確かめ方」をまとめる。相談だけで編集・書き込みを始めず、案が決まったらUSB接続と変更・書き込みの依頼を案内する。
3. 依頼後、手順9の作業場所・安全対策・ブランチを編集前に確認し、直前に動いたコミット番号を控える。未保存・未コミットの作業があれば混ぜたり破棄したりせず相談する。今回の最小限の変更だけを加え、差分を確認する。設定やプログラムのどこをなぜ変えたかを短く説明し、上の手順9で書き込む。
4. 実機で期待する反応、必要なら反応しない条件、元の音声会話を順に案内し、学生の報告を待つ。失敗時は機能を増やさず切り分ける。成功時は今回の変更だけを確認結果とともに my-project にローカルで記録することを提案し、依頼があればコミットする。次の希望も同じ流れで進める。

困ったときは手順・最後にできたこと・画面や症状から不足点だけ聞く。無応答ならコード変更前に上記の無料枠確認を案内し、ログが必要なら上記の取得方法と除外フィルタを守る。

## 詳しい記録

`doc/岡ゼミ_技術メモ.md` に、発生した不具合と原因を**判明までの経緯つき**で記録しています。
「症状から原因が推測できなかった」ケースが多いため、同じ問題に当たったときの手がかりとして
残しています。作業前に目を通すことを推奨します。
