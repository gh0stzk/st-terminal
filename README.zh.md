# st-terminal 中文说明

> 英文版: [README.md](README.md) · 本文档为中文说明。

美观、优雅、极速且功能完整的终端模拟器。

![Shot-2025-05-01-102324](https://github.com/user-attachments/assets/d4f322e2-405d-4111-a395-f469cd2ddc9f)

本项目完全基于 [St-Graphics](https://github.com/sergei-grechanik/st-graphics),具体是其 [graphics-with-patches](https://github.com/sergei-grechanik/st-graphics/tree/graphics-with-patches) 分支。

移除的补丁: Alpha、External pipe。

### 本配置包含的补丁

- [Kitty 图形协议](https://github.com/sergei-grechanik/st-graphics) - 终端里显示图片,就像 kitty、就像现代终端模拟器一样。
- [Boxdraw](https://st.suckless.org/patches/boxdraw)
- [支持信号重载的 Xresources](https://st.suckless.org/patches/xresources-with-reload-signal/) - 通过 Xresources 和 USR1 信号配置 st。
- [Alpha](https://st.suckless.org/patches/alpha/) - 允许用户修改背景透明度。
- [Scrollback](https://st.suckless.org/patches/scrollback)
- [宽字形支持](https://st.suckless.org/patches/glyph_wide_support/) - 修复宽字形被截断的问题。
- [连字](https://st.suckless.org/patches/ligatures) - 正确绘制连字。
- [Appsync](https://st.suckless.org/patches/sync/) - 更好的绘制时机,减少闪烁/撕裂,提升动画流畅度。
- [闪烁光标](https://st.suckless.org/patches/blinking_cursor/) - 允许使用闪烁光标。
- [Desktop entry](https://st.suckless.org/patches/desktopentry/) - 可以在图形菜单中找到 st 并以漂亮的图标显示。
- [拖放](https://st.suckless.org/patches/drag-n-drop/) - 为 st 增加 [XDND 拖放](https://www.freedesktop.org/wiki/Specifications/XDND/)支持。
- [动态光标颜色](https://st.suckless.org/patches/dynamic-cursor-color/) - 光标与其下方字符交换颜色(类似 alacritty)。
- [Bold is not bright](https://st.suckless.org/patches/bold-is-not-bright/) - 粗体文本只渲染为粗体,不影响颜色。
- [swap mouse](https://st.suckless.org/patches/swapmouse/) - 当运行的程序订阅鼠标事件时(如 ranger、yazi、fzf),鼠标指针变为全局默认形状。
- [Unfocused-cursor](https://st.suckless.org/patches/unfocused_cursor/) - 窗口失去焦点时去掉描边矩形,使光标不可见。
- [AnyGeometry](https://st.suckless.org/patches/anygeometry/) - 允许以像素而不是字符格设置 st 的宽高。
- [远程/容器感知](#远程容器感知) - shell 被检测到处于容器或远程主机(ssh、telnet、mosh 等)内时,主题切换到第二套调色板。

### 远程/容器感知

![远程/容器感知演示](docs/awareness.gif)

基于 [ptyxis](https://gitlab.gnome.org/chergert/ptyxis) 的进程 leader 检测机制。st 会定期检查其 shell 子进程的进程树:

- **前台进程**(`tcgetpgrp`)的 `/proc/<pid>/exe` basename 与远程/容器工具表(`ssh`、`rlogin`、`scp`、`sftp`、`slogin`、`telnet`、`mosh`、`docker`、`podman`、`toolbox`、`flatpak`)匹配;
- 否则扫描 st 之下的**整棵进程树**:每个后代进程的 exe 名与同一张表匹配,并检查 `/proc/<pid>/environ` 中的 `SSH_CONNECTION`/`SSH_CLIENT`/`SSH_TTY`(远程)和 `container=`(容器,由 podman/docker 工具设置)。

两者同时存在时远程优先于容器(ssh 进主机、主机里再开容器)。检测是**唤醒驱动**的:主循环每次唤醒(shell 输出、X 事件)都会重新检测进程树,去抖 `remote_poll`(0.05 秒);空闲时由 `remote_poll_max`(0.2 秒)的安全网唤醒兜底。因此调色板在任何终端活动后约 50ms 内翻转,最晚不超过 200ms。检测到类型变化时,st 在 `colorname[]`(本地)与 `remotecolorname[]`(远程)两套调色板之间切换并重绘。检测仅在 Linux(`/proc`)下工作;其他系统始终使用本地调色板。

默认情况下(`config.def.h` 中 `remote_invert = 0`)自定义远程调色板(`remotecolorname[]` / `st.remote-*` Xresources)作为首选项按原值使用。设为 `remote_invert = 1` 则改用本地主题的**高对比负片**:每个解析后的颜色都被反转,因此任何本地配色方案都会自动得到一个对比的远程主题(黑底 → 浅灰底,…)。

#### 远程/容器主题配置

所有开关都在 `config.def.h` 中(复制为 `config.h` 修改,或保留默认值):

| 参数 | 默认值 | 含义 |
|---|---|---|
| `remotecolors` | `1` | `0` = 永不切换调色板(功能关闭) |
| `remote_invert` | `0` | `0` = 使用自定义远程调色板(`remotecolorname[]` / `st.remote-*`)原值(首选/默认);`1` = 远程主题自动取本地调色板的高对比负片 |
| `remote_poll` | `0.05` | 循环唤醒时的检测去抖间隔,秒 |
| `remote_poll_max` | `0.2` | 空闲时的安全网轮询间隔,秒 |
| `remotecolorname[]` | (256 项) | 自定义远程调色板,默认首选项(`remote_invert = 0`) |

固定远程调色板也可以通过 Xresources 设置,与本地的一一对应:

```
! ~/.Xresources
st.remote-background:  #242a45
st.remote-foreground:  #d0d6f8
st.remote-color0:      #12141f
st.remote-color1:      #c94f4f
...
st.remote-color255:    #d6d6e4
```

(`st.remote-colorN` 或 `*.remote-colorN`,以及 `st.remote-foreground`、`st.remote-background`、`st.remote-cursorColor`、`st.remote-reverse-cursor`。)

`remote_invert = 0`(默认)时自定义远程调色板(`remotecolorname[]` / `st.remote-colorN`)作为首选项按原值使用,只需在 `config.def.h` 或 Xresources 中配置即可。显式配置的 `st.remote-*` Xresources 颜色**始终优先**,即使 `remote_invert = 1` 也会覆盖自动反相。设为 `remote_invert = 1`(且未显式配置 `st.remote-*`)时则**完全不需要配置远程调色板** —— st 会改为反转你*当前*本地调色板的每一个颜色来构建远程主题。`SIGUSR1` 重载会保持当前激活的调色板不被打回。

> 注意:`config.h` 是用户自己的生成文件,不随 git 更新。更新已有源码树后请执行 `cp config.def.h config.h && make`(或把旧 `config.h` 中的 `remote_invert` 改为 `0`),新的默认值才会生效。

一次完整的 `/proc` 扫描约 0.2ms/35 个进程(300 进程桌面上约 1.6ms),因此 10Hz 的安全网轮询在桌面上远低于 1% CPU。想更快检测就调小 `remote_poll_max`,想省电量就调大。

#### 推荐配色组合

- **冷蓝本地 + 暖棕远程（最不容易敲错机器）**：本地用 Nord 或 Tokyo Night，远程用 Gruvbox Dark（底色偏 `#282828` / `#1d2021`，切换 SSH 时视觉跳跃最大）。
- **深紫灰远程 + 极简冷色本地**：本地用 Nord，远程用 Dracula 或 Catppuccin Mocha（高对比粉/青/绿在 `#282a36` 上很跳，适合一眼分辨输出）。
- **低疲劳长时间值守**：本地用 Rose Pine 或 Catppuccin Mocha，远程用 Gruvbox Dark（整体明度压得更稳，比纯高饱和主题更耐看）。


#### 配色数据

以下是各主题的 Xresources 配色块（16 个 ANSI 颜色 + 前景色/背景色/光标色）。用于**本地**主题时直接使用这些键名；用于**远程**主题时把 `st.colorN` 换成 `st.remote-colorN`，把 `st.foreground` / `st.background` / `st.cursorColor` 换成 `st.remote-foreground` / `st.remote-background` / `st.remote-cursorColor`。

##### Nord

```xresources
! fg #d8dee9  bg #2e3440  cursor #d8dee9
st.color0:  #3b4252
st.color1:  #bf616a
st.color2:  #a3be8c
st.color3:  #ebcb8b
st.color4:  #81a1c1
st.color5:  #b48ead
st.color6:  #88c0d0
st.color7:  #e5e9f0
st.color8:  #4c566a
st.color9:  #bf616a
st.color10:  #a3be8c
st.color11:  #ebcb8b
st.color12:  #81a1c1
st.color13:  #b48ead
st.color14:  #8fbcbb
st.color15:  #eceff4
st.foreground:   #d8dee9
st.background:   #2e3440
st.cursorColor:  #d8dee9
```

##### Tokyo Night

```xresources
! fg #c0caf5  bg #1a1b26  cursor #c0caf5
st.color0:  #15161e
st.color1:  #f7768e
st.color2:  #9ece6a
st.color3:  #e0af68
st.color4:  #7aa2f7
st.color5:  #bb9af7
st.color6:  #7dcfff
st.color7:  #a9b1d6
st.color8:  #414868
st.color9:  #f7768e
st.color10:  #9ece6a
st.color11:  #e0af68
st.color12:  #7aa2f7
st.color13:  #bb9af7
st.color14:  #7dcfff
st.color15:  #c0caf5
st.foreground:   #c0caf5
st.background:   #1a1b26
st.cursorColor:  #c0caf5
```

##### Gruvbox Dark

```xresources
! fg #ebdbb2  bg #282828  cursor #ebdbb2
st.color0:  #282828
st.color1:  #cc241d
st.color2:  #98971a
st.color3:  #d79921
st.color4:  #458588
st.color5:  #b16286
st.color6:  #689d6a
st.color7:  #a89984
st.color8:  #928374
st.color9:  #fb4934
st.color10:  #b8bb26
st.color11:  #fabd2f
st.color12:  #83a598
st.color13:  #d3869b
st.color14:  #8ec07c
st.color15:  #ebdbb2
st.foreground:   #ebdbb2
st.background:   #282828
st.cursorColor:  #ebdbb2
```

##### Dracula

```xresources
! fg #f8f8f2  bg #282a36  cursor #f8f8f2
st.color0:  #21222c
st.color1:  #ff5555
st.color2:  #50fa7b
st.color3:  #f1fa8c
st.color4:  #bd93f9
st.color5:  #ff79c6
st.color6:  #8be9fd
st.color7:  #f8f8f2
st.color8:  #6272a4
st.color9:  #ff6e6e
st.color10:  #69ff94
st.color11:  #ffffa5
st.color12:  #d6acff
st.color13:  #ff92df
st.color14:  #a4ffff
st.color15:  #ffffff
st.foreground:   #f8f8f2
st.background:   #282a36
st.cursorColor:  #f8f8f2
```

##### Catppuccin Mocha

```xresources
! fg #cdd6f4  bg #1e1e2e  cursor #f5e0dc
st.color0:  #45475a
st.color1:  #f38ba8
st.color2:  #a6e3a1
st.color3:  #f9e2af
st.color4:  #89b4fa
st.color5:  #f5c2e7
st.color6:  #94e2d5
st.color7:  #bac2de
st.color8:  #585b70
st.color9:  #f38ba8
st.color10:  #a6e3a1
st.color11:  #f9e2af
st.color12:  #89b4fa
st.color13:  #f5c2e7
st.color14:  #94e2d5
st.color15:  #a6adc8
st.foreground:   #cdd6f4
st.background:   #1e1e2e
st.cursorColor:  #f5e0dc
```

##### Rose Pine

```xresources
! fg #e0def4  bg #191724  cursor #e0def4
st.color0:  #26233a
st.color1:  #eb6f92
st.color2:  #31748f
st.color3:  #f6c177
st.color4:  #9ccfd8
st.color5:  #c4a7e7
st.color6:  #ebbcba
st.color7:  #e0def4
st.color8:  #6e6a86
st.color9:  #eb6f92
st.color10:  #31748f
st.color11:  #f6c177
st.color12:  #9ccfd8
st.color13:  #c4a7e7
st.color14:  #ebbcba
st.color15:  #e0def4
st.foreground:   #e0def4
st.background:   #191724
st.cursorColor:  #e0def4
```

### 图形实现中包含的补丁与改动

本 fork 还包含一些本身不属于图形、但很难从图形实现中剥离的补丁和特性:
- [Anysize](https://st.suckless.org/patches/anysize/) - 该补丁已应用且默认开启。想要"传统"的 anysize 行为(不居中),把 `config.h` 中的 `anysize_halign` 和 `anysize_valign` 设为 0。
- 若干 XTWINOPS 控制序列,用于查询图片显示有时需要的信息(如像素单位下的 cell 尺寸)。
- 装饰(下划线)颜色与样式支持。decoration 颜色被用来在 Unicode 占位符中指定 placement id,所以很难把它们分开。下划线行为与上游 st 不同:画在文字后面,粗细随字体大小变化。不喜欢的话可以改 `x.c` 中 `xdrawglyphfontspecs` 的代码。

### 默认快捷键<br>

<pre>
(缩放)
alt  + comma            放大 <br>
alt  + .                缩小 <br>
alt  + g                重置缩放<br>
</pre>

### 安装

可能需要先装依赖。

```txt
# Void
xbps-install libXft-devel libX11-devel harfbuzz-devel libXext-devel libXrender-devel libXinerama-devel gd-devel

# Debian (ubuntu 应该也一样)
apt install build-essential libxft-dev libharfbuzz-dev libgd-dev

# Nix
nix develop github:siduck/st

# Arch
pacman -S gd

# Fedora (或红帽系)
dnf install gd-devel libXft-devel

# SUSE (或 openSUSE)
zypper in -t pattern devel_basis
zypper in gd-devel libXft-devel harfbuzz-devel

# 安装 font-symbola 和 libXft-bgra
```

两种方式:

1. 通过 Pacman,添加作者仓库。(Arch Linux)

打开 /etc/pacman.conf,在末尾加上仓库:

```ini
[gh0stzk-dotfiles]
SigLevel = Optional TrustAll
Server = http://gh0stzk.github.io/pkgs/x86_64
```
更新仓库 `sudo pacman -Syy`,然后 `sudo pacman -S st-gh0stzk` 安装。

2. 自己编译(所有发行版)

```bash
git clone https://github.com/gh0stzk/st-terminal.git
cd st-terminal
make

# 或直接安装到系统

sudo make install
```
### 应用你自己的配色方案和字体

默认是 Catppuccin Mocha 配色方案和 JetBrainsMono Nerd Font 字体,但可以按需修改:

```bash
# 把本仓库的 Xresources 文件复制到你想要的目录(比如 HOME)
# 按喜好编辑
# 然后重载配置

xrdb -merge pathToXresourcesFile && killall -USR1 st
```

来自 [siduck](https://github.com/siduck/st) 仓库:

## 与其他终端的内存占用对比和速度测试

<img src="https://raw.githubusercontent.com/siduck/dotfiles/all/rice%20flex/terminal_ramUsage.jpg"> <br><br>
<img src="https://raw.githubusercontent.com/siduck/dotfiles/all/rice%20flex/speedTest.png"> <br><br>
<img src="https://raw.githubusercontent.com/siduck/dotfiles/all/rice%20flex/speedTest1.png"> <br>

(注:这个基准测试是在一台 Pentium CPU 的低端机器上做的,速度结果可能有所出入。)