# Plain
Plain is a framework for application development implemented in C++. It is currently under development and not yet easy to use, but is used for development at CLAYWORK LLC.

New code follows the [coding conventions](CONVENTIONS.md).

## Canvas view for iOS
A UIKit view for drawing apps, separate from the rest of Plain. It shows an RGBA image with Metal and turns touches and Apple Pencil into strokes, pan, pinch and rotation. The image itself comes from a drawing library behind it. Requires iOS 17 or later.

The view can also draw a grid around every pixel and one around every tile over the image (`showsPixelGrid`, `showsTileGrid`, `tileWidth`, `tileHeight`). Both are off by default.

- `canvas/`: the part that does not depend on the OS (C++)
- `ios/`: the view, `PLAIOSCanvasView`. Swift can use it with `import PlainIOS`
- `ios/Example/`: an example app with SwiftUI, and its UI tests

When CMake targets iOS, only this view is built, as the static libraries `PlainIOS` and `PlainCanvas`.

```sh
# Tests of canvas/ (any OS)
cmake -S canvas -B build-canvas && cmake --build build-canvas && ctest --test-dir build-canvas

# Example app and UI tests (macOS)
cmake -S . -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphonesimulator \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0 -DPLA_IOS_EXAMPLE=ON
xcodebuild -project build-ios/Plain.xcodeproj -scheme PlainExample \
  -destination 'platform=iOS Simulator,name=iPad (A16)' CODE_SIGN_IDENTITY=- test
```
