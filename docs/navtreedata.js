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
      [ "Rules from safety-critical code", "md_docs_2checks.html#rules-from-safety-critical-code", null ],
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
    [ "Concepts", "concepts.html", "concepts" ],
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
"classspanly_1_1DeviceSession.html#ab083114a9fc410803e9855a2820b8b9d",
"classspanly_1_1NalUnits_1_1Iterator.html",
"classspanly_1_1Settings.html#ae34acb60259238ab3a87058a3263dfb1",
"classspanly_1_1ViewerHosts.html#a01f5117057e172b58f6359effa333765",
"classspanly_1_1pairing_1_1Viewer.html#a254d9329915905badd9f06a95610c321",
"classspanly_1_1platform_1_1Store.html#a479da837d0ebe77e8db0f48d4b4e8990",
"classspanly_1_1platform_1_1anonymous__namespace_02display_8cpp_03_1_1MacVirtualDisplay.html#a7d4d33c93101aeb710ffe32a878b6c37",
"classspanly_1_1platform_1_1anonymous__namespace_02system_8cpp_03_1_1MacStore.html#a0ea7b3ca70437e3aa58dd08d1906757d",
"classspanly_1_1platform_1_1gtk_1_1AccessUnits.html#ad34a540a860c9cbae94d39914566de70",
"classspanly_1_1platform_1_1x11_1_1anonymous__namespace_02x11_8cpp_03_1_1X11Session.html#ab7112a695c8b3c915dd203f55e924136",
"linux_2system_8cpp_source.html",
"namespacespanly.html#a588a5a337de03dd4aa0e5a2b952a8838",
"namespacespanly_1_1anonymous__namespace_02session__tuning_8cpp_03.html#a1a90db7619b00b20877c69fb1d61a755",
"namespacespanly_1_1net.html#abd3bba0405e972c89539eadcc2c4b36f",
"namespacespanly_1_1platform_1_1anonymous__namespace_02encoder_8cpp_03.html#a161660b06144527980159199a4d36833",
"namespacespanly_1_1platform_1_1win_1_1anonymous__namespace_02h264__decoder_8cpp_03.html#a489c24ce34883ffc65307f230d6d8065",
"structspanly_1_1CaptureRoute.html#af93ddd5dff2416fa26778710ef4efdc2",
"structspanly_1_1MouseEvent.html#ace67fb04f303ef7e7e26f86dcf8256e9",
"structspanly_1_1Viewer_1_1Parts.html#aa5fdf74c9c44ac86bdd2a494843ba41e",
"structspanly_1_1platform_1_1SystemEvents.html#a969185f00c678ffe7235af69142da555",
"structspanly_1_1update_1_1Version.html"
];

const SYNCONMSG = 'click to disable panel synchronization';
const SYNCOFFMSG = 'click to enable panel synchronization';
const LISTOFALLMEMBERS = 'List of all members';