# FeatherPad password-protected files

FeatherPad can save a password-protected copy of a document as a `.fpadenc` file and reopen it through **File → Open**. The extension stands for **FeatherPad encrypted**. FeatherPad checks the file's internal `FPADENC` signature and format version before the regular text loader runs. An encrypted file still opens with a password prompt if its extension is renamed.

## Files changed

| File | Change |
| --- | --- |
| `featherpad/filecrypto.h` | Declares header detection, encryption and decryption functions, and the encrypted file size limit. |
| `featherpad/filecrypto.cpp` | Implements the version 1 file format using libsodium. It derives a key from the password and a random salt with Argon2id, then encrypts and authenticates the text with XChaCha20-Poly1305 and a random nonce. |
| `featherpad/fp.ui` | Adds the **Save Encrypted As…** action to the **File** menu. |
| `featherpad/fpwin.h` | Declares the encrypted save and open handlers and the helper used to label decrypted tabs. |
| `featherpad/fpwin.cpp` | Connects the menu action, asks for and confirms the save password, and writes the encrypted copy with `QSaveFile`. The open handler detects the encrypted header before the non-text check, prompts for the password, and opens an editable copy after authentication succeeds. The tab and window use the encrypted filename as a display label. |
| `featherpad/textedit.h` | Stores the decrypted copy's display name separately from its save path. This preserves the filename when editing or switching tabs and keeps ordinary saves and autosave from automatically writing plaintext back to the encrypted source. |
| `featherpad/CMakeLists.txt` | Compiles `filecrypto.cpp`, finds libsodium through `pkg-config`, and links the FeatherPad executable against it. |
| `Dockerfile` | Adds `libsodium-dev` to the Debian build image's dependencies. |



Fixed the **Non-text file(s) not opened!** warning.  Fixed the **Untitled** label on decrypted tabs.

| File | Change |
| --- | --- |
| `featherpad/filecrypto.h` | Declares the encrypted-header check and exposes the file size limit. |
| `featherpad/filecrypto.cpp` | Implements the header check and uses the shared size limit in encryption and decryption. |
| | `featherpad/fpwin.h` | Declares the `openEncryptedFile()` handler. |
| | `featherpad/fpwin.cpp` | Checks for encryption before the regular text loader runs, prompts for the password, and opens an editable copy after decryption succeeds. |
| `featherpad/textedit.h` | Stores the encrypted filename as a display label separate from the editor's save path. |
| | `featherpad/fpwin.h` | Declares the helper that picks the display name for a tab without a save path. |
| | `featherpad/fpwin.cpp` | Shows the encrypted filename in the tab, window title, and side pane, including after edits or tab switches. |

## Rebuild on the Debian VM

Run the following steps from the FeatherPad repository root, `~/FeatherPad` on the project VM.

1. Install the build dependencies if needed. This checkout requires Qt 6.5 or newer. The encryption feature adds `libsodium-dev`.

   ```bash
   sudo apt update
   sudo apt install build-essential cmake pkg-config libx11-dev libxext-dev \
     qt6-base-dev qt6-base-dev-tools qt6-svg-dev libhunspell-dev libsodium-dev
   ```

2. Configure and build. The VM completed the rebuild with one job after the parallel build stalled. Keep the existing `build` directory to reuse compiled files.

   ```bash
   cmake -S . -B build
   cmake --build build --parallel 1
   ```

3. Launch the rebuilt executable from the VM desktop terminal or an SSH session with X11 forwarding. A separate D-Bus session keeps an older FeatherPad instance from receiving the launch.

   ```bash
   dbus-run-session -- ./build/featherpad/featherpad
   ```

## Save and reopen an encrypted document

1. Enter sample text and choose **File → Save Encrypted As…**.
2. Save it as `demo.fpadenc`, then enter and confirm the password.
3. Choose **File → Open**, select `demo.fpadenc`, and enter the same password.
4. Confirm the original text appears and the tab shows **demo.fpadenc**. If you edit the decrypted copy, use **Save Encrypted As…** again to save with encryption. Regular **Save** or **Save As** can create a plaintext file.

The Debian VM successfully built the app, reopened `demo.fpadenc`, and displayed its filename in the tab after the title fix.
