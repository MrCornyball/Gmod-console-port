# Testing the native PS4 diagnostic package

This is a developer test build, not a Garry's Mod release.

## Install

1. Download the \`GMod-PS4-Graphics-Input-Test\` artifact ZIP from the successful GitHub Actions run.
2. Extract the ZIP to obtain \`GMod-PS4-Graphics-Input-Test.pkg\`.
3. Transfer the PKG to the console using your existing FTP setup. Put it in \`/data/pkg/\` (create the folder if it does not exist).
4. On the PS4, open GoldHEN Debug Settings, then Game, then Package Installer. Select the graphics/input test PKG.
5. Launch **GMod PS4 Graphics and Input Test** from the PS4 home screen.

## Expected result

The app should display a dark status screen with:
- DualShock 4 connection status.
- Left and right stick position bars.
- L2 and R2 analog trigger bars.
- Indicators for Cross, Circle, Square, Triangle, L1, R1, Options, and the touchpad button.

Move both sticks, squeeze the triggers, and press the listed buttons. The bars and indicators should respond. This checks the VideoOut framebuffer path and controller polling together.

## If it does not work

- If the app does not appear in Package Installer, verify the FTP transfer completed and the file has a \`.pkg\` extension.
- If installation fails, record the exact GoldHEN/Package Installer error.
- If it installs but shows a black screen or closes, report that behavior and whether the controller light is on.
- Do not treat a successful package installation as proof that the game runtime is ported.
