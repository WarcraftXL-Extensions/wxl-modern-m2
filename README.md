# wxl-modern-m2

A [WarcraftXL](https://github.com/WarcraftXL/wxl-core) extension that loads models (M2) authored for newer versions of the game natively, without converting them: it reads the newer file and fills the client's own model runtime with it. Around that it carries per-tier level-of-detail skins for distant placements, wide submesh starts, retail character models and items, model physics and a wind field.

Build: `./build.sh --sdk <SDK prefix>` (add `--test` to run the tests under wine).

Documentation: `wxl_docs/extensions/wxl-modern-m2/` in the WarcraftXL documentation.
