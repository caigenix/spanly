/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "Spanly", "index.html", [
    [ "Spanly", "index.html#spanly", [
      [ "Download", "index.html#download", null ],
      [ "Build", "index.html#build", null ],
      [ "Documentation", "index.html#documentation", null ],
      [ "License", "index.html#license", null ]
    ] ],
    [ "How Spanly works", "md_docs_2architecture.html", [
      [ "The picture and the input", "md_docs_2architecture.html#the-picture-and-the-input", null ],
      [ "The code", "md_docs_2architecture.html#the-code", null ],
      [ "How the parts are joined", "md_docs_2architecture.html#how-the-parts-are-joined", null ],
      [ "A session", "md_docs_2architecture.html#a-session", null ],
      [ "Which link a device uses", "md_docs_2architecture.html#which-link-a-device-uses", null ]
    ] ],
    [ "Pairing and security", "md_docs_2authentication.html", [
      [ "The methods", "md_docs_2authentication.html#the-methods", null ],
      [ "How a device becomes trusted", "md_docs_2authentication.html#how-a-device-becomes-trusted", null ],
      [ "On the USB cable: Android", "md_docs_2authentication.html#on-the-usb-cable-android", null ],
      [ "On the USB cable: iPad and iPhone", "md_docs_2authentication.html#on-the-usb-cable-ipad-and-iphone", null ],
      [ "Pairing by code", "md_docs_2authentication.html#pairing-by-code", null ],
      [ "Wi-Fi sessions", "md_docs_2authentication.html#wi-fi-sessions", null ],
      [ "Updates", "md_docs_2authentication.html#updates", null ],
      [ "Where the secrets are kept", "md_docs_2authentication.html#where-the-secrets-are-kept", null ],
      [ "What the system asks for", "md_docs_2authentication.html#what-the-system-asks-for", null ]
    ] ],
    [ "Building Spanly", "md_docs_2building.html", [
      [ "Libraries", "md_docs_2building.html#libraries", null ],
      [ "Build, test and package", "md_docs_2building.html#build-test-and-package", null ],
      [ "Tests", "md_docs_2building.html#tests", null ],
      [ "API documentation", "md_docs_2building.html#api-documentation", [
        [ "How CI publishes it", "md_docs_2building.html#how-ci-publishes-it", null ]
      ] ]
    ] ],
    [ "Code style and checks", "md_docs_2checks.html", [
      [ "Leak checks while using the app", "md_docs_2checks.html#leak-checks-while-using-the-app", null ]
    ] ],
    [ "Installing Spanly", "md_docs_2install.html", [
      [ "Mac", "md_docs_2install.html#mac", null ],
      [ "Windows (beta)", "md_docs_2install.html#windows-beta", null ],
      [ "Linux (beta)", "md_docs_2install.html#linux-beta", null ],
      [ "ARM PCs (experimental)", "md_docs_2install.html#arm-pcs-experimental", null ]
    ] ],
    [ "Spanly protocol", "md_docs_2PROTOCOL.html", [
      [ "Framing", "md_docs_2PROTOCOL.html#framing", null ],
      [ "Computer → device", "md_docs_2PROTOCOL.html#computer--device", null ],
      [ "Device → computer", "md_docs_2PROTOCOL.html#device--computer", null ],
      [ "Session", "md_docs_2PROTOCOL.html#session", null ],
      [ "Several devices", "md_docs_2PROTOCOL.html#several-devices", null ],
      [ "Rotation", "md_docs_2PROTOCOL.html#rotation", null ],
      [ "Extend or mirror", "md_docs_2PROTOCOL.html#extend-or-mirror", null ],
      [ "Pairing", "md_docs_2PROTOCOL.html#pairing", null ],
      [ "Wi-Fi", "md_docs_2PROTOCOL.html#wi-fi", [
        [ "Several computers", "md_docs_2PROTOCOL.html#several-computers", null ]
      ] ],
      [ "Android to Android", "md_docs_2PROTOCOL.html#android-to-android", [
        [ "Pairing by code", "md_docs_2PROTOCOL.html#pairing-by-code-1", null ]
      ] ],
      [ "Showing the device on the computer", "md_docs_2PROTOCOL.html#showing-the-device-on-the-computer", null ],
      [ "Video over UDP (Wi-Fi)", "md_docs_2PROTOCOL.html#video-over-udp-wi-fi", [
        [ "Error correction", "md_docs_2PROTOCOL.html#error-correction", null ],
        [ "Sending slices early", "md_docs_2PROTOCOL.html#sending-slices-early", null ]
      ] ],
      [ "Sound", "md_docs_2PROTOCOL.html#sound", null ],
      [ "Input", "md_docs_2PROTOCOL.html#input", [
        [ "Input over UDP", "md_docs_2PROTOCOL.html#input-over-udp", null ]
      ] ],
      [ "Frame rate", "md_docs_2PROTOCOL.html#frame-rate", null ],
      [ "USB to an iPad or iPhone", "md_docs_2PROTOCOL.html#usb-to-an-ipad-or-iphone", null ],
      [ "Connecting by address", "md_docs_2PROTOCOL.html#connecting-by-address", null ],
      [ "A computer as the viewer", "md_docs_2PROTOCOL.html#a-computer-as-the-viewer", null ]
    ] ],
    [ "Releasing", "md_docs_2releasing.html", [
      [ "Versions", "md_docs_2releasing.html#versions", null ],
      [ "What the programs say about themselves", "md_docs_2releasing.html#what-the-programs-say-about-themselves", null ],
      [ "Update signing", "md_docs_2releasing.html#update-signing", null ],
      [ "Mac signing and notarization", "md_docs_2releasing.html#mac-signing-and-notarization", null ],
      [ "Windows releases", "md_docs_2releasing.html#windows-releases", null ]
    ] ],
    [ "Translations", "md_docs_2translations.html", null ],
    [ "Using Spanly", "md_docs_2usage.html", [
      [ "What Spanly does", "md_docs_2usage.html#what-spanly-does", null ],
      [ "What works where", "md_docs_2usage.html#what-works-where", null ],
      [ "The menu", "md_docs_2usage.html#the-menu", null ],
      [ "Always running", "md_docs_2usage.html#always-running", null ],
      [ "Updates", "md_docs_2usage.html#updates-1", null ],
      [ "From anywhere", "md_docs_2usage.html#from-anywhere", null ],
      [ "Command line", "md_docs_2usage.html#command-line", null ]
    ] ],
    [ "Namespaces", "namespaces.html", [
      [ "Namespace List", "namespaces.html", "namespaces_dup" ],
      [ "Namespace Members", "namespacemembers.html", [
        [ "All", "namespacemembers.html", "namespacemembers_dup" ],
        [ "Functions", "namespacemembers_func.html", "namespacemembers_func" ],
        [ "Variables", "namespacemembers_vars.html", "namespacemembers_vars" ],
        [ "Typedefs", "namespacemembers_type.html", null ],
        [ "Enumerations", "namespacemembers_enum.html", null ]
      ] ]
    ] ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Class Members", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Functions", "functions_func.html", "functions_func" ],
        [ "Variables", "functions_vars.html", "functions_vars" ],
        [ "Typedefs", "functions_type.html", null ],
        [ "Enumerations", "functions_enum.html", null ],
        [ "Enumerator", "functions_eval.html", null ],
        [ "Related Symbols", "functions_rela.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "File Members", "globals.html", [
        [ "All", "globals.html", null ],
        [ "Functions", "globals_func.html", null ],
        [ "Variables", "globals_vars.html", null ],
        [ "Enumerator", "globals_eval.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"annotated.html",
"classspanly_1_1DeviceSession.html#abee6918a5e3be82b5ab9d14b6e537822",
"classspanly_1_1NalUnits_1_1Iterator.html#aab95e6a496c4c3f8e4f99697388c1cc8",
"classspanly_1_1Stats.html#a92e16f36a9f3d0c22fe1a5b886db76c0",
"classspanly_1_1ViewerLink.html#a1f852ae6c0e7647e6545b10f803ddf7f",
"classspanly_1_1platform_1_1Capture.html#a5f1ac100b830c6ac6b363c988f0dfbf7",
"classspanly_1_1platform_1_1anonymous__namespace_02app__sound_8cpp_03_1_1MacAppSound.html#a0c4a0252539722b2c2f58ac8fe521473",
"classspanly_1_1platform_1_1anonymous__namespace_02encoder_8cpp_03_1_1MacEncoder.html#a0a2834f37ea23bfecce77984bce3ec4c",
"classspanly_1_1platform_1_1anonymous__namespace_02video__window_8cpp_03_1_1MacVideoWindow.html#a3be87fb9d6e4560b18069505d9526928",
"classspanly_1_1platform_1_1win_1_1H264Decoder.html#a53eb3bfa4f9764e1f3a84a6110127964",
"functions_func_v.html",
"namespacemembers_func_b.html",
"namespacespanly_1_1anonymous__namespace_02controller__input_8cpp_03.html#a040c9aa66019511863697351b69c4254",
"namespacespanly_1_1hid.html#a5c52310cc9ceb3f3deca6e2faa9d7d62",
"namespacespanly_1_1platform_1_1anonymous__namespace_02app__sound_8cpp_03.html",
"namespacespanly_1_1platform_1_1anonymous__namespace_02viewer__dialog_8cpp_03.html#afa604fd7048d4addaf1e0fdca42dcd07",
"properties_8cpp.html#a1cb8b46797cd12fc36e337da1fdfab80",
"structspanly_1_1MenuItem.html#a38ee4548c47b33bbfacf9eed7eceef64",
"structspanly_1_1Translation.html",
"structspanly_1_1platform_1_1MenuItem.html#a88d63afd87f624c3c649eb8affee8f74",
"structspanly_1_1platform_1_1win_1_1anonymous__namespace_02system_8cpp_03_1_1MainState.html#abbc875449b80857dddec4cd1fb5c0b9c"
];

const SYNCONMSG = 'click to disable panel synchronization';
const SYNCOFFMSG = 'click to enable panel synchronization';
const LISTOFALLMEMBERS = 'List of all members';