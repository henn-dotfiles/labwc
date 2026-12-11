# labwc master (henn)

This is upstream [labwc](https://github.com/labwc/labwc) master with local
patches, built against the [henn-dotfiles/wlroots](https://github.com/henn-dotfiles/wlroots)
fork (wlroots master, 0.21.0-dev). Each patch lives on its own `henn/<name>`
branch, and `henn/main` merges all of them on top of upstream master. Most
branches build on `henn/per-output-workspaces`.

| Branch | Patch |
|---|---|
| `henn/wlroots-0.21` | Build against wlroots 0.21 |
| `henn/per-output-workspaces` | `<desktops perOutput="yes">`: every output shows its own workspace |
| `henn/foreign-toplevel-workspace` | foreign-toplevel reports outputs only for views on a shown workspace |
| `henn/dynamic-workspaces` | ext-workspace clients can add and remove workspaces |
| `henn/toplevel-workspace-drop` | `zhenn_toplevel_workspace_manager_v1`: panels move views to workspaces |
| `henn/snap-layouts` | Panels snap views to `@snap:x,y,w,h` regions; interactive moves are reported |
| `henn/evacuate-keep-shown` | An output's evacuated workspaces don't replace the workspace shown elsewhere |
| `henn/virtual-output-modes` | `zhenn_virtual_output_manager_v1`: give virtual (headless) outputs modes |
| `henn/output-mirror` | `zhenn_output_mirror_manager_v1`: mirror an output on another, natively |
| `henn/background-effect` | Advertise ext-background-effect-v1, without blur |
| `henn/custom-mode-heads` | Output management doesn't report outputs with a custom mode as disabled |

`henn/configure-timeout-resync` (re-apply the layout after a late commit of
a timed-out configure) was dropped: upstream b78eb99c keeps the compositor
size for maximized, fullscreen and tiled views, which fixes the same bug.

## henn/wlroots-0.21

labwc master still targets wlroots 0.20. The port:

- `meson.build` and `subprojects/wlroots.wrap` ask for `wlroots-0.21`.
- The foreign-toplevel capture request is now the `capture_request` signal
  with a `*_request_event` struct.
- wlroots no longer creates output capture sources itself: the compositor
  must accept `capture_request` on the output capture manager. labwc accepts
  it with the raw output source, as wlroots did before. Without this, output
  screen sharing gets no source.
- `wlr_xdg_decoration_manager_v1_create()` takes a version. labwc uses 2,
  which only drops the error for a decoration created after a buffer.

## henn/per-output-workspaces

With `perOutput="yes"` every output keeps its own shown workspace, switching
affects only the focused output, and workspaces return to their output when
it reconnects. Upstream now sets the xdg-shell suspended state when switching
workspaces; this branch does the same for per-output switches (views on a
workspace not shown on any output are suspended).

## henn/output-mirror

`zhenn_output_mirror_manager_v1` mirrors one output (the source) on another
(the target). The target leaves the layout, so windows, panels and the
pointer stay on the other outputs, and its `wl_output` goes away. A scene
output renders the source's layout box on it, scaled to fit with black bars.
The `output-mirror` script in the dotfiles uses it.

- The scene output is passive (views keep the source's scale and frame
  timing) and clipped to the source's box (the bars never show what lies
  next to it, also when locked). The pointer is drawn through a mirror
  output cursor. These need the wlroots branches `henn/cursor-mirror`,
  `henn/scene-passive-output` and `henn/scene-output-clip`.
- The mirror refits on layout changes and stops when the source goes away.
- Output management reports the target with its old position and scale. An
  apply that leaves those unchanged keeps the mirror; any other change to
  the target stops it first. Stopping restores position and scale.

## Build

```sh
export PKG_CONFIG_PATH=/opt/henn/lib/pkgconfig:/opt/henn/share/pkgconfig
meson setup build --prefix=/opt/henn --buildtype=release \
  -Dpkg_config_path=$PKG_CONFIG_PATH -Dc_link_args=-Wl,-rpath,/opt/henn/lib \
  --wrap-mode=nofallback
ninja -C build
sudo ninja -C build install
```

The [henn-dotfiles/desktop](https://github.com/henn-dotfiles/desktop)
installer does this, after building wlroots and its newer dependencies.

## Updating

```sh
git fetch origin
git rebase --rebase-merges --update-refs --onto origin/master <old-base> henn/main
```

## henn/background-effect

`dms doctor` warns when the compositor lacks ext-background-effect-v1. labwc
has no blur renderer, so the patch creates the global with no capabilities:
clients can set a blur region, and it has no effect.
