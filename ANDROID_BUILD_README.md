# Paranormal — GitHub Actions Android build

This package preserves the supplied `Paranormal/` C++ source and adds an Android
build workflow. It targets **arm64-v8a** and requests **OpenGL ES 3.0**.

## Add it to GitHub

1. Extract this ZIP.
2. Open your `Game-Paranormal` repository.
3. Upload the extracted contents to the repository root. Keep the `.github`
   folder and its subfolders.
4. Commit the files to `main` (or `master`).

Do not upload this ZIP as a ZIP file inside the repository. Upload the extracted
folders and files.

## Build the APK

The workflow starts automatically after a push to `main` or `master`. You can
also run it manually:

1. Open the repository on GitHub.
2. Open **Actions**.
3. Select **Build Paranormal Android APK**.
4. Select **Run workflow**.
5. When it finishes successfully, open the run and download the
   `Paranormal-debug-arm64-v8a` artifact.

The artifact is a ZIP containing `app-debug.apk`. Extract it, then install the
APK on the phone.

## Important notes

- The workflow downloads the official SDL2 `release-2.32.8` source and uses its
  Android project/Java activity as the platform layer.
- The uploaded game source is compiled as C++17 and linked with SDL2 and
  OpenGL ES 3.
- This is a debug APK for testing, not a Play Store-signed release.
- The supplied ZIP contained C++ source/header files but no separate texture,
  model, or audio asset folders. If the game later needs external assets, add
  them to the project and configure Android asset packaging/loading.
- The workflow has been prepared from the source layout, but it has not been
  run on your GitHub repository. The first Actions run is the real compile
  check; any compiler errors will appear in its build log.
