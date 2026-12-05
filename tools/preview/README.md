# Native pixel preview tool

Run from the repository root with `bash tools/preview/build.sh`. Requires GCC, clang with wasm32 target and wasm-ld, Node.js and Python 3. No Emscripten, browser CDN or personal photo needed. It writes `dist/pocket-studio-preview.html`, an offline self-contained HTML. Use Chrome/Edge/Firefox and tap play to unlock browser audio.

The exact same source/ui.c, source/studio.c and include/font.h as the CIA are compiled for a freestanding WASM target. bridge.c maps pointer gestures to the real UI. The tiny shim implements only the libc functions the C renderer requires; extend the format specifiers carefully if the renderer changes. Host fixtures are compared against WASM byte-for-byte for 100 framebuffers: five themes, ten views (SEQ/XOX/TIM/CFG/KEYS/drum/ROLL 1/2/4/tools), both screens. Node also checks grayscale, PCM signal, gestures and undo/redo.

Raw mode is the authoritative pixel output. Photo look uses only numeric palette samples from the user's original 3DS XL photo, different for the two screens, and applies to Dark only. It is an appearance approximation, not a color calibration. Do not upload personal hardware photographs to the public repository. Preserve integer 1x/2x sizes. The browser does not emulate ARM CPU/DSP timing, battery, viewing angles or actual stylus accuracy.

For each release: run portable tests, build exact pixel preview, compare framebuffers, compile ARM, package/validate CIA, release both CIA and HTML. Test the actual old 3DS XL and New 3DS XL before claiming hardware performance. Prior HTML experiments remain useful for feature ideas but are not native feature-completion evidence.
