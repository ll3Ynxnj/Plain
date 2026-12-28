# Example app: the canvas view in SwiftUI, with a UI test. Needs the Xcode
# generator. See the README for the commands.

enable_language(Swift)
find_package(XCTest REQUIRED)

set(CMAKE_Swift_LANGUAGE_VERSION 5)

add_executable(PlainExample MACOSX_BUNDLE
  DemoDocument.swift
  ExampleApp.swift
)
target_link_libraries(PlainExample PRIVATE PlainIOS)
set_target_properties(PlainExample PROPERTIES
  XCODE_GENERATE_SCHEME ON
  MACOSX_BUNDLE_BUNDLE_VERSION 1
  MACOSX_BUNDLE_SHORT_VERSION_STRING 1.0
  XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER jp.co.claywork.plain.example
  XCODE_ATTRIBUTE_GENERATE_INFOPLIST_FILE YES
  XCODE_ATTRIBUTE_INFOPLIST_KEY_UILaunchScreen_Generation YES
  XCODE_ATTRIBUTE_INFOPLIST_KEY_UIApplicationSceneManifest_Generation YES
  XCODE_ATTRIBUTE_INFOPLIST_KEY_UISupportedInterfaceOrientations_iPad
    "UIInterfaceOrientationPortrait UIInterfaceOrientationPortraitUpsideDown UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight"
  XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "2"
  XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
)

xctest_add_bundle(PlainExampleUITests PlainExample
  UITests/CanvasUITests.swift
)
set_target_properties(PlainExampleUITests PROPERTIES
  XCODE_PRODUCT_TYPE com.apple.product-type.bundle.ui-testing
  XCODE_ATTRIBUTE_TEST_TARGET_NAME PlainExample
  XCODE_ATTRIBUTE_TEST_HOST ""
  XCODE_ATTRIBUTE_BUNDLE_LOADER ""
  XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER jp.co.claywork.plain.example.uitests
  XCODE_ATTRIBUTE_GENERATE_INFOPLIST_FILE YES
  XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "2"
  XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
)
