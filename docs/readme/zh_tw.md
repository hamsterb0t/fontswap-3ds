[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · **繁體中文** · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# 任天堂 3DS 版 FontSwap

3DS 只完整支援自己地區的文字，其他地區的遊戲可能會把文字顯示成空白方框。FontSwap 會自動為每款遊戲換上含有所需文字的字型，離開後再換回主機原本的字型。

**[逐步教學](../tutorial/zh_tw.md)**：以圖文說明如何安裝和使用。

| 第一次啟動：觸碰**建立字型檔案** | 之後：不需要做任何事 |
|---|---|
| ![First start](../images/make-zh_tw.png) | ![Ready](../images/ready-zh_tw.png) |

用美版主機的字型顯示韓文。這是在模擬器中執行的小測試程式，不是遊戲：

| 不使用 FontSwap | 使用 FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## 功能

- 在遊戲啟動時讀取其地區，並更換記憶體中的共用字型
- 不需要為每款遊戲個別設定。需要時也有進階設定
- 字型檔案用主機內建的字型，**在你自己的主機上**製作，不需要電腦
- 不寫入主機記憶體（NAND）。重新啟動就會恢復原狀
- 應用程式支援 12 種語言

## 安裝概要

1. 需要一台裝有 [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 以上版本的主機。
2. 從 **Releases** 下載 zip，把 `luma` 和 `3ds` 複製到 SD 卡的根目錄。
3. 按住 SELECT 開機，開啟 **Enable game patching**，然後按 START。
4. 按 L + 十字鍵下 + SELECT，把 **Plugin Loader** 設為 **[Enabled]**，然後選擇 **Save settings**。
5. 從 Homebrew Launcher 開啟 **FontSwap**，觸碰**建立字型檔案**；如果出現**建立其他地區遊戲的地區檔案**，也請觸碰它。

如果已經有另一個 `luma/plugins/default.3gx`，請先替它改名。只能使用一個。

## 實機測試環境

| 主機 | 系統版本 | Luma3DS | 測試內容 |
|---|---|---|---|
| New 3DS（美版） | 11.17.0-50U | 13.3.3 | 韓版和美版遊戲的自動切換 |
| 舊款 3DS（韓版） | 11.16.0-42K | 13.5 | **建立字型檔案**按鈕。產生的檔案與電腦上製作的完全相同。沒有在這台主機上試過遊戲 |

以上兩項是用 1.0 版測試的。1.1 版更改了字型檔案的製作方式和失敗時的畫面提示，只在模擬器上試過。

應用程式畫面的文字在這些測試之後修訂過，新文字只在模擬器中檢查過。

**其他環境都沒有在實機上測試過。** 其他地區主機上的**建立字型檔案**按鈕，以及「統合字型」設定，只在模擬器中試過。舊款機型和其他地區主機上的遊戲只以模擬執行試過。沒有試過其他版本的系統或 Luma3DS。

如果你在其他主機上試用了，請開一個 issue 告訴我們結果。

## 不含任天堂的檔案

這個儲存庫和下載檔案都不包含字型。請不要分享在你的主機上製作的字型檔案，也不要把它們附加到 issue 中。

## 運作原理

介紹 3DS 共用字型的運作方式、外掛如何在其他程式讀取字型時進行更換，以及為什麼 HOME 選單的文字保持不變。

**[閱讀運作原理](../how-it-works/zh_tw.md)**

## 開發者資訊

請參閱 [docs/BUILD.md](../BUILD.md)（英文）。

| 資料夾 | 內容 |
|---|---|
| `plugin/` | 在遊戲啟動時更換字型的外掛 |
| `app/` | FontSwap 應用程式 |
| `src/`, `include/` | 選擇字型的規則（兩者共用） |
| `tools/` | 電腦版的同一套字型製作工具、外掛打包工具、發布打包工具 |
| `tests/` | 在電腦上執行的測試 |

## 授權條款

[MIT License](../../LICENSE)。各個函式庫有自己的授權條款：[THIRD_PARTY.md](../../THIRD_PARTY.md)。

這是非官方的愛好者專案，並非由任天堂製作或支援。Nintendo 3DS 是任天堂的商標。使用風險請自行承擔，並請做好備份。
