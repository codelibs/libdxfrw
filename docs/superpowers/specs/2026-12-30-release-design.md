# libdxfrw 0.7.0 リリース設計

> 0.7.0 リリース時点の記録。その後の変更は反映していないので、現状は `.github/workflows/release.yml`、`scripts/`、`bin/` を参照。

## 目的
この fork の最初のリリースを GitHub Releases で公開し、利用者がビルドせずに使えるようにする。
主な用途は DWG/DXF からのテキスト抽出（Fess など）と想定する（推定。ライブラリ利用が主なら優先度を見直す）。

## ゴール
- `v0.7.0` タグの push で、配布物のビルドと Release の下書き作成が自動で行われる
- Linux（4 ディストリ × x86_64/aarch64）と Windows x86_64 のバイナリを提供する
- Windows でも `dwg2txt` / `dxf2txt` を bat で使える

## 非ゴール
- MSVC 版、macOS バイナリ、Windows arm64、deb/rpm、コード署名、Docker Hub への push
- `CMakeLists.txt` の WIN32 分岐（存在しない `vs2013/packages` を参照）の修正
- `ChangeLog` の更新（リリースノートは GitHub の自動生成を使う）

## 検討した方式
| 案 | 内容 | 結果 |
|---|---|---|
| A. タグのみ | ソースだけ | 利用者がビルドする必要がある |
| **B. ソース＋バイナリ（採用）** | 既存の `docker/`・`build.sh` を GitHub Actions で実行 | 今の仕組みを活かせる |
| C. OS パッケージ | deb/rpm など | 保守が重い |

Windows のビルドは MinGW クロスコンパイルを採用。MSVC は iconv の用意とビルド定義の修正が必要。

## 配布物
ソースは GitHub 自動生成のアーカイブ。ほかに次を添付し、全ファイル分の `SHA256SUMS` を付ける。

### Linux: `dxfrw-0.7.0-<distro>-<arch>.tar.gz`
- `<distro>`: `ubuntu22.04`, `almalinux9`, `amazonlinux2023`, `alpine3.19`
- `<arch>`: `x86_64`, `aarch64`（GitHub の x86_64 / arm64 ランナーでそれぞれネイティブビルド）
- 中身は現在の `dxfrw/`（`bin`, `lib`, `include/libdxfrw0`, `share/man`）に `COPYING`, `README.md`, `AUTHORS` を追加
- `bin/*.bat` は含めない（`build.sh` は `bin/*` を全部コピーしているので除外が必要）

### Windows: `dxfrw-0.7.0-windows-x86_64.zip`
- トップは `dxfrw/`
- `bin/`: `dwg2dxf.exe`, `dwg2text.exe`, `dwg2txt.bat`, `dxf2txt.bat`, `dxf2txt.py`
- `include/`: 公開ヘッダー 8 個、`lib/libdxfrw.a`（MinGW 用。利用時は別途 `-liconv` が必要）
- `COPYING`, `README.md`, `AUTHORS`
- `licenses/`: 静的リンクする MinGW ランタイム（`mingw64-crt`, `mingw64-winpthreads`）のライセンス文

Windows の `dwg2text.exe` / `dwg2dxf.exe` が扱えるファイル名は、システムのコードページで表せるものに限る。README に制限として書く（ソースは変えない）。

## リリース前の修正
1. CMake の install が `include/*.h`（存在しない）を指している。`src/` の公開ヘッダー 8 個（`src/Makefile.am` の `library_include_HEADERS` と同じもの）を `include/` に入れる
2. 版を 0.7.0 にする: `configure.ac`, `CMakeLists.txt`, `src/drw_base.h`, `makefile.mingw`, `SPECIFICATIONS.md`
3. libtool の版は `LIBRARY_CURRENT=7`, `LIBRARY_REVISION=0`, `LIBRARY_AGE=0`（soname は `.so.0` のまま。この fork に過去のリリースはない）
4. コミット済みの `configure` などは autoconf 2.71（`ubuntu:22.04`）で再生成する
5. `bin/dwg2txt.bat`, `bin/dxf2txt.bat` を追加（付録）。`.gitattributes` に `*.bat text eol=crlf`
6. README にダウンロード方法と Windows の使い方を追記
7. `tests/Makefile.am` に `test_class_underflow` と `test_dwg_classes` を追加する（`make check` は現在 12 件で、CMake の 14 件より少ない。Linux では追加後の実行は未確認）
8. Alpine は musl の iconv が CP932 を扱えないため、GNU libiconv をリンクする。GNU libiconv は `UTF8` という名前を受け付けないので、`drw_textcodec.cpp` の指定を `UTF-8` にする。利用者は `apk add bash libstdc++ gnu-libiconv-libs` が必要

