[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · **简体中文** · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# 适用于任天堂 3DS 的 FontSwap

3DS 只完整内置了自己地区的文字，其他地区的游戏可能会把文字显示成空白方框。FontSwap 会自动为每个游戏换上含有所需文字的字体，退出后再换回主机自己的字体。

**[分步教程](../tutorial/zh_cn.md)**：图文说明如何安装和使用。

| 首次启动：轻触**创建字体文件** | 之后：无需任何操作 |
|---|---|
| ![First start](../images/make-zh_cn.png) | ![Ready](../images/ready-zh_cn.png) |

用美版主机的字体显示韩语文字。这是在模拟器中运行的小测试程序，不是游戏：

| 不使用 FontSwap | 使用 FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## 功能

- 在游戏启动时读取其地区，并更换内存中的共享字体
- 无需为每个游戏单独设置。需要时也有高级设置
- 字体文件用主机里已有的字体，**在你自己的主机上**制作，不需要电脑
- 不写入主机内存（NAND）。重新启动后一切恢复原样
- 应用支持 12 种语言

## 安装概要

1. 需要一台装有 [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 或更高版本的主机。
2. 从 **Releases** 下载 zip，把 `luma` 和 `3ds` 复制到 SD 卡根目录。
3. 按住 SELECT 开机，开启 **Enable game patching**，然后按 START。
4. 按 L + 十字键下 + SELECT，把 **Plugin Loader** 设为 **[Enabled]**，然后选择 **Save settings**。
5. 从 Homebrew Launcher 打开 **FontSwap**，轻触**创建字体文件**；如果出现**创建其他地区游戏的地区文件**，也请轻触它。

如果已经有另一个 `luma/plugins/default.3gx`，请先给它改名。只能使用一个。

## 实机测试环境

| 主机 | 系统版本 | Luma3DS | 测试内容 |
|---|---|---|---|
| New 3DS（美版） | 11.17.0-50U | 13.3.3 | 韩版和美版游戏的自动切换 |
| 旧款 3DS（韩版） | 11.16.0-42K | 13.5 | **创建字体文件**按钮。生成的文件与电脑上制作的完全相同。没有在这台主机上试过游戏 |

以上两项是用 1.0 版测试的。1.1 版改动了字体文件的制作方式和失败时的画面提示，只在模拟器上试过。

应用界面的文字在这些测试之后做过修订，新文字只在模拟器中检查过。

**其他环境都没有在实机上测试过。** 其他地区主机上的**创建字体文件**按钮，以及“统一字体”设置，只在模拟器中试过。旧款机型和其他地区主机上的游戏只通过模拟运行试过。没有试过其他版本的系统或 Luma3DS。

如果你在其他主机上试用了，请通过 issue 告诉我们结果。

## 不含任天堂的文件

本仓库和下载文件都不包含字体。请不要分享在你的主机上制作的字体文件，也不要把它们附加到 issue 中。

## 工作原理

介绍 3DS 共享字体的工作方式、插件如何在其他程序读取字体时进行更换，以及为什么 HOME 菜单的文字保持不变。

**[阅读工作原理](../how-it-works/zh_cn.md)**

## 开发者信息

请参阅 [docs/BUILD.md](../BUILD.md)（英文）。

| 文件夹 | 内容 |
|---|---|
| `plugin/` | 在游戏启动时更换字体的插件 |
| `app/` | FontSwap 应用 |
| `src/`, `include/` | 选择字体的规则（两者共用） |
| `tools/` | 电脑版的同一套字体制作工具、插件打包工具、发布打包工具 |
| `tests/` | 在电脑上运行的测试 |

## 许可证

[MIT License](../../LICENSE)。各个库有自己的许可证：[THIRD_PARTY.md](../../THIRD_PARTY.md)。

这是非官方的爱好者项目，并非由任天堂制作或支持。Nintendo 3DS 是任天堂的商标。使用风险自负，请做好备份。
