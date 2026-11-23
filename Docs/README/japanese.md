<div align="center">
  <img src="../../Resources/plugin_logo.png" alt="Cyanotyper Logo" width="500" />
</div>

> [!NOTE]
> このREADMEファイルはAIによって翻訳されています。

# Cyanotyper

Cyanotyper（シアノタイパー）は、Unreal Engineのブループリントを独自のテキスト形式「Cyanotype（シアノタイプ）」に変換するプラグインです。

Cyanotypeは可読性が高く、バージョン管理システム上で変更内容を簡単に比較できます。また、Unreal Engineを起動せずにブループリントの内容を確認することもできます。

ブループリントへの変更は対応するCyanotypeファイルに自動的に反映されるため、手動で変換することなく、常に最新の状態を維持できます。

> [!NOTE]
> 本プラグインはUnreal Engine 5.8で動作確認済みです。

# 目次
- [インストールガイド](#インストールガイド)
  - [ソースコードからビルド](#ソースコードからビルド)
- [使い方](#使い方)

# インストールガイド

> [!IMPORTANT]
> 以下のインストール手順はWindows環境を対象としています。

## ソースコードからビルド

1. プロジェクトの`Plugins/`ディレクトリに移動します。
2. 以下のコマンドを実行します。

   ```bash
   git clone --branch main --single-branch --depth 1 https://github.com/deadline-studio/Cyanotyper.git
   ```

3. プロジェクトを起動し、プラグインをコンパイルします。
4. コンパイル完了後、Unreal Editorを再起動します。

# 使い方

Cyanotyperは、すべてのブループリントをCyanotype形式に自動変換し、`ProjectRoot/Cyanotypes/`ディレクトリに保存します。

エディタの起動時にブループリントの変更をスキャンし、対応するCyanotypeファイルを生成または更新します。初回スキャン以降は、ブループリントを保存するたびにファイルが自動的に同期されます。

**追加の設定や手動操作は必要ありません。** `ProjectRoot/Cyanotypes/`ディレクトリをバージョン管理の対象に追加するだけで利用できます。