## Windows ビルド
`fedora:45` コンテナで、`mingw64-gcc-c++ mingw64-win-iconv mingw64-win-iconv-static mingw64-winpthreads-static` を使う。

- コンパイルに `-DWINICONV_CONST=` が必要（ないと `drw_textcodec.cpp` でエラー）
- `-static` と `-liconv` でリンクする。確認時の依存 DLL は `KERNEL32.dll` と `msvcrt.dll` のみ

## リリースのワークフロー
`.github/workflows/release.yml`

- 起動: `v*` タグの push。`workflow_dispatch` はビルドと確認だけ行い、Release は作らない
- タグと各ファイルの版番号が違えば失敗させる
- Linux: `make check` を通してから梱包する
- Windows: クロスビルド後、`windows-latest` で次を確認する
  - 単体テストの `.exe` がすべて通る
  - 小さな DXF を `dwg2txt.bat` で抽出できる（空白を含むファイル名でも確認。CI は英語版 Windows なので日本語名は確認しない）
  - `actions/setup-python` と `ezdxf` を入れて `dxf2txt.bat` が動く
- 全ジョブが成功したら Release を**下書き**で作る。公開は人が行う
- 未確認の対象でビルドやテストが失敗した場合、配布物の修正だけで直らなければ（ライブラリ本体の変更が必要なら）作業を止めて相談する（こちらの判断）

## 確認状況
- Windows: クロスビルドと単体テスト 14 件は Wine 上で成功。付録の bat は Wine で確認（DWG 9 ファイル、日本語ファイル名）
- 未確認: 実機の Windows、`py -3` で Python を見つける経路、aarch64 と各ディストリでの配布ビルド、CMake の修正

## 実装者に任せること
ワークフローのジョブ分割、テスト用 DXF の置き方、README の文面。

## 付録: bat
Python は `python`、`py -3`、`python3` の順で探す（`py -3` を先にすると、仮想環境の `ezdxf` が使われない恐れがあるため。この順序への変更後は未テスト）。
`python` が `.bat` の shim（pyenv-win など）でもスクリプトが途中で終わらないよう、`call` 経由で呼ぶ（未テスト）。

### bin/dwg2txt.bat
```bat
@echo off
rem dwg2txt - Convert a DWG file to text with dwg2text.exe
setlocal DisableDelayedExpansion
if "%~2"=="" goto usage
if not "%~3"=="" goto usage
if not exist "%~1" goto noinput
if not exist "%~dp0dwg2text.exe" goto notool

"%~dp0dwg2text.exe" "%~1" > "%~2" 2>&1 || goto failed
>&2 echo Successfully converted: "%~2"
exit /b 0

:failed
>&2 echo Warning: dwg2text failed, creating empty output file
echo.> "%~2"
exit /b 1

:usage
>&2 echo Usage: %~nx0 ^<input.dwg^> ^<output.txt^>
exit /b 1

:noinput
>&2 echo Error: Input file does not exist: "%~1"
exit /b 1

:notool
>&2 echo Error: dwg2text utility not found
exit /b 1
```

### bin/dxf2txt.bat
```bat
@echo off
rem dxf2txt - Convert a DXF file to text with dxf2txt.py (needs Python 3 and ezdxf)
setlocal DisableDelayedExpansion
if "%~2"=="" goto usage
if not "%~3"=="" goto usage
if not exist "%~1" goto noinput

set "PYTHON="
call :find python
if not defined PYTHON call :find py -3
if not defined PYTHON call :find python3
if not defined PYTHON goto nopython
call %PYTHON% -c "import ezdxf" >nul 2>&1
if %ERRORLEVEL% neq 0 goto noezdxf

call %PYTHON% "%~dp0dxf2txt.py" "%~1" "%~2"
if %ERRORLEVEL% neq 0 exit /b 1
>&2 echo Successfully converted: "%~2"
exit /b 0

:find
call %* -c "" >nul 2>&1
if %ERRORLEVEL% equ 0 set "PYTHON=%*"
exit /b 0

:usage
>&2 echo Usage: %~nx0 ^<input.dxf^> ^<output.txt^>
exit /b 1

:noinput
>&2 echo Error: Input file does not exist: "%~1"
exit /b 1

:nopython
>&2 echo Error: Python not found. Please install Python 3.
exit /b 1

:noezdxf
>&2 echo Error: ezdxf package not found. Please install it: pip install ezdxf
exit /b 1
```
