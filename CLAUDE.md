# コミットの決まり

- コミットする前に、作成者（Author）と登録者（Committer）を
  pikachu364 に設定する。名前とメールは、次のコミットと同じものを使う。

  git config user.name "$(git log -1 --format=%an 981d1407d4160398dde6b726a5d6fb50adba15cc)"
  git config user.email "$(git log -1 --format=%ae 981d1407d4160398dde6b726a5d6fb50adba15cc)"

- 上のコミットが見つからないときは、コミットせずに確認する。
- コミット文の最後に、使ったモデル名で次の行を入れる。
  Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>
- Claude-Session: の行は入れない。

# 作者の更新を取り込むときの決まり

- 先に `doc/upstream-sync.md` を読み、手順と
  「作者のページに跡を残さないための決まり」に従う。
- 作者のリポジトリは読むだけにする。作者への投稿は pikachu364 がする。
