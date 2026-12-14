# Gemini Live の声を性格ごとに選ぶ（2026-12-14）

## 目的と対象
ユーザーによるレビュー完了と実装の指示を受領済み。

学生の希望に合わせて Codex が声と話し方を選び、理由と実際の指示を説明する。既存作品と標準の basic は変更しない。

## 実装方針
- firmware/src/CharacterLoader.h・.cpp で任意の gemini_voice を読み、Robot.cpp から GeminiLive.h・.cpp に渡す。従来の voice とは分ける。
- Gemini Live のネイティブ音声で対応する名前を指定した場合だけ、接続・再接続時の setup.generationConfig.speechConfig.voiceConfig.prebuiltVoiceConfig.voiceName に反映する。省略・空・不正値では従来のリクエストを維持する。
- モデル、認証、検索、音声形式、発話検出、再生、ライブラリ、書き込み設定は維持する。responseModalities は追加しない。
- 両マニュアル、直下と firmware の AGENTS.md、設計メモを更新する。声の特徴と日本語の指示を区別し、声の年齢は保証しない。易しい版の操作を増やさない。

## 確認方法と戻し方
声の有無・不正値で送信内容を比較し、CoreS3 用ビルドと切断ログパッチを確認する。実機では標準と指定時の複数ターン、再接続、指定解除を確認する。端末への書き込みは今回行わない。
指定した声がサービス側で拒否される可能性がある。gemini_voice を外して設定を書き戻すと従来の接続に戻せる。
