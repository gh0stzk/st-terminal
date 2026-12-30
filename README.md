# st-terminal
Beautiful, elegant, super fast and functional terminal emulator

🇨🇳 中文说明: [README.zh.md](README.zh.md)

![Shot-2025-05-01-102324](https://github.com/user-attachments/assets/d4f322e2-405d-4111-a395-f469cd2ddc9f)

My build is based entirely on [St-Graphics](https://github.com/sergei-grechanik/st-graphics). Specifically, on the [graphics-with-patches](https://github.com/sergei-grechanik/st-graphics/tree/graphics-with-patches) branch.

Patches removed: Alpha, External pipe.

### Patches included in this setup

- [Kitty graphics protocol](https://github.com/sergei-grechanik/st-graphics) - Images in your terminal, just like kitty, just like a modern terminal emulator.
- [Boxdraw](https://st.suckless.org/patches/boxdraw)
- [xresources with signal reloading](https://st.suckless.org/patches/xresources-with-reload-signal/) - Configure st via Xresources and signal reloading.
- [Alpha](https://st.suckless.org/patches/alpha/) - allows users to change the opacity of the background.
- [Scrollback](https://st.suckless.org/patches/scrollback)
- [Wide glyph support](https://st.suckless.org/patches/glyph_wide_support/) - Fixes wide glyphs truncation
- [Ligatures](https://st.suckless.org/patches/ligatures) - Proper drawing of ligatures.
- [Appsync](https://st.suckless.org/patches/sync/) - Better draw timing to reduce flicker/tearing and improve animation smoothness.
- [Blinking cursor](https://st.suckless.org/patches/blinking_cursor/) - Allows the use of a blinking cursor.
- [Desktop entry](https://st.suckless.org/patches/desktopentry/) - This enables to find st in a graphical menu and to display it with a nice icon.
- [Drag n drop](https://st.suckless.org/patches/drag-n-drop/) - This patch adds [XDND Drag-and-Drop](https://www.freedesktop.org/wiki/Specifications/XDND/) support for st.
- [Dynamic cursor color](https://st.suckless.org/patches/dynamic-cursor-color/) - Swaps the colors of your cursor and the character you're currently on (much like alacritty).
- [Bold is not bright](https://st.suckless.org/patches/bold-is-not-bright/) - This patch makes bold text rendered simply as bold, leaving the color unaffected.
- [swap mouse](https://st.suckless.org/patches/swapmouse/) - This patch changes the mouse shape to the global default when the running program subscribes for mouse events, for instance, in programs like ranger, yazi and fzf.
- [Unfocused-cursor](https://st.suckless.org/patches/unfocused_cursor/) - Removes the outlined rectangle, making the cursor invisible when the window is unfocused.
- [AnyGeometry](https://st.suckless.org/patches/anygeometry/) - This patch allows you to set st's width and height as pixels instead of cells
- [Remote/container awareness](#remotecontainer-awareness) - The theme switches to a second palette when the shell is detected inside a container or on a remote host (ssh, telnet, mosh, ...) — [中文](README.zh.md)

### Remote/container awareness

Modeled on [ptyxis](https://gitlab.gnome.org/chergert/ptyxis)' process-leader detection. st periodically inspects the process tree of its shell child:

- the basename of `/proc/<pid>/exe` of the **foreground process** (`tcgetpgrp`) is matched against a table of remote/container tools (`ssh`, `rlogin`, `scp`, `sftp`, `slogin`, `telnet`, `mosh`, `docker`, `podman`, `toolbox`, `flatpak`);
- otherwise the **whole tree** below st is scanned: every descendant's exe name is matched against the same table, and `/proc/<pid>/environ` is checked for `SSH_CONNECTION`/`SSH_CLIENT`/`SSH_TTY` (remote) and `container=` (container, as set by podman/docker tooling).

Remote wins over container when both are present (ssh into a host, then a container on it). Detection is event-driven: every main-loop wake (shell output, X events) re-detects the process tree, debounced at `remote_poll` (0.05s); a safety-net wake every `remote_poll_max` (0.2s) covers the idle case, so the palette flips within ~50ms of any terminal activity and never later than ~200ms. When the detected kind changes, st swaps between the `colorname[]` (local) and `remotecolorname[]` (remote) palettes and redraws. Detection is Linux-only (`/proc`); on other systems the local palette is always used.

By default (`remote_invert = 0` in `config.def.h`) the custom remote palette (`remotecolorname[]` / `st.remote-*` Xresources) is the preferred remote theme and is used verbatim. Set `remote_invert = 1` to instead use a **high-contrast negative** of the local palette: every resolved color is inverted, so any local colorscheme automatically gets a contrasting remote theme (black bg → light gray, ...).

#### Remote/container theme configuration

All knobs live in `config.def.h` (copy to `config.h` and edit, or leave the defaults):

| knob | default | meaning |
|---|---|---|
| `remotecolors` | `1` | `0` = never switch palettes (feature off) |
| `remote_invert` | `0` | `0` = use the custom remote palette (`remotecolorname[]` / `st.remote-*`) verbatim (preferred/default); `1` = the remote theme is the auto-generated high-contrast negative of your local palette |
| `remote_poll` | `0.05` | detection debounce when the loop wakes, seconds |
| `remote_poll_max` | `0.2` | safety-net poll for the idle case, seconds |
| `remotecolorname[]` | (256 entries) | the custom remote palette, preferred by default (`remote_invert = 0`) |

The fixed remote palette is also settable through Xresources, mirroring the local ones:

```
! ~/.Xresources
st.remote-background:  #242a45
st.remote-foreground:  #d0d6f8
st.remote-color0:      #12141f
st.remote-color1:      #c94f4f
...
st.remote-color255:    #d6d6e4
```

(`st.remote-colorN` or `*.remote-colorN`, plus `st.remote-foreground`, `st.remote-background`, `st.remote-cursorColor`, `st.remote-reverse-cursor`.)

With `remote_invert = 0` (the default) the custom remote palette (`remotecolorname[]` / `st.remote-colorN`) takes priority and is used verbatim. You only need to configure it in `config.def.h` or Xresources. If you set `remote_invert = 1`, no remote palette configuration is needed — st inverts every color of your *current* local palette to build the remote one instead. `SIGUSR1` reloads keep whichever palette is currently active.

A full `/proc` scan costs ~0.2 ms per 35 processes (~1.6 ms on a 300-process desktop), so the safety-net poll at 10 Hz is well under 1% CPU. Lower `remote_poll_max` for faster idle detection, raise it to save battery.

#### Recommended palette pairings

- **Cool blue local + warm brown remote (hardest to mix up hosts):** use Nord or Tokyo Night locally and Gruvbox Dark remotely (background around `#282828` / `#1d2021`); this gives the largest visual jump when switching to SSH.
- **Deep purple-gray remote + minimalist cool local:** use Nord locally and Dracula or Catppuccin Mocha remotely (the high-contrast pink/cyan/green on `#282a36` stands out, making output easy to distinguish at a glance).
- **Low-fatigue long sessions:** use Rose Pine or Catppuccin Mocha locally and Gruvbox Dark remotely (overall brightness is steadier and easier on the eyes than pure high-saturation themes).

### Patches and changes that are included in the graphics implementation

This fork includes some patches and features that are not graphics-related
per se, but are hard to disentangle from the graphics implementation:
- [Anysize](https://st.suckless.org/patches/anysize/) - this patch is applied
  and on by default. If you want the "expected" anysize behavior (no centering),
  set `anysize_halign` and `anysize_valign` to zero in `config.h`.
- Support for several XTWINOPS control sequences to query information that is
  sometimes required for image display (like cell size in pixels).
- Support for decoration (underline) color and style. The decoration color is
  used to specify the placement id in Unicode placeholders, so it's hard to make
  them separate. The behavior of the underline is different from the upstream
  st: it's drawn behind the text and the thickness depends on the font size. You
  may need to tweak the code in `xdrawglyphfontspecs` in `x.c` if you don't like
  it.

### Default Keybindings<br>

<pre>
(Zoom)
alt  + comma            Zoom in <br>
alt  + .                Zoom out <br>
alt  + g                Reset Zoom<br>
</pre>

### Installation

You may need these dependencies first.

```txt
# Void
xbps-install libXft-devel libX11-devel harfbuzz-devel libXext-devel libXrender-devel libXinerama-devel gd-devel

# Debian (and ubuntu probably)
apt install build-essential libxft-dev libharfbuzz-dev libgd-dev

# Nix
nix develop github:siduck/st

# Arch
pacman -S gd

# Fedora (or Red-Hat based)
dnf install gd-devel libXft-devel

# SUSE (or openSUSE)
zypper in -t pattern devel_basis
zypper in gd-devel libXft-devel harfbuzz-devel

# Install font-symbola and libXft-bgra
```

There are two ways to do this.

1. Via Pacman, adding my repository. (Arch Linux)

Open /etc/pacman.conf and add my repo at the end:

```ini
[gh0stzk-dotfiles]
SigLevel = Optional TrustAll
Server = http://gh0stzk.github.io/pkgs/x86_64
```
Update the repositories, `sudo pacman -Syy` and now you can install it with `sudo pacman -S st-gh0stzk`

2. Compiling yourself (all distros)

```bash
git clone https://github.com/gh0stzk/st-terminal.git
cd st-terminal
make

# or Install on your system directly

sudo make install
```
### Apply your own colorscheme and font.

By default, the terminal comes with the Catppuccin Mocha colorscheme and the JetBrainsMono Nerd Font font, but you can change it to your preferences:

```bash
# Copy the Xresources file from this repository, and paste it into your HOME or wherever you want
# Edit it to your liking
# Now reload the config.

xrdb -merge pathToXresourcesFile && killall -USR1 st
```

From [siduck](https://github.com/siduck/st) repo:

## Ram usage comparison with other terminals and speed test

<img src="https://raw.githubusercontent.com/siduck/dotfiles/all/rice%20flex/terminal_ramUsage.jpg"> <br><br>
<img src="https://raw.githubusercontent.com/siduck/dotfiles/all/rice%20flex/speedTest.png"> <br><br>
<img src="https://raw.githubusercontent.com/siduck/dotfiles/all/rice%20flex/speedTest1.png"> <br>

( note : This benchmark was done on my low-end machine which has a pentium cpu so the speed results might vary )
