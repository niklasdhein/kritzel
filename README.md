# Kritzel

![Kritzel](docs/screenshot.png)

Write with the pen, and the words are typed into whatever text field has
focus. Kritzel opens as a pad floating in the middle of the screen: drag it
anywhere by the bar on top, and resize it from the bottom right corner. It
remembers where you left it. Lift the pen for a moment and what you wrote is read and
typed; the next word gets a space in front of it.

Recognition runs locally on the CPU with
[DE-HTR v2](https://huggingface.co/naeyn/de-htr-web-v2), a 10 MB model for
modern German handwriting (it reads English too). Nothing leaves the machine.

## Install

On Omarchy or any Arch-based system with a Wayland compositor that supports
layer-shell (Hyprland, Sway, KDE …):

```sh
git clone https://github.com/niklasdhein/kritzel
cd kritzel/pkgbuild
makepkg -si
```

`makepkg` installs the dependencies, downloads the model, builds Kritzel and
installs it as the package `kritzel`, with an entry in the app launcher. To
update, `git pull` and run `makepkg -si` again; to remove it,
`sudo pacman -R kritzel`.

## Use

Run `kritzel` to open the pad, and run it again to close it, so it fits on a
single key binding:

```lua
-- ~/.config/hypr/bindings.lua
o.bind("SUPER + ALT + W", "Handwriting", "kritzel")
```

With a Hyprland config in the older `.conf` format:

```ini
# ~/.config/hypr/bindings.conf
bindd = SUPER ALT, W, Handwriting, exec, kritzel
```

### With the pen's side button

`kritzel pen` waits for the pen's lower side button and opens or closes the
pad with it (`--upper` for the upper button). Start it with the session:

```lua
-- ~/.config/hypr/autostart.lua
o.launch_on_start("kritzel pen")
```

or, in the `.conf` format, `exec-once = kritzel pen` in
`~/.config/hypr/autostart.conf`.

It reads only the pen's input device. The package installs a udev rule
(`70-kritzel-pen.rules`) that lets the logged-in user open pens and graphics
tablets, and nothing else: no need for the `input` group, which would expose
the keyboard too. The button still reaches the app under the pen as well, so
press it over the pad or an empty spot.

The pad never takes keyboard focus, so you keep typing into the field you
were in. It is driven by pen or touch:

| Key | Does |
| --- | --- |
| ⌫ | Backspace (hold to repeat) |
| ↶ | Delete the last recognized word |
| ␣ | Space |
| ⏎ | Enter |
| ✓ | Insert what is written now, without waiting |
| ✕ | Close (top right) |

Write one line at a time: a word or a short phrase along the guide line.

`kritzel recognize <image> [--json]` reads one line of handwriting from an
image without opening a window.

## Develop

Needs `qt6-base`, `qt6-declarative`, `qt6-wayland`, `layer-shell-qt`,
`onnxruntime-cpu` and `wtype`.

```sh
bin/fetch-model   # model into ~/.local/share/kritzel for running from the build tree
bin/build         # build/kritzel
bin/test
bin/install       # build and install the package, as in Install
```

## Credits

The code, the packaging and this README were written by
[Claude](https://claude.com/claude-code) (Claude Code, Anthropic), working
with Niklas Dhein, who came up with the idea, tested it with a pen and
decided what it should do.

## License

MIT. The DE-HTR v2 model is Apache-2.0; its training-data attribution is in
`third_party/de-htr/NOTICE-training-data.md`.
