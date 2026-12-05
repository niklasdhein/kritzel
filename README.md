# Kritzel

![Kritzel](docs/screenshot.png)

Write with the pen, and the words are typed into whatever text field has
focus. Kritzel opens as a strip along the bottom of the screen, like an
on-screen keyboard. Lift the pen for a moment and what you wrote is read and
typed; the next word gets a space in front of it.

Recognition runs locally on the CPU with
[DE-HTR v2](https://huggingface.co/naeyn/de-htr-web-v2), a 10 MB model for
modern German handwriting (it reads English too). Nothing leaves the machine.

## Use

Run `kritzel` to open the strip, and run it again to close it, so it fits on a
single key binding:

```ini
# ~/.config/hypr/bindings.conf
bindd = SUPER ALT, K, Handwriting, exec, kritzel
```

The strip never takes keyboard focus, so you keep typing into the field you
were in. It is driven by pen or touch:

| Key | Does |
| --- | --- |
| ⌫ | Backspace (hold to repeat) |
| ↶ | Delete the last recognized word |
| ␣ | Space |
| ⏎ | Enter |
| ✓ | Insert what is written now, without waiting |
| ✕ | Close |

Write one line at a time: a word or a short phrase along the guide line.

`kritzel recognize <image> [--json]` reads one line of handwriting from an
image without opening a window.

## Build

Needs `qt6-base`, `qt6-declarative`, `qt6-wayland`, `layer-shell-qt`,
`onnxruntime-cpu` and `wtype`.

```sh
bin/fetch-model   # model into ~/.local/share/kritzel for running from the build tree
bin/build         # build/kritzel
bin/test
bin/install       # package with the model, into the app launcher
```

## License

MIT. The DE-HTR v2 model is Apache-2.0; its training-data attribution is in
`third_party/de-htr/NOTICE-training-data.md`.
