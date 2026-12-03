# DC_vid_flip

KallistiOS (KOS) の `vid_flip()` を使ったドリームキャスト用サンプルプログラムです。

PVR（3D ハードウェア）を使わずにフレームバッファへ直接描画し、
マルチバッファモード（`DM_MULTIBUFFER`）と `vid_flip()` でダブルバッファリングを行います。
描画中のバッファが画面に出ないため、ちらつきやティアリングのないアニメーションになります。

![screenshot](docs/screenshot.png)

## 動作内容

- 640x480 / RGB565 のマルチバッファモードで起動します（KOS が VRAM に確保できるだけのフレームバッファを用意します。Flycast では 13 枚でした）
- 四角形が跳ね回り、横縞が流れるアニメーションを毎フレーム描き直します
- 画面上部に、フレーム数、`vid_flip` の ON/OFF、表示中のフレームバッファ番号を表示します

### 操作

| ボタン | 動作 |
| ------ | ---- |
| A      | `vid_flip` の ON / OFF を切り替え |
| START  | 終了 |

- **ON**: 裏のバッファに描いてから `vid_waitvbl()` → `vid_flip(-1)` で表に出します
- **OFF**: 表示中のバッファへ直接描きます。描き直しの途中が見えるので、ちらつきとの違いを比べられます

## vid_flip の使い方

```c
/* 複数のフレームバッファを持つビデオモードにする */
vid_set_mode(DM_640x480 | DM_MULTIBUFFER, PM_RGB565);

for(;;) {
    /* vram_s / vram_l は「次に表示する（裏の）バッファ」を指している */
    vid_clear(0, 0, 0);
    /* ... vram_s に描画 ... */

    vid_waitvbl();   /* 垂直帰線を待つ */
    vid_flip(-1);    /* 描いたバッファを表示し、vram_s を次のバッファへ進める */
}
```

| 関数 | 説明 |
| ---- | ---- |
| `vid_flip(int32_t fb)` | `fb` 番のバッファを表示し、`vram_s` / `vram_l` をその次のバッファに向けます。範囲外の値（`-1` など）を渡すと次のバッファを表示します |
| `vid_set_fb(int32_t fb)` | 表示するバッファだけを切り替えます（`vram_*` は動かしません） |
| `vid_get_start(int32_t fb)` | バッファの VRAM 上の位置を返します。`-1` で表示中のバッファ |
| `vid_set_vram(uint32_t base)` | `vram_s` / `vram_l` を任意の位置に向けます |

`vid_mode->fb_curr` が表示中のバッファ番号、`vid_mode->fb_count` がバッファの数です。

## 必要なもの

- [DreamSDK](https://www.dreamsdk.org/) R4 を `C:\DreamSDK` にインストール済みであること（KallistiOS と sh-elf ツールチェーンを含みます）
- [Flycast](https://github.com/flyinghead/flycast) を `C:\flycast\flycast.exe` に配置済みであること

## ビルド

### コマンドプロンプト / PowerShell から

```powershell
.\build.bat
```

`build.bat` は `C:\DreamSDK\usr\bin\bash.exe` のログインシェル経由で `make` を実行します。
成功すると `vid_flip.elf` ができます。`.\build.bat clean` で生成物を削除します。

### DreamSDK Shell から

```sh
cd /c/apps/DC_vid_flip   # このリポジトリの場所
make
```

## 実行（Flycast）

```powershell
.\run.bat
```

`C:\flycast\flycast.exe vid_flip.elf` を起動します。Flycast は ELF を直接読み込めるため、CDI 化は不要です。

### Flycast 向けの対策について

Flycast は PVR を使わないフレームバッファ直接描画の場合、
**表示中のフレームバッファへの書き込みを検出したときだけ** 画面を更新します。
`vid_flip()` で表に出るバッファは表に出る前に描き終わっているため、そのままだと Flycast では画面が真っ黒のままになります。

そこで `main.c` の `touch_display_buffer()` で、`vid_flip()` の直後に表示中バッファの 1 ピクセルを同じ値で書き直しています。
実機では何も変わらない書き込みなので、実機でも問題なく動きます。

## ファイル構成

| ファイル | 説明 |
| -------- | ---- |
| `main.c` | サンプル本体 |
| `Makefile` | KOS 標準の `Makefile.rules` を使ったビルド設定 |
| `build.bat` | DreamSDK でビルドする Windows 用バッチ |
| `run.bat` | Flycast で起動する Windows 用バッチ |
