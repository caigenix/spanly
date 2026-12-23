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
      [ "Computer → tablet", "md_docs_2PROTOCOL.html#computer--tablet", null ],
      [ "Tablet → computer", "md_docs_2PROTOCOL.html#tablet--computer", null ],
      [ "Session", "md_docs_2PROTOCOL.html#session", null ],
      [ "Several tablets", "md_docs_2PROTOCOL.html#several-tablets", null ],
      [ "Rotation", "md_docs_2PROTOCOL.html#rotation", null ],
      [ "Extend or mirror", "md_docs_2PROTOCOL.html#extend-or-mirror", null ],
      [ "Pairing", "md_docs_2PROTOCOL.html#pairing", null ],
      [ "Wi-Fi", "md_docs_2PROTOCOL.html#wi-fi", [
        [ "Several computers", "md_docs_2PROTOCOL.html#several-computers", null ]
      ] ],
      [ "Android to Android", "md_docs_2PROTOCOL.html#android-to-android", [
        [ "Pairing by code", "md_docs_2PROTOCOL.html#pairing-by-code-1", null ]
      ] ],
      [ "Showing the tablet on the computer", "md_docs_2PROTOCOL.html#showing-the-tablet-on-the-computer", null ],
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
        [ "Variables", "namespacemembers_vars.html", null ],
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
        [ "Enumerator", "functions_eval.html", null ]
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
"classspanly_1_1Link.html#a7684a893ec4919f47f73e51082f03ae0",
"classspanly_1_1TabletSession.html#a30eb07e0df879a37ba5ab862e9389c57",
"classspanly_1_1ViewerLink.html#a38f0d6439b2a2bff81dd5d6eda362c6b",
"classspanly_1_1platform_1_1Encoder.html#a80eadf61ed8c711bb0bcfd1fec908a52",
"classspanly_1_1platform_1_1anonymous__namespace_02audio_8cpp_03_1_1MacPcmPlayer.html#a42f3c72bf54db7044109295144453ec1",
"classspanly_1_1platform_1_1anonymous__namespace_02encoder_8cpp_03_1_1WinEncoder.html",
"classspanly_1_1platform_1_1anonymous__namespace_02video__window_8cpp_03_1_1WinVideoWindow.html#af23a7dcefa9445360ed5c3211a1f3b62",
"classspanly_1_1platform_1_1win_1_1SyntheticTouch.html#a2de45d531c1a2c5787c433cacba5152b",
"hid_8hpp.html",
"namespacespanly.html#a65b3cc35ac84768fed68b25ac300b38f",
"namespacespanly_1_1hid.html#ad1cf005e5ff73448ba6f63d163904286",
"namespacespanly_1_1platform_1_1anonymous__namespace_02capture_8cpp_03.html#aac8f3690eb2b6706cfcf13315786fbb6",
"namespacespanly_1_1update.html#ac2381524c38604969d20a491577ca65a",
"structspanly_1_1KeyEvent.html#a95ddeadf7b496c55d42b7a60ad841b3ea23ca4e51ff06257f25263f7237a4922e",
"structspanly_1_1crypto_1_1EcKey_1_1State.html#a9c84dd2e17d9e9708d08a9e2d6fc19d6",
"structspanly_1_1platform_1_1anonymous__namespace_02capture_8cpp_03_1_1Duplicator.html#a89c2fd16d063355ca2c13f6cde830c05",
"viewer__hosts_8cpp.html"
];

const SYNCONMSG = 'click to disable panel synchronization';
const SYNCOFFMSG = 'click to enable panel synchronization';
const LISTOFALLMEMBERS = 'List of all members';