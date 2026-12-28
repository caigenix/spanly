window.BENCHMARK_DATA = {
  "lastUpdate": 1798431522379,
  "repoUrl": "https://github.com/caigenix/spanly",
  "entries": {
    "Spanly core": [
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": false,
          "id": "0ca0fcceac0d964c0b8fbfd7c2b70dc5ae0d858e",
          "message": "Windows: no comma operator in the Esc key's return (MSVC analysis C6319)\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-04T00:35:49+07:00",
          "tree_id": "e39bcdd8145777fe27c2441592125f0f8d457563",
          "url": "https://github.com/caigenix/spanly/commit/0ca0fcceac0d964c0b8fbfd7c2b70dc5ae0d858e"
        },
        "date": 1796321571810,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 50.7277547847143,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 50.71350175784915 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1897.5479697758778,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1896.849693890526 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 28343.161980662633,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28329.233868684027 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 756.1269975623034,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 756.1185496976881 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 37230.913505471675,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37219.57730315595 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 533142.6991622183,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 533117.6123381562 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 7330.977930399278,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7328.467272498847 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 305560.7481449192,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 305533.17197730165 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3865997.314917126,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3865373.66850827 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 6968.593543960282,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6968.026581938609 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 288984.32851836114,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 288953.4543953786 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3655105.157068142,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3654992.4869109774 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 7451.341071371494,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7451.112324293152 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 307816.0175824166,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 307800.4250549454 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3896640.049999986,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3896411.766666653 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 337136.280077002,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 337115.9696823851 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 4304229.036809736,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4303882.59509205 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 58668.7882758047,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 58665.04778701562 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 740221.6154660918,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 740118.1387711881 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 62214.470750357825,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 62209.525426742075 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 794745.0216400677,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 794625.6776765451 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "f0abc9a39f92428bcd286787a963df398924adae",
          "message": "Say device, not tablet, in the rest of the log and windows\n\nPhones and Android hosts run Spanly too. The log lines, the hint in the\nwindow showing the device's screen, the Linux tray's tooltips and the\nWindows microphone dialog now say device. Internal names and the\nspanly://show-tablet and hide-tablet links stay as they are.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-06T23:44:49+07:00",
          "tree_id": "78b0954680d10c5de6776eb1e3e22d5765248e08",
          "url": "https://github.com/caigenix/spanly/commit/f0abc9a39f92428bcd286787a963df398924adae"
        },
        "date": 1796575635126,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 53.58160407622819,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 53.566710072822445 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1682.617463207999,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1682.4618577901201 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 36129.202068537204,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 36125.61346094474 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 689.4385230075306,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 689.3905392844589 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 35589.354665314706,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35584.83280933062 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 659008.2972719215,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 658975.431796802 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6153.157723893544,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6152.270311990068 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 254480.36549705343,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 254468.43603801093 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3227650.898617892,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3227449.6543778833 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5840.579306439033,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5840.240614092827 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 242489.3795847833,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242476.7134948087 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3078066.8722467264,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3077779.991189416 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6271.053490040651,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6270.742006100843 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 256780.71323801478,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256775.28786212095 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3274601.2757013747,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3274335.878504686 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 286007.32011445856,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 285994.87530662504 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3670279.539267145,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3670085.2774869255 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51957.81834398121,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51956.156013081745 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 657282.2427637157,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 657249.9775910437 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55277.760883273404,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55275.810094637694 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 715308.7334024587,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 715291.3080912951 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "d4d5c433c0b095afeb2038135bb0c27db8ac5c1d",
          "message": "Automatic sound: clang-tidy on the Mac code\n\nThe analyzer's findings in app_sound.cpp, none a change in behaviour:\nthe helpers that return an owned Core Foundation object are named\nCreate..., as Core Foundation's rule says, so the retain-count checker\nreads them right; the aggregate device's description is released object\nby object, which it can follow; explicit casts for the property data,\nsizeof(Obj) for an object passed by pointer, auto for a cast, and YES\nwithout a cast.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-06T23:55:51+07:00",
          "tree_id": "1447a9a3937a59c70a73d98e2cc2115118205af5",
          "url": "https://github.com/caigenix/spanly/commit/d4d5c433c0b095afeb2038135bb0c27db8ac5c1d"
        },
        "date": 1796576286440,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 30.045813809895343,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30.043677435314475 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1676.8732922819897,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1676.7493393914028 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 34283.12858981996,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34280.65666468606 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 405.5753645909327,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 405.54882761328867 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 31833.121761187307,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31830.39395723869 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 876644.0375469567,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 876576.9211514404 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4561.447097191667,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4560.4988007084485 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 188246.19380888127,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 188233.61641991843 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2389454.6382250683,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2389249.3754266193 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4361.902875086119,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4361.529120098298 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 178421.4335201286,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 178411.0962812021 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2256387.3656959133,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2256233.1553398026 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4644.628964549316,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4644.545853031945 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 189511.04951299503,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 189500.01298701233 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2437224.4425088204,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2437048.0418118318 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 217699.94741755366,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 217684.894212818 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2783957.3426294336,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2783627.673306751 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 29054.490949189632,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29052.25275685612 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 365576.68831851135,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 365548.3012048149 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 32018.17090027041,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32016.01125909675 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 438303.4453466746,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 438272.2423485319 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "5d7b7bb5d14b3f5a40503a18a7e2f3d91a7e40e1",
          "message": "Refactor macOS build and packaging process\n\n- Updated GitHub Actions workflow to build, test, and package Spanly.app as a universal binary for Apple silicon and Intel, signing it during installation.\n- Changed output paths from `dist/` to `out/package/` for consistency across platforms.\n- Removed the legacy build script `build-mac.sh` and integrated signing logic into CMake with `MacSign.cmake`.\n- Updated CMake configuration to handle app bundle properties and resources, including the Spanly Microphone driver.\n- Enhanced README with updated installation instructions and build commands.\n- Removed unused scripts and adjusted paths in Windows packaging scripts to align with new output structure.\n- Added Cppcheck integration for static analysis with custom suppressions.\n\nSigned-off-by: blackb1rd <blackb1rd.mov@gmail.com>",
          "timestamp": "2026-12-07T00:06:45+07:00",
          "tree_id": "a14d39f53cb5dd6877d51af47a83e6bbe69f116d",
          "url": "https://github.com/caigenix/spanly/commit/5d7b7bb5d14b3f5a40503a18a7e2f3d91a7e40e1"
        },
        "date": 1796576969676,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 30.37932373781519,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30.375841897586366 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1637.0607657731118,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1636.7186179751739 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 26904.468434539333,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26900.74852461559 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 404.8660459739168,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 404.82536216861706 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 31636.735861850215,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31635.585913837433 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 858079.8154450245,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 858006.719895288 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4556.1864744881,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4556.109596542359 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 187658.31006711602,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 187639.90630872527 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2385693.97269624,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2385574.723549486 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4346.784494045992,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4346.570632512385 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 178224.9102727513,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 178212.8445067537 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2253919.5723472536,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2253716.6366559486 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4634.051001508172,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4633.869711322199 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 189256.96052987486,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 189249.29927007208 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2450625.548951061,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2450485.080419597 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 217242.55765653806,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 217232.60198388173 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2790339.282868498,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2790165.952191246 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 29236.057580538567,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29235.214048488786 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 368831.4308595915,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 368787.5141484184 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 32080.696884764293,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32078.987456349994 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 442262.1677215152,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 442234.601265825 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": false,
          "id": "8eb2b02d3e843426c3fb58f86a9aad7b484c0a97",
          "message": "Release downloads: a Mac .dmg and a Fedora .rpm\n\nThe release page now has what popular apps offer on each system:\n\n- Mac: Spanly-mac.dmg instead of the zip, made by CPack's DragNDrop\n  generator: Spanly.app beside a link to Applications, the app's icon\n  on the disk, LZMA-compressed (1.3 MB). The release signs, notarizes\n  and staples the image itself, so unzipping and zipping again around\n  the stapling is gone.\n- Linux: spanly-linux-x86_64.rpm beside the .deb, with the same\n  \"system\" layout and udev rule, and Fedora's names for what Spanly\n  loads at run time. Fedora's FFmpeg has no H.264, so it requires\n  OpenH264 (Cisco's repository, on by default) as the software encoder\n  and the decoder; x264 is only in RPM Fusion.\n- Windows: CPack no longer makes a ZIP of the unsigned spanly.exe that\n  make-setup.ps1 then overwrote; the ZIP comes from the scripts after\n  signing, like the setup program and the MSI.\n\nubuntu-latest is now Ubuntu 26.04, and packages built there would need\nits glibc. The jobs that make the Linux packages are pinned to\nubuntu-24.04, so the .deb keeps installing on Ubuntu 24.04 and the\n.rpm on Fedora 40 and later.\n\nTested: the universal .dmg built, mounted and verified on a Mac; the\nLinux packages built in an Ubuntu 24.04 container with the tests\npassing, and the .rpm installed, ran and uninstalled on Fedora 45.\nNotarizing the .dmg runs only in a release.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-07T18:34:25+07:00",
          "tree_id": "b8ea9bc6182623a3780c6215ca0a807fa8e37d4a",
          "url": "https://github.com/caigenix/spanly/commit/8eb2b02d3e843426c3fb58f86a9aad7b484c0a97"
        },
        "date": 1796653650755,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 52.75004560646713,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 52.74764617512871 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1678.2675259066339,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1678.1331901799335 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 35530.84773683408,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35530.51761366519 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 704.65754702379,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 704.606096759343 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 35185.20576710572,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35183.48327137552 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 649900.1287313415,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 649877.8694029843 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6158.697119905883,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6158.316370923097 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 254708.63233137922,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 254688.58064516098 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3225112.963133658,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3224935.009216585 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5843.5908685615905,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5843.239269018256 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 242627.59764542856,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242620.47887811577 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3072622.12719307,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3072460.228070159 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6278.868419164041,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6278.497828817539 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 256712.29357797513,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256701.34935779744 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3282721.60465113,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3282569.8279069774 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 286486.4560327149,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 286466.57096114417 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3663273.6178011163,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3663053.738219908 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 54416.63777595993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54414.86605218134 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 683413.8152686188,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 683370.1083883138 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 56541.54288240493,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 56539.03367896469 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 719822.4321503212,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 719781.6022964517 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "82709e6dda6f7f7ab592b0fe012255c3cab865a1",
          "message": "Implement device pairing by code and manage paired devices\n\n- Added code pairing functionality to facilitate secure device pairing over Wi-Fi.\n- Introduced `Host` class for handling the host side of the pairing process.\n- Implemented `Peer` and `Agreement` structures to manage pairing details.\n- Created `PairedDevices` class to manage a list of paired devices, including methods for pairing, forgetting, and listing devices.\n- Enhanced existing USB link functionality with a `Disconnect` method to manage tablet connections.\n- Updated platform-specific tray implementations to utilize a unified question/confirmation dialog.\n- Added unit tests for pairing functionality and paired device management to ensure reliability.\n\nSigned-off-by: blackb1rd <blackb1rd.mov@gmail.com>",
          "timestamp": "2026-12-08T19:57:08+07:00",
          "tree_id": "00b33dfc41a734e2e1a0af66b4a36280c018c1c6",
          "url": "https://github.com/caigenix/spanly/commit/82709e6dda6f7f7ab592b0fe012255c3cab865a1"
        },
        "date": 1796734768326,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 25.027263996527115,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25.01548013640565 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 895.6547397302569,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 895.3378445881696 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 16859.874485891964,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16858.565351506455 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 390.8006632109656,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 390.78315209581797 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 17102.6063512258,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17098.95928952392 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 333358.49304555974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 333343.57841726544 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4881.462551948621,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4880.4066313751755 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 203713.36158940243,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 203701.3917218552 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2580789.7638376653,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2580099.309963091 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4616.02774170616,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4615.645262783857 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 193237.7432208063,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 193228.4983397889 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2422961.9094076967,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2422783.3344947724 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4956.699231016178,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4956.369356481916 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 205091.69487554725,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205084.1543191817 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2591628.758364296,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2590928.223048328 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 225927.17046936238,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 225919.04921773006 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2856953.4416666543,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2856777.3708333634 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 24576.27051431715,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24575.58143926376 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 250307.92035713437,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 250285.97892856956 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 22611.31289816287,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22610.68433200976 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 295788.9877118724,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 295759.398728815 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "3bd579e15b90d6a5c82b95db31b3626062a6dbc4",
          "message": "Open at login and again after a crash, on every platform\n\nSpanly runs as the user's own program (a system service can't reach the\nscreen), opened at login and reopened a few seconds after a crash; a quit\nfrom the menu, or logging out, stays quit.\n\n- Windows: the Run entry starts \"spanly.exe --keep-running\", which runs\n  Spanly as a child and starts it again after a crash (an exception or\n  abort), 3 s later, giving up after 5 crashes in 10 minutes. Windows'\n  own application restart was tried: it didn't restart after a crash.\n- macOS: the login item is now a launchd agent in the app\n  (Contents/Library/LaunchAgents, KeepAlive on unsuccessful exit),\n  registered with SMAppService; the old main-app login item moves to it.\n- Linux: with a systemd user manager, the autostart entry starts\n  spanly.service (Restart=on-failure); without one it runs Spanly as\n  before. install-linux.sh --uninstall removes the service too.\n\nAn enabled login item is registered again at every start, so it opens\nthe copy of Spanly running now (it kept the path of the first copy ever\nrun) the way this version does it.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-08T07:23:28-08:00",
          "tree_id": "8c3bd42819018b28fab0cd804f62d1b3a70af41b",
          "url": "https://github.com/caigenix/spanly/commit/3bd579e15b90d6a5c82b95db31b3626062a6dbc4"
        },
        "date": 1796744442294,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 53.94082354241183,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 53.93800652732036 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1495.3658455635193,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1495.2683152967566 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22338.75418690841,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22334.601188954242 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 627.9377270848565,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 627.8760381664309 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29057.55214723964,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29056.58588957051 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 423883.58383594966,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 423846.3829915556 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5711.4867612793805,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5709.37338080261 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 237198.84422620796,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237180.92109718826 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3000943.1416308605,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3000520.4592274628 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5422.876208132284,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5422.642555733098 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 224171.00993271568,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 224161.099327139 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2837897.4089068533,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2837670.182186232 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5809.903898278322,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5809.597324337102 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 238685.80190930577,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238661.28298670234 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3024657.7099567237,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3024454.4545454453 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 262012.50093598053,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 261996.76825159177 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3358273.250000001,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3357851.3942307434 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45507.057782404096,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45503.04138469607 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574233.9348370968,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574191.5238095269 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48502.49575070821,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48497.379050646356 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 617632.8705985832,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 617579.727992962 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2514951.9895833414,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2514773.2083333395 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2694869.0337078446,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2694572.3445692556 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "86780bfbabc1f34ce87ff66a65544fc83b7d63d9",
          "message": "Fix CI: SSSE3 code under Clang, formatting, cppcheck, file length\n\n- nv12.cpp: the SIMD helpers are functions with target(\"ssse3\") instead\n  of lambdas, which don't take on their function's target with Clang\n  (sanitize, tsan and fuzz failed to compile it); the target attribute\n  also applies to clang-cl.\n- clang-format on the files the last changes left unformatted.\n- nv12_test.cpp: std::generate instead of a raw loop (cppcheck).\n- session.cpp back to 500 lines.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-08T23:12:45+07:00",
          "tree_id": "85997af4e9cfd6199ceeaa06a83a45314fe6cc32",
          "url": "https://github.com/caigenix/spanly/commit/86780bfbabc1f34ce87ff66a65544fc83b7d63d9"
        },
        "date": 1796746524633,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 39.282182852067635,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39.28109279386031 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1617.253832652077,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1617.1706713780916 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 38146.58940898155,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38144.75210310609 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 418.63701009746154,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 418.6053528542046 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 31529.121871058996,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31528.953853772662 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 868724.8895781437,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 868663.1426799024 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4548.586786711614,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4548.300090555499 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 187346.77923470596,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 187339.3451966819 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2376022.3050847007,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2375951.4000000013 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4334.107793590544,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4333.9421550047555 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 177373.66590623278,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 177366.49328263613 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2246154.154340802,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2245895.8231511363 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4632.74326656616,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4632.3457741216525 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 188858.62557324528,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 188846.3447531701 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2427862.7187494333,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2427572.468749991 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 216371.41076403717,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 216354.1014537569 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2785678.848604982,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2785392.780876503 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 29111.25211829086,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29109.274962618547 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 373358.64592278126,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 373316.58422747 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 31927.154762451606,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31924.483273242316 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 435667.61907735886,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 435625.54177057295 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1977224.1718309373,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1976980.0028169055 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2342311.9563754797,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2342018.5838926267 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "59b5c1e1ee4f2c86502fae7460a76033c9f51036",
          "message": "Fix CI: clang-tidy in the NV12 code, controller.cpp length, cache outages\n\n- controller.cpp was 607 lines: pairing (forgetting devices, pairing by\n  code) moves to controller_pairing.cpp, as sharing has its own file.\n- clang-tidy: braces around a loop body and the static constant kHas in\n  nv12.cpp, std::ranges::generate in nv12_test.cpp, and a CamelCase\n  template parameter in core_bench.cpp.\n- sccache falls back to compiling without the cache when the GitHub\n  Actions cache fails (\"Egress is over the account limit\" stopped the\n  fuzz job before it compiled anything).\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-08T19:19:27-08:00",
          "tree_id": "945e7beb92d9b5158e5afc8544565bb845343099",
          "url": "https://github.com/caigenix/spanly/commit/59b5c1e1ee4f2c86502fae7460a76033c9f51036"
        },
        "date": 1796786488284,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 33.540739050685765,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33.53848361396638 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 997.50934632461,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 997.4562868397934 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 19228.760799164167,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19227.671480804383 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 375.8944997326221,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 375.8750567549299 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 18199.921676426187,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 18199.10236019127 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 361277.4152016559,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 361240.1277145815 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5261.220266276629,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5260.841010524402 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 219071.21696673968,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 219065.3927372599 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2756213.803921609,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2755991.756862748 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5105.942562740012,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5105.572584640782 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 213838.70216049757,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 213815.96481481558 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2560334.833333347,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2559959.166666677 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5131.371079746694,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5131.2240861529 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 211190.63841298356,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 211180.3195070639 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2666602.8965517213,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2666388.5555555546 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 228979.6523978088,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 228952.57322175652 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2911258.579166661,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2910939.0666666473 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 20599.35368194509,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20598.859440437234 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 259788.56947523932,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 259761.42128602765 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 22469.374232936614,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22467.53910457103 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 297280.6133567644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 297245.9907732842 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1935601.9415041576,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1935172.0974930166 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2160453.5181818064,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2160147.127272718 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "63644e7380c31da3eded5d519b35e0d9b76e42c2",
          "message": "A VIEWING sent before HELLO counts once the session starts\n\nA device seen for the first time asks its user before it says HELLO,\nand meanwhile tells the computer the picture isn't on show (VIEWING 0,\nwhile the ad before the picture is due). With no session yet that was\ndropped: the computer streamed into the void, and the VIEWING 1 after\nthe ad changed nothing, so no SIZE and keyframe came, and the device\nstayed black until the screen next changed. The link now keeps a VIEWING\nthat comes before HELLO and gives it to the session HELLO starts.\nPROTOCOL.md says so, and that devices send VIEWING again after HELLO.\n\nFound testing on a Redmi Pad 2.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-09T18:55:56+07:00",
          "tree_id": "8010d7ce03a7a749b188c9ff9849679cf1a3e2b0",
          "url": "https://github.com/caigenix/spanly/commit/63644e7380c31da3eded5d519b35e0d9b76e42c2"
        },
        "date": 1796817524778,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 53.931146622049404,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 53.925983061615476 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1493.7839920927663,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1493.6713458460033 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22302.195631377657,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22300.447959183675 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 630.020521735387,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 629.9858129308999 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 28923.812256889563,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28916.93991558384 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 424980.213213217,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 424947.58678678813 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5700.186169520271,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5697.315571902882 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 237256.04508474708,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237242.82474576245 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3001095.7167381863,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3000860.317596565 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5403.120595024027,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5402.849043932034 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 224404.96793844132,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 224373.06540557664 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2840226.4574898602,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2839995.251012127 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5800.010249023002,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5799.82507947547 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 238734.08898738812,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238712.78383907178 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3023779.160173121,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3023195.6493506683 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 261899.10138421506,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 261875.72427983495 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3350731.4401913444,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3350537.703349273 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45607.19431803345,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45601.93420881502 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 575404.6563011454,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 575369.9067103196 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48400.56551533192,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48394.43178514529 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 615409.9699381057,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 615369.1573828384 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2406963.454861059,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2406735.3993055327 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2663127.9776119525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2662656.335820911 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "6f5b95b3a3d04d34678415dbcd279e4a2225b1a2",
          "message": "Fix CI: clang-tidy and Cppcheck findings in the new code\n\n- Each language's catalog names its language with a C string, so it is\n  made without anything that could throw before main().\n- The Mac host ignores mouse buttons it doesn't know, and gives buttons\n  past the middle one their number instead of casting it to CGMouseButton.\n- The viewer's reader and writer check their keys before using them.\n- Loops become std::ranges algorithms; braces, auto, const and static\n  where the checks asked for them.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-09T19:30:16+07:00",
          "tree_id": "c9556408be36ada89884a20504572e6aa412c5b0",
          "url": "https://github.com/caigenix/spanly/commit/6f5b95b3a3d04d34678415dbcd279e4a2225b1a2"
        },
        "date": 1796819562250,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 39.29972508898819,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39.29875909943416 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1617.525589113537,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1617.1893622135333 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 32353.4826335404,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32351.77808695652 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 417.516680115089,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 417.5054879683983 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 31451.92427306673,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31450.611747786625 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 856368.3886138722,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 856310.3861386139 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4540.973184306741,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4540.86928567254 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 187235.91101015688,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 187209.15847140522 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2372704.694915255,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2372534.1999999844 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4321.638424710404,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4321.494826254841 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 177293.25746835576,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 177287.63012658208 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2246616.04180066,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2246536.8135048193 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4626.0084225685,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4625.843954577591 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 189296.2538523897,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 189290.47445255585 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2426036.4826388503,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2425935.6458333274 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 215755.92203389402,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 215747.23482280382 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2809624.5421687146,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2809493.5341365472 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 28977.200355416564,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28976.063396288857 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 370152.87427364005,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 370129.09350238234 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 31934.347500570602,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31933.360283040907 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 439550.4785894242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 439525.7915617074 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1986355.414772686,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1986237.5142045494 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2339838.9765886655,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2339639.6555183725 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "efbc58aaf3d640bcc03079460736bff33f43b99b",
          "message": "Translations in gettext .po files, made into C++ by the build\n\nThe menu and messages' translations move from C++ tables in\nsrc/app/translations to po/<language>.po, the gettext files any PO\neditor (Poedit, ...) opens. The build makes them into C++ in the build\nfolder, so a changed translation needs nothing but a build. Everything\nis done by cmake/Translations.cmake, with no tool but CMake (Python is\nno longer needed: scripts/make-translation.py is gone):\n\n- cmake -P cmake/Translations.cmake update, after changing texts in\n  src/app: collects the English of Tr, Trf and TrC calls and Translated\n  lists into po/spanly.pot, each with the files it is in and the\n  `// TRANSLATORS:` comment above it, and merges it into every .po. A\n  new text starts empty; when English changes, the old translation is\n  kept but marked fuzzy, and shows in English until a translator checks\n  it. Files are laid out as msgcat --no-wrap writes them.\n- check is the CTest test translations_up_to_date; add starts a new\n  language; tables is the build's step.\n- Texts with {} are marked python-brace-format, which PO editors and\n  msgfmt -c check the way std::format reads them.\n\nTrC(context, english) gives one English text separate entries: Automatic\nunder Resolution and under Text Size, so each can agree with its noun\n(Spanish, Italian and Portuguese now say Autom\u00e1tica or Automatica for the\nresolution). The viewer's Resolution menu calls TrC itself, instead of\nlooking Automatic up by a variable. \"Your Device\" and \"your device\" have\nnotes for translators on where they appear.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-09T22:53:22-08:00",
          "tree_id": "2457c5c3a2774c70c276b4b5b922a0749db4ca59",
          "url": "https://github.com/caigenix/spanly/commit/efbc58aaf3d640bcc03079460736bff33f43b99b"
        },
        "date": 1796885727041,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 54.359489934994144,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.341271874979554 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1496.2845687095,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1496.0580866432174 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22303.042076363046,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22302.37383475931 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 620.8179744966274,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 620.7436527414739 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29321.045831587668,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29319.985630498522 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 417266.55065553845,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 417244.2646007157 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5691.159536904451,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5690.456033584979 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 237068.9701997967,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237045.0816119201 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2998178.4034334566,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2997953.1630901205 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5403.0326523997255,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5402.813639766313 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 224292.8539865539,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 224284.79314761437 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2834715.5870445436,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2834666.1781376284 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5792.255754496904,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5792.230601843441 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 238655.2441186509,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238646.97306512218 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3023091.314655138,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3022920.2068965556 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 261203.33134328006,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 261186.4380597001 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3340911.2057416392,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3340891.842105254 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45445.06154546007,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45442.4384870339 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574844.441080189,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574829.1358428888 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48352.44766239131,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48350.51123982889 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 614661.3046531974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 614642.6435469701 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2309455.5132450284,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2309355.711920549 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2565697.622710638,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2565638.4871795024 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "569f8c88358910f35bea6c655cc90fb522c8927f",
          "message": "Installing on the Mac signs with an Apple Development identity first\n\nWithout a Team ID, macOS ties the launchd agent behind Open at Login to\nthe exact build that registered it. After the next install it stops\nthe agent's Spanly at every start (a launch constraint violation),\nfails to repair its record (\"doesn't have a Team ID\") and keeps trying\nevery 10 s, and the record stays broken until the background items are\nreset (sfltool resetbtm). Signed with a Team ID, the login item keeps\nopening each new install.\n\nMacSign.cmake now takes a valid \"Apple Development\" identity from the\nkeychain (Xcode \u203a Settings \u203a Accounts; a free Apple ID will do) when\n$SPANLY_SIGN_IDENTITY isn't set, before the self-signed \"Spanly Local\nSigning\" one, and says why in the README. Only valid identities count,\nso an expired certificate, or one whose intermediate (Apple WWDR G3) is\nmissing, falls back to the next.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T14:44:16+07:00",
          "tree_id": "1c8dc857e9e51ef2ed7df35a4b879000a775095b",
          "url": "https://github.com/caigenix/spanly/commit/569f8c88358910f35bea6c655cc90fb522c8927f"
        },
        "date": 1796888792939,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 39.19417120857494,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39.18617022525504 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1616.903599592341,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1616.685054725174 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 33677.406914393636,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33675.24793038569 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 417.60588883424043,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 417.5867394688338 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 31523.078091887764,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31521.173813066474 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 897364.5486487324,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 897340.3459459476 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4534.306503579552,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4533.994985254578 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 187251.59182037035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 187245.22266773653 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2374452.761904925,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2374272.255102047 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4362.742860138962,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4362.530268076311 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 177291.0928989551,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 177284.1590735547 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2246985.5673075644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2246882.733974354 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4693.757646935012,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4693.451479243085 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 189253.2408561288,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 189244.70658358198 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2430385.3159722956,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2430202.225694443 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 215710.49629855683,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 215701.8377544737 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2809328.10441771,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2809091.8152610515 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 28943.99317250711,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28943.093640087853 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 364939.47943780996,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 364931.62259240117 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 31885.17506836953,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31884.055150410288 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 438566.2657911596,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 438549.84302688844 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2071873.0558822993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2071656.2529411882 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2449855.4240283035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2449689.54416963 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": false,
          "id": "1a89cb278bc73742131740c59bc1eb30923bd188",
          "message": "The hex digit tables are constants, not mutable statics\n\nToHex's table was a function-level static pointer, which could have\nbeen pointed elsewhere: it is a constexpr array now. FileStore's byte\nencoding had its own copy of it and now calls ToHex, which gives the\nsame lowercase hex, so stored settings read back as before. Winsock's\nrun-once start is a const static.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T15:51:01+07:00",
          "tree_id": "cc6f5b51e47fa48289e270a448c161b0f5789075",
          "url": "https://github.com/caigenix/spanly/commit/1a89cb278bc73742131740c59bc1eb30923bd188"
        },
        "date": 1796892806905,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 31.991759079538497,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31.984653397432332 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 932.4091577422902,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 932.1224943982481 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17738.264684147558,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17736.88573758379 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 342.5541302983154,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 342.5357882093657 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 17647.08747280868,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17645.22405630198 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 346955.23395854066,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 346904.5133267517 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4962.4285583427645,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4962.0379086809535 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 206672.10823529057,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 206651.7029411763 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2615647.6082089436,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2615558.671641778 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4700.262021088523,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4699.9416468975305 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 195066.41608683564,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 195052.08572223768 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2467422.0669014226,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2467331.2112675956 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5010.848105526323,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5010.78494446548 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 206357.22173014435,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 206345.68821966334 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2611642.2425372796,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2611537.563432837 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 225308.23242375613,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 225289.68186195978 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2891538.753086374,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2891328.6172839315 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 19927.340189425704,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19926.15666525306 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 311514.6542898331,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 311506.0104542213 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 21979.961899726324,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21979.35490793705 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 286741.38490099367,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 286733.5082508262 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1807985.5518207352,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1807728.8515406202 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2041690.6420454723,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2041350.954545445 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": false,
          "id": "2b5be3e576e421aea228bc8173b87db49e374fb9",
          "message": "Fix CI: viewer_window.cpp length\n\nThe blank cursor goes back to cursor.cpp, now as NewBlankCursor (a new\none that each viewer window keeps, instead of one in a function-level\nstatic), which brings viewer_window.cpp back under 500 lines.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T16:00:00+07:00",
          "tree_id": "66cab59feb6c70fb22c001083be553c417d003d8",
          "url": "https://github.com/caigenix/spanly/commit/2b5be3e576e421aea228bc8173b87db49e374fb9"
        },
        "date": 1796893341873,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 63.493746787638656,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 63.46353991870573 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1697.1853943322144,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1696.804170628497 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 36005.32812901193,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 36003.199527502395 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 682.9495566785434,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 682.913910273064 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 34704.243784051665,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34702.72942050516 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 530746.6631578956,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 530683.8293233084 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6151.5311320422525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6150.851880269493 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 254905.2939890711,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 254893.99125682996 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3229853.682027644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3229547.875576056 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5835.571175059193,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5835.050963108642 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 242170.13162452175,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242149.96293730428 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3079008.9254386174,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3078851.7149122898 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6270.388084413242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6270.203166392217 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 256974.47542186704,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256948.02971386485 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3277349.4766354864,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3277031.995327087 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 286208.2912900569,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 286194.5336893997 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3675175.41578943,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3674968.63157894 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51924.49833690711,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51921.39781210751 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 655456.492523349,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 655402.3429906474 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55180.05366122051,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55177.07864550604 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 715942.3052631478,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 715888.782105271 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2698791.5175097086,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2698737.206225674 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3476199.432160759,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3475704.4020100543 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "a45419837941836bf07ef3b7a8e2d273b3a82564",
          "message": "Spanly updates itself, after asking\n\nOnce a day (Check for Updates Automatically, in the menu) Spanly reads\nthe latest release's spanly-update.txt. A newer version is offered in a\nmessage, held back while a device is connected; Install and Restart\ndownloads it, installs it over this copy and opens it again. Check for\nUpdates\u2026 looks at once and also says when there is nothing new. A copy\nthat can't be updated in place (the disk image, the .zip, a build)\nopens the download page instead.\n\nThe update file lists the version and each download's size and SHA-256,\nsigned with a P-256 key (scripts/make-update-file.sh, in the release\nworkflow). Spanly installs a download only if the file's signature\nchecks out with the public key built into it (packaging/update-key.pem),\nthe version is newer and the download matches: the Windows downloads\naren't code-signed yet, so HTTPS alone would be all that stood between\na changed release and every copy. Until that key exists\n(scripts/make-update-key.sh, and the UPDATE_SIGNING_KEY secret) builds\noffer no updates, and neither do builds between releases.\n\n- Mac: NSURLSession; the disk image's Spanly.app must be validly signed,\n  by this copy's team when it has one (so permissions and the login\n  item carry over), then takes this one's place (with the administrator\n  password only where the user can't write there) and opens through the\n  login item's agent when that started this copy.\n- Windows: WinHTTP; the setup runs with /S /UPDATE (UAC asks), waits\n  for Spanly and its KeepRunning parent to end (their mutexes), installs\n  with Windows Installer's progress bar and starts the new version.\n- Linux: libcurl, loaded at run time (the .deb and .rpm now depend on\n  it); the .deb and .rpm install through pkexec (apt-get or dpkg; dnf,\n  zypper or rpm), the .tar.gz's spanly replaces this one in place; the\n  new version opens through spanly.service when that runs Spanly.\n\nTested: update file parsing and signatures (tests/update_test.cpp, and\na new fuzzer); on macOS the whole install against a disk image (a good\none installed and opened, a wrongly signed one refused, the image\nunmounted either way); on Linux downloads and the .tar.gz install in a\ncontainer. The Windows code is compiled (MinGW) but not yet run on a PC.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T17:58:18+07:00",
          "tree_id": "7b789d4c092746a8761a9d25b8b16bba6e31e492",
          "url": "https://github.com/caigenix/spanly/commit/a45419837941836bf07ef3b7a8e2d273b3a82564"
        },
        "date": 1796900452972,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 54.38576889379418,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.38273348618977 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1499.6460704271508,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1499.508173930128 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22295.379166799095,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22294.86443801836 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 631.2073094216873,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 631.102081654882 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29292.193999246974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29290.000292923873 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 423012.38526570407,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 422973.7282608712 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5698.296744791632,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5697.642073567716 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 237168.09346427355,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237153.58686081864 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2999765.0643776306,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2999697.8068669466 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5408.054887699918,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5407.753294883373 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 224289.7265725276,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 224275.67041078286 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2837689.704453443,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2837569.720647772 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5797.629510938904,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5797.0195260098535 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 238768.97442891303,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238750.83668598658 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3023851.900862058,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3023583.46120691 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 261592.21703399578,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 261567.14717967995 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3346694.4880382894,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3346583.842105283 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45447.023051948476,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45443.862857143184 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574367.7311475357,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574340.8762295085 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48311.60838678554,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48310.34940340661 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 615192.9333333378,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 615133.0043859628 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2517702.31448768,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2517414.438162512 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2774896.1785713993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2774652.5595238116 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "758b0d5fbb870c1fea3dbc94487c80a27d9a55aa",
          "message": "The update signing key\n\npackaging/update-key.pem, the public half of the key the release\nworkflow signs spanly-update.txt with (the UPDATE_SIGNING_KEY secret,\nmade by scripts/make-update-key.sh). Builds now check update files with\nit, so releases from here on offer themselves as updates.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T18:01:33+07:00",
          "tree_id": "3b98b6c971ca3263123991fc66b69a607bbbabfa",
          "url": "https://github.com/caigenix/spanly/commit/758b0d5fbb870c1fea3dbc94487c80a27d9a55aa"
        },
        "date": 1796900624585,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 31.21105602256128,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31.207894249590588 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 931.5948229643624,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 931.5266251479619 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17428.681629325725,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17426.482433995996 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 329.12709145617447,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 329.09887089150453 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 16848.941118578947,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16847.62081132979 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 339328.3628542498,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 339288.9033400817 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4691.056583847136,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4690.821772197041 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 195374.34354973582,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 195361.92727779297 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2514278.0358566074,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2514154.498007972 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4504.7570258020405,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4504.441552827828 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 193601.2950252731,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 193582.88880021294 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2456472.2570422436,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2456149.3943661815 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4929.082866879233,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4928.750434520768 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 205236.88993249342,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205230.5118872902 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2547280.494545444,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2546954.9236363648 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 215715.1029320042,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 215699.64379288754 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2791415.4921875326,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2791169.656250009 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 21524.55218406136,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21523.791463821126 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 246987.10407394805,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 246979.59842519448 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 20694.719940188104,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20693.92555780315 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 319525.7727969309,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 319510.5777777812 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1726944.036363642,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1726740.3272727095 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 1855511.7211796604,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1855346.0589812014 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "c744f2c30b730ffffec5eda2ccc68092a5532b7c",
          "message": "Fix CI: cppcheck on the updater\n\nCppcheck's style checks failed on the update code: raw loops where an\nalgorithm says it (the update file's numbers, finding a program, the\nmenu's update items, finding spanly in the .tar.gz), the install\nfailure's message as a member that uses no member (now a function of\nits own), and the offer's page copied too early (the offered release is\ncopied whole instead). Finding spanly in the unpacked .tar.gz now logs a\nfolder it can't read rather than throwing on the update's own thread.\nThe .po files list the failure's texts in their new order.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T18:17:52+07:00",
          "tree_id": "e20a0a22ffa3faaa2e347d85f41c0364d90330db",
          "url": "https://github.com/caigenix/spanly/commit/c744f2c30b730ffffec5eda2ccc68092a5532b7c"
        },
        "date": 1796901601581,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 54.69560090789601,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.69237172734146 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1494.3783464104613,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1494.1693877768887 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22259.4929757343,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22258.5422733078 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 641.7950561106186,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 641.780023667945 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 28660.298489747307,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28657.88028486062 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 419450.5352870811,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 419435.06339712796 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5693.169440489646,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5693.024800759317 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 237211.1219925439,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237197.97763469987 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2999946.0472102957,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2999672.54077254 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5407.774833108257,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5407.364630522885 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 224337.3361102247,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 224313.91413008506 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2835942.368421062,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2835689.724696361 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5796.063759694787,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5795.553880790949 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 238718.36937243873,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238693.8008185522 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3023549.3362069195,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3023273.5775862 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 261798.84934579342,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 261783.28859812935 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3344776.5980860977,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3344500.028708155 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45449.6509164174,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45447.01241388322 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574379.3814602199,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574371.7243642297 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48268.60720695865,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48262.84999309667 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 614833.105263158,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 614790.3956140385 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2332255.248344357,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2332218.8807947026 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2584836.821561357,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2584591.2862453293 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "80db6f2b5fcf4d796ab7705043d71ba9ce750b8b",
          "message": "Spanly on Linux X11 desktops: mirroring the main monitor\n\nCinnamon, Xfce, MATE, i3 and the like, and GNOME or KDE Plasma on X11,\nhave no desktop portal to share the screen through. There Spanly now\nmirrors the main monitor (the primary one, else the first): GStreamer's\nximagesrc captures it and the XTEST extension sends the device's input\n(src/platform/linux/x11.cpp). X11 has no virtual monitors, so a new\nplatform feature, Extend, is off there: every tablet mirrors, MODE\noffers mirror alone, and the menu leaves out Mode and Position. GDK's\nmonitors-changed restarts a stream when the main monitor changes size\nor place.\n\nThe screen a stream comes from is now a screen::Session (screen.hpp),\nwhich the portal's sessions and X11's main monitor both are; capture,\ninput and the displays reach either one by display id.\n\nThe X11 libraries (libx11, libxtst, libxrandr) are needed to build, so\nCI, CodeQL and the release workflow install them. Controller's start\nmessage shortened by a line to keep controller.cpp within 500 lines.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T18:28:14+07:00",
          "tree_id": "eec91d7b734bb85795789668f7e7037f1656c327",
          "url": "https://github.com/caigenix/spanly/commit/80db6f2b5fcf4d796ab7705043d71ba9ce750b8b"
        },
        "date": 1796902227722,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 62.71899124716782,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 62.71165756599764 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1692.2436771028995,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1691.9542711802828 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 37162.44743891987,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37158.41502357486 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 683.9484750833108,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 683.9080938639179 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 34817.831724068856,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34814.247810073764 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 667367.8913461601,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 667362.3086538482 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6143.883617946604,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6142.246420237596 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 255193.40160350018,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 255160.8979591838 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3225112.990783397,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3224784.640552992 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5837.919208511883,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5837.271625835938 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 242729.77781629103,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242706.35320623918 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3071315.8815789707,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3071156.9736842215 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6273.482535529262,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6273.050807362089 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 256206.0688897002,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256191.1282521085 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3285685.29439253,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3285464.2710280344 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 286790.8536885303,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 286766.0991803281 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 3675909.6421052925,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3675687.700000009 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51855.45464119194,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51850.9141718065 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 656816.8803738406,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 656803.0775700992 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55194.7196438415,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55188.99976361209 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 725513.3519091898,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 725443.7791537642 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2660216.22307689,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2659952.149999994 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3560259.567839193,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3560280.165829116 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "distinct": false,
          "id": "83161ef23887390ee89cb28c9419bf8dabc62632",
          "message": "Fix CI: the x86-64 NV12 code, and Backlog, used nowhere\n\nclang-tidy on x86-64 (CI's Linux runner) sees nv12.cpp's SSSE3 path,\nwhich an ARM machine doesn't build: #ifdef where it read #if defined(),\nan empty SPANLY_NV12_SSSE3, and no portability-simd-intrinsics (the\nSIMD is where it pays, with plain code beside it).\n\nCppcheck found Link::Backlog unused, as it has been since it was added:\nit goes, with the counts only it read (TcpLink's and PlainLink's;\nUsbLink's heartbeat still uses its own). Which of its overrides\nCppcheck names depends on the run, so no suppression could hold.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T20:09:22+07:00",
          "tree_id": "4533047e20310e38bcb0a1b41a790a6673706f5f",
          "url": "https://github.com/caigenix/spanly/commit/83161ef23887390ee89cb28c9419bf8dabc62632"
        },
        "date": 1796909479005,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 39.630616583821386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39.63141663516876 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1755.0035875674366,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1754.378732459599 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 35719.02506977957,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35718.22923115954 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 416.1248768414381,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 416.08413539725314 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 33549.16716990181,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33548.979918523735 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 861113.9606879707,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 861129.1142506122 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4869.544115190862,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4869.024176711287 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 205848.96415981124,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205846.5860752054 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2612216.4925373225,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2612151.3432835825 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4631.613564146662,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4631.622097179965 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 190352.13808100033,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 190354.8004892626 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2412209.66206897,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2412303.8827586053 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4967.815545696569,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4967.397259982224 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 207500.71111111384,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 207507.6228148136 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2663933.6755725075,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2663901.1984732826 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 230769.80085724127,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 230779.70755028067 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2980171.2595744515,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2980223.0085106553 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 47292.895843222206,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 47293.82064148714 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 592814.2809083324,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 592808.2026913335 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 50901.346688594844,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 50902.13821198924 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 667611.0930460303,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 667613.3898139035 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2124189.6170212044,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2124125.0942249554 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2501055.049999934,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2501009.314285696 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "056a2358bdce0147fa2f67536b125c00d61227d9",
          "message": "Benchmarks for sending over UDP and TCP, and for opening records\n\nThree parts of every frame's way that no benchmark measured, so that\nmain has their starting point before they change:\n- SendOverLoopbackUdp: a frame packetized and sent from the same kind\n  of socket as the video's, to another on the computer, datagram by\n  datagram, as the encoder's thread does. Most of it is the system's\n  sendto: some 400 us of the 470 for an 83 KB frame on a Mac, which is\n  what batching the sends would cut. It counts the datagrams, and those\n  the system refused.\n- QueueAndSealForTcp: a frame and two audio packets queued for the TCP\n  writer, taken at once and sealed, all but the socket's write.\n- OpenRecords: the Wi-Fi records a reader thread gets, in 64 KiB\n  pieces, opened and read back as messages: the receiving side, which\n  still allocates for each record and message.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T09:36:51-08:00",
          "tree_id": "b28831f72ae7b0a8fd33c0f8274af3509bea89b5",
          "url": "https://github.com/caigenix/spanly/commit/056a2358bdce0147fa2f67536b125c00d61227d9"
        },
        "date": 1796924409449,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 32.49806415724065,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.48646892919426 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 965.7432711450776,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 965.3114473241128 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17660.437407915357,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17656.776710867263 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 20.31356986290687,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20.309620719537143 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 936.3800728109936,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 936.0889741361738 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 17915.64143710666,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17913.808544387393 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 359.43464202426173,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 359.3330259913897 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 17588.877940014565,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17588.594628341332 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 344875.0825506655,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 344856.26495304063 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5025.435159368989,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5024.646399415098 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 210804.74709123978,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 210794.97581139085 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2587220.2867924767,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2587179.4981131945 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4805.983069999939,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4805.984119999991 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 211248.55512858578,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 211248.68341708515 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2679133.2603773703,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2678942.4603773495 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4777.970479629127,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4777.7720359960995 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 202534.704084814,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 202530.57436857 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2499280.6007067068,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2499193.1130742272 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 40474.61625514496,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 40473.51954732545 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1647813.9859813324,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1647703.6331775696 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 20692872.63636387,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20692510.060605902 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5015.753559999894,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5015.719900000022 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 210492.4924578523,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 210489.51523217894 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2635345.068965483,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2635145.1455939002 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 212178.7461234483,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 212161.58346001757 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2807689.2641509417,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2807691.109433966 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 219358.2248576865,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 219352.19955724408 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2644326.56923077,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2643984.146153855 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 496526.74637214467,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 496524.83552171383 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 6406716.423425974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6406299.225224335 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 20342.865272063755,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20343.544532653454 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 256233.97447119546,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256230.0598103588 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 21755.912053707198,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21755.618919743887 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 282267.0040535128,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 282270.0847182835 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1756021.3390664011,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1755956.4029483902 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 1949521.7122905056,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1949316.4581005978 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "2870bfd1fed783ff4c5f4cff1c3e0871e2415e5d",
          "message": "CI: the documentation, and main's on GitHub Pages\n\nThe docs job makes the documentation for every change with Doxygen's\nwarnings as errors, and keeps it with the run (docs-html). Ubuntu's\nDoxygen is too old for Mermaid, so it takes Doxygen's own Linux build of\n1.18.0, checked against its SHA-256.\n\nFor each commit on main, docs-pages puts it in docs/ on the gh-pages\nbranch, beside the benchmark charts: https://caigenix.github.io/spanly/docs/.\nLike benchmark-pages it runs no code from the repository. It starts\nagain from the branch's new head if benchmark-pages pushed first, makes\nthe branch on a fork's first run, and runs one at a time in order. The\npages say \"main\" instead of the version, so a commit adds only the\npages it changed, or nothing. The site's front page now leads to the\ndocumentation (and the benchmarks), and .nojekyll keeps Pages from\ndropping Doxygen's files whose names start with \"_\".\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-10T10:53:42-08:00",
          "tree_id": "ffc294b7f464d0639d69f3efc9bb31937daa1543",
          "url": "https://github.com/caigenix/spanly/commit/2870bfd1fed783ff4c5f4cff1c3e0871e2415e5d"
        },
        "date": 1796929030910,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 37.102116963483354,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37.09520961536869 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1753.5664280868434,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1753.5162787553793 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 69395.47337104942,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 69364.7428794381 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 19.693521987298617,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19.694095331887116 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1774.1231946463588,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1774.1811103399718 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 65397.167821690164,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65398.07342198891 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 403.0623293751813,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 403.0707464828583 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 33358.691501024994,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33359.20534820535 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 872466.6951672811,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 872445.5885997529 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4866.116095537644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4866.166453247201 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 205986.2138235293,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205991.1988235311 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2613468.3619402885,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2613501.320895522 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4685.119348339743,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4685.3319612055875 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 199684.2842885663,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 199692.1673795271 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2523592.5035971515,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2523607.2733812938 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4638.9483600097765,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4638.930572754915 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 190608.22721088494,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 190603.13387755168 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2416897.5551724504,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2416852.686206896 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 38729.133179240634,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38729.43492377994 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1574488.9258427152,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1574485.0067415547 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 20851074.882353473,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20851148.558823578 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4859.020040010431,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4859.155777218963 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 206026.13584240378,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 206025.58747427215 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2606888.4776118556,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2606828.5037313737 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000",
            "value": 209405.248354279,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 209401.8372232181 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576",
            "value": 2645687.018867918,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2645667.600000022 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 217649.53316723387,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 217660.12862036627 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2692883.6730768615,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2692855.1615384324 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 341647.8094773188,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 341688.6150462956 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 4333554.993788823,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4333502.409937733 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 46559.93217874164,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46559.64826811258 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 589992.0744769886,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 589985.8267782442 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 49753.7072755636,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 49753.75358105224 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 626647.4928571242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 626620.2035714232 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2112847.810240918,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2112709.9457830763 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2481793.4042553445,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2481792.2588652917 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "d9cce75a5bf37d31f39a93c085f594e308e2e188",
          "message": "Forward error correction for UDP video, and sound over UDP as Opus (#8)\n\n* Rebuild lost UDP video datagrams with forward error correction\n\nDevices that set HELLO caps bit 5 get a UDP_OFFER with a flags byte, and\nthen every block of up to 64 data datagrams is followed by Reed-Solomon\nparity datagrams (Cauchy matrix over GF(2^8)), so the device rebuilds lost\nones without a round trip. Parity starts at about 15% and rises 10 points\nper KEYFRAME_REQUEST, up to 50%, easing back 2.5 points every 2 s.\nDevices without the bit get the old datagrams unchanged.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Satisfy cppcheck, clang-tidy and MSVC analysis in the FEC code\n\nThe parity buffer moves to the heap (MSVC flagged 38 KB of stack wherever a\npacketizer lives on one), the tests' random data comes from a seeded helper,\nand their loops use algorithms.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Send UDP video with error correction only, and credit Prachya Saechua\n\nThe app isn't released, so there is no older tablet to keep working:\ndatagrams always carry parity, HELLO capability bit 5 and UDP_OFFER's\nflags byte are gone, and so is the old fragment-only format. A block's\nfirst data shard now sets its parity instead of a cleared buffer being\nadded to. KEYFRAME_REQUEST stays for a block that can't be rebuilt.\n\nFiles touched here name Prachya Saechua (Caigenix) as the copyright\nholder, and their include guards drop the SRC_ prefix.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Name Prachya Saechua in every file, and guards from inside src/\n\nEvery copyright line, the translations' headers, the Debian maintainer\nand the Windows and macOS version info now say Prachya Saechua\n(Caigenix) instead of The Spanly Authors. cpplint now counts include\nguards from src/ (root=src), so every guard drops its SRC_ prefix and\nthe NOLINT lines that stood in for this are gone.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Make parity with PSHUFB and TBL where the CPU has them\n\nWith the constant fixed, each byte's product is two lookups in 16-entry\ntables, which SSSE3, AVX2 and NEON do 16 or 32 bytes at a time. The\nbest the CPU has is picked once at start; the plain code does the last\nfew bytes and the CPUs without them, and a test checks every constant\nand several lengths against it byte for byte. A 1 MB keyframe with 15%\nparity goes from about 10.8 ms to 5.0 ms here (AVX2), 23.4 ms to 7.4 ms\nat 50%.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Build the nibble tables with size_t indexes, for MSVC's analysis\n\nMSVC's /analyze read v << 4 on an unsigned as a possible overflow\nbefore widening to an index (C6297), and CI treats that as an error.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Send the computer's sound as Opus, over UDP with parity on Wi-Fi\n\nAUDIO is now one Opus packet per 10 ms (48 kHz stereo, restricted\nlow-delay mode, variable rate up to 128 kbit/s): about 0.13 Mbit/s\ninstead of 1.5 for PCM. On Wi-Fi it goes over UDP like the video, each\npacket a message of its own with one parity datagram (a copy), from its\nown packetizer whose sequence numbers start at 2^63, so a frame going\nout never holds the sound up and no nonce repeats. USB and the computer\nviewer get the same packets over their links.\n\nlibopus comes from vcpkg; the universal Mac triplet builds it without\nintrinsics, which can't target both architectures at once.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Keep the sound decoder's buffer on the heap, and sum packet sizes with accumulate\n\nFor MSVC's stack check (C6262) and cppcheck (useStlAlgorithm) in the new\naudio test.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Start video and sound on UDP, and drop back to TCP when UDP goes quiet\n\nThe host answers each UDP registration with a ping, and moves video and\nsound to UDP only once the tablet says it hears them, so UDP works both\nways first. At the start it holds them for up to 0.5 s for that, then\nuses TCP. A tablet that hears nothing over UDP for 1.5 s sends UDP_LOST;\nthe host goes back to TCP until the pings get through again. Each switch\nwaits for a keyframe, asked for at once.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Make the UDP test tablet's socket helpers const, for cppcheck\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-18T14:02:53Z",
          "tree_id": "e1ec221ac81d44476f8c7e0d78e942d46d586366",
          "url": "https://github.com/caigenix/spanly/commit/d9cce75a5bf37d31f39a93c085f594e308e2e188"
        },
        "date": 1797602855207,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 58.521103493737826,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 58.50236419438943 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1487.413165414742,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1486.864940491102 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22538.636624254985,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22531.593042357836 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 25.300213275136183,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25.29803835061829 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1463.1903414612116,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1462.6196158901325 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22474.599262584095,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22454.14475793528 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 625.4770730002458,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 625.1963455525793 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29070.10493698807,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29059.387472445203 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 423181.67634604796,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 423170.3478523912 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5699.2478472878265,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5698.285087576252 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 237565.18573853924,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237516.54838709743 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2999446.8326180526,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2999365.2145922724 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5551.007902947391,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5550.726342630003 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 236561.9905533103,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 236550.43184885214 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2989485.9871795205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2989332.1794871944 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5407.496402044422,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5407.295464723048 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 224346.4539916596,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 224337.12151330584 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2837222.6963562565,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2836970.1255060267 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44920.520379998925,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44917.558572437316 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1848112.1609498418,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1847900.8469656997 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23409771.09999945,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23409028.066666808 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5587.788780456622,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5587.214233320612 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 237126.04170905254,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237104.2282129496 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2999693.846153892,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2999422.0897436356 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 334.14364848537963,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334.11651528032513 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 47.05941308497232,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 47.05541870773602 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.301302048850545,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.29987128973159 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 303816.5674620423,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 303800.28242949944 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3965245.197740049,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3964936.8531072796 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5955383.661017054,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5954774.966101716 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 249988.80399857293,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 249965.52445555181 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3037546.04329009,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3037244.2467532535 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 625176.4714797441,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 625212.703208656 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8045886.022989176,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8045458.563219589 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45481.28535238508,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45478.69710945137 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574283.9623259588,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574232.9254709238 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48402.70970422992,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48399.12765810082 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 617594.5454545588,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 617529.9505737037 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2383086.6041668253,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2383007.576388923 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2796446.169884304,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2796186.0888031432 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "565596c9adcf86acc4fce483a788244d87f2d584",
          "message": "Send each slice as it is encoded, and input over UDP with copies (#10)\n\n* Send each slice as it's encoded, and input over UDP with copies\n\nFRAME_PART (44): where a Windows hardware H.264 encoder can hand a\npicture over slice by slice (AVEncSliceGenerationMode), each of four\nslices goes out as soon as it is encoded, so the network carries the top\nof the picture while the encoder works on the bottom. The viewer joins a\nframe's parts and decodes it on the last one.\n\nInput over UDP: once UDP works, the tablet sends each input message over\nTCP and as a datagram carrying it and the two before it (key \"spanly udp\nc2s\"). The host numbers input on both paths and plays each one once, in\norder, from whichever path brings it first.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Satisfy cppcheck and clang-tidy, and forget input that came early once it is played\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Never wait to send a UDP datagram: drop it when the system's queue is full\n\nThe encoder and capture threads send the video and sound datagrams\nthemselves. On a blocking socket a full send queue held them up (on\nLinux) until Wi-Fi caught up; now the datagram is dropped and counted,\nand the parity or a keyframe request covers it.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-19T04:06:31Z",
          "tree_id": "6b2061f082b178e3e6ce603ff974db2b61623734",
          "url": "https://github.com/caigenix/spanly/commit/565596c9adcf86acc4fce483a788244d87f2d584"
        },
        "date": 1797653416761,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 35.61351641684645,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35.60491326322272 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1027.0933406504223,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1027.0437295698025 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 19844.26505068844,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19839.43430367557 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 16.097206646614957,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16.09301271621857 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 972.4190216558178,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 972.1531150035013 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 18579.651934295867,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 18578.392881146254 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 368.2593801979804,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 368.15001252927385 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 18092.77448267135,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 18084.601091786222 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 348664.262230925,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 348640.8277886488 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5298.801385576396,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5298.6238273707995 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 219474.0907967835,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 219464.23316862195 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2754397.76799999,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2754182.716000003 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5288.473186375171,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5288.359797583101 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 227217.2063282774,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 227206.74620962553 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2850026.4081632234,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2849854.6979591893 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5098.414694698784,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5098.147631854889 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 212524.96043696083,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 212505.65574254544 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2704093.4824902415,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2703817.4357976867 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 42521.54975589233,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42519.914652522224 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1758527.6426798918,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1758494.761786595 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23929717.161290534,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23928233.064516515 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5656.4583453539035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5655.951870688057 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 240653.41895701303,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 240640.49929527947 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3134816.6000000173,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3134676.9347826387 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 347.4246300811644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 347.4103595184623 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 42.09566795650791,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42.0940011503405 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 26.665566377200633,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26.665226678519314 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 306759.6842800488,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 306739.302069572 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4200672.439306331,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4200264.144508642 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5975587.415254155,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5974607.58474578 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 269458.17714923935,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 269451.81801265455 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3263923.435185305,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3263668.226851826 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 706491.0846775633,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 706475.9848790477 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9049819.10256252,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9049498.243589172 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 30449.946557085168,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30448.221457129537 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 380809.0566143496,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 380782.39573992067 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 32521.69146108224,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32519.61838362168 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 412935.06647400523,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 412890.53757225245 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2206695.2538700528,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2206372.0371517604 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2446715.331010445,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2446526.3344948487 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "noreply@anthropic.com",
            "name": "Claude",
            "username": "claude"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "7b15fe42507f9928f3a3d72bd3f8bdb695a5ac27",
          "message": "Fuzz seeds for every input message, and PEN's seed in its 22-byte layout\n\nThe reader's seeds had none for KEY, MOUSE, WHEEL, TOUCHES, SET_MODE and\nSET_DISPLAY_OPTIONS, and PEN's was the old 14-byte layout, which the reader\nnow skips: the fuzzer started without reaching those parsers. Two more seeds\ncarry NaN and infinite floats.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01D3D4zf9Y3yfccKb8YWogB8",
          "timestamp": "2026-12-19T13:24:29+07:00",
          "tree_id": "053c9bc9cf0f9ab6dd8c578bf984ccae2d2b4973",
          "url": "https://github.com/caigenix/spanly/commit/7b15fe42507f9928f3a3d72bd3f8bdb695a5ac27"
        },
        "date": 1797661710434,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 65.17110337071814,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65.17045411132634 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1678.8979486270678,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1678.8481897819315 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 35710.44447270688,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35708.96525410796 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 26.767197516920874,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26.765626414969073 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1653.3952980466663,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1653.324542328428 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 35388.95990876803,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35386.6541814495 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 660.0072629757935,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 659.967106577088 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 35133.42508184326,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35131.61621757744 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 651892.0402245105,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 651846.4873713731 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6170.836235737448,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6170.4003997041755 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 254758.80218579102,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 254747.73661202256 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3224827.9815668175,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3224807.2903225683 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5934.922785088866,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5934.56098944834 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 253015.77890173663,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 253000.74385838112 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3197424.926940598,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3197241.474885841 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5857.109101404656,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5857.04177159065 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 242142.0550172981,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242140.49065744103 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3071600.7456140216,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3071469.328947342 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 48771.66081626959,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48768.77984398924 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1998370.6942857031,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1998238.7885714355 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 25610681.2962971,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25609117.999999747 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6345.052089461696,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6344.083895259865 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 265904.324838342,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 265866.8858881664 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3358504.2392344214,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3358371.980861254 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 497.37847901966677,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 497.3500254163572 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 54.36343249948568,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.3602758202842 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 38.23403454736645,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38.23262724946742 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 335519.97934678325,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 335513.4673390953 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4389416.231250109,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4389236.931250018 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6641954.114285552,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6641862.876190478 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 280940.06270095817,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 280931.0040192934 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3422171.751219594,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3422052.082926853 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 714133.3785714393,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 714186.5520409996 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9177441.578948356,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9177291.684210332 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51873.88358297605,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51873.663873646794 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 654756.2018691502,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 654741.6140186811 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55233.093510394756,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55231.57426290567 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 722664.8398760131,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 722654.0692148972 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2655466.727611886,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2655327.8544776 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3486107.368159149,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3485996.7064676597 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "565089a006848bbd7b221d0f7a539970d7f38f3b",
          "message": "Mbed TLS 3.6.8, and vcpkg's baseline at 5e41406 (#14)\n\nMbed TLS 3.6.8 fixes the advisories of 2026-11, among them a TLS 1.3\nticket accepted in TLS 1.2 resumption (CVE-2026-93831), a TLS 1.3\nhandshake without keying material (CVE-2026-115490), an ECJPAKE buffer\noverflow (CVE-2026-90469) and Spectre v1 leaks in ECDSA, ECC and the\nciphers (CVE-2026-93835, CVE-2026-93842, CVE-2026-93833). Its archive's\nSHA512 is the one vcpkg's own port has; enable-pthread.patch applies\nunchanged.\n\nvcpkg's baseline moves from aa51188 (2026-12-03) to 5e41406\n(2026-12-20). gtest (1.18.0), benchmark (1.10.0), opus (1.6.1) and\nlibusb (1.0.30) keep their versions; vcpkg's own mbedtls port is now\n3.6.8, the same as the overlay.\n\n\nClaude-Session: https://claude.ai/code/session_01D3D4zggrFsxnajhAp3yPC2\n\nCo-authored-by: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-21T18:09:07Z",
          "tree_id": "da0f7b05c6e1147c565c540ff45592be8055a8ac",
          "url": "https://github.com/caigenix/spanly/commit/565089a006848bbd7b221d0f7a539970d7f38f3b"
        },
        "date": 1797876881052,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 40.257892519799626,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 40.23096176566769 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1618.4000733772978,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1617.8543228739761 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 31573.58819000908,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31565.383552959298 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 15.174426989764129,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 15.167660722330064 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1624.6586884819496,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1623.9256286908476 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 31604.126724876307,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31594.683481880184 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 393.8063168056605,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 393.72053301805676 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 31684.059540531696,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31683.078254565226 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 843885.7761193991,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 843841.3942786071 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4550.1319492262755,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4549.201620132783 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 187054.03554251132,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 187043.71084981386 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2370850.274576434,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2370637.691525412 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4382.886303437155,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4382.693557173921 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 185726.94108279696,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 185713.16454352357 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2347631.620805626,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2347177.322147646 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4323.385162633036,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4323.2935360559 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 176780.6961577235,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 176772.13473205193 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2242022.9294871553,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2241874.6891025384 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 36030.956846001915,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 36029.258152453476 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1461602.6346556374,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1461526.442588728 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 19542071.97222028,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19541169.97222223 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4551.424995129581,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4550.471140983189 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 191530.81285910163,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 191519.55376196819 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2425713.784722363,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2425491.1944444505 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 406.81612229493015,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 406.80005505111416 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 57.464401626522104,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57.463440370471176 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 37.24387080705052,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37.24301587233162 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 245176.85059480905,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 245167.7302309318 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3234475.8611112973,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3234400.2824074426 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4966074.021276558,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4965836.716312038 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 202592.85685308822,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 202585.2167487706 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2520298.266187356,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2520198.499999987 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 361153.26897153945,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 361166.6732060431 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 4692733.939599284,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4692750.2684573345 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 29053.25871803736,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29052.637495848427 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 379928.19381107844,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 379919.95331162034 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 32180.52974165399,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32179.834145445006 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 438238.83844707545,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 438231.44333123986 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1990559.1054130078,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1990515.256410225 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2350089.30536918,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2349966.060402709 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "6db50bea253ecbb51bea3bd9c38bf9c406bac645",
          "message": "CI: our own CMake and benchmark actions (caigenix/actions), and a vcpkg cache that hits again (#15)\n\nThe workflows use only actions published by GitHub, Mozilla or Microsoft, and our own: setup-cmake and\nbenchmark come from caigenix/actions, pinned to a full commit SHA. actions-check fails on any other.\nvcpkg-cache has CMake's version in its key, so a new CMake no longer hits a cache it can't use.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-22T23:41:19+07:00",
          "tree_id": "7ad75637ed51a5514a36826c5e8b99c4f5554ac2",
          "url": "https://github.com/caigenix/spanly/commit/6db50bea253ecbb51bea3bd9c38bf9c406bac645"
        },
        "date": 1797958004045,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 65.6156512482132,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65.60522913876846 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1680.445217633763,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1680.3099460904773 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 28343.090476769692,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28338.613786936556 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 26.90245633601728,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26.900332149886196 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1652.7015182794755,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1652.470173534514 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 28224.159093663788,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28216.1830041601 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 660.635750178532,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 660.2924453647405 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 34905.44520342955,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34901.88776426 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 535601.0704777113,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 535504.8332028174 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6207.216533654609,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6206.69249847204 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 256443.26319646608,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256410.31231671438 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3256761.9581395457,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3256439.939534888 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5979.556760220499,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5979.192097056697 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 255361.20240698842,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 255328.11451495183 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3226781.972350343,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3226549.0691244216 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5920.558171768725,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5920.0760129139335 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 243187.49531087402,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 243174.75651267875 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3087386.339207205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3087117.2378854835 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 49244.59687631615,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 49239.8862389193 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 2010566.5890804534,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2010475.2471264373 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 25953120.814813666,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25950315.703703888 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6143.167065362725,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6142.468664251054 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 263162.9785067868,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 263138.9087481146 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3313778.862559448,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3313311.01421803 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 500.4535101606225,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 500.396327945368 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 54.457789905259844,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.45237930802724 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 38.20258572441603,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38.200318117274215 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 334509.5750478061,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334484.76290630817 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4375620.218750242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4375378.612499947 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6645249.076190598,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6644747.9142857175 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 277059.6791930401,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 277040.48061709024 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3359570.3413461954,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3359207.754807691 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 715831.6044843601,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 715801.6829762581 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9202641.236842025,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9202239.723683866 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51917.66259982154,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51915.02062999166 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 657032.3127340806,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 656998.7153558112 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55340.30137740949,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55337.11255411338 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 717428.8222452952,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 717399.6309771335 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2642314.8803089773,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2642088.2664092546 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3468962.5693068476,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3468710.7128713476 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "58863d031a77bcef39e5f5e5d4c34b8dba14f7c6",
          "message": "A device's HELLO and SHARE_SIZE name a screen a device can have (#16)\n\nCo-Authored-By: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-23T00:37:34+07:00",
          "tree_id": "b377657103c763d6884cdb7b28cabcbad3039a25",
          "url": "https://github.com/caigenix/spanly/commit/58863d031a77bcef39e5f5e5d4c34b8dba14f7c6"
        },
        "date": 1797963205788,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 33.148887211716875,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33.14813853409678 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 939.1608812794954,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 939.0319319982636 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17281.65196781455,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17281.07713250846 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 13.691116008203773,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 13.689980754904614 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 871.5999265828048,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 871.4346985904627 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 17157.167874612867,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17155.973621533063 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 325.53547404895227,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 325.5095833916956 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 16420.07404105545,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16419.450418323955 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 328964.72363465227,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 328954.32815442595 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4879.637521345633,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4879.509433570942 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 204156.32238372386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204143.12267441896 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2567140.221830965,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2566920.5492957793 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4772.019000870327,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4771.864369016535 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 202897.9336231907,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 202899.3684057966 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2564650.0415094136,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2564319.181132056 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4635.895571681439,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4635.572582714374 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 193290.48662952447,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 193284.06490250607 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2450072.09507034,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2449952.9964788444 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 37690.89314261601,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37690.22770298684 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1569911.7539863354,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1569905.2870159391 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 19879414.171428572,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19878185.800000176 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4655.27941904604,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4655.140478626827 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 198892.80203193089,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 198885.0783744566 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2505367.028673885,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2505278.996415808 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 277.1637301712061,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 277.15249646640603 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 34.88235852619364,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34.8813086654559 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 22.5470931530568,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22.546502174967163 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 261514.3252480674,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 261505.93899302132 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3366196.198067577,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3366039.3864734434 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4784314.095890371,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4784241.061643812 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 213625.3981395416,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 213626.68806201438 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2611034.3295880533,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2610804.610486884 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 571579.4054507574,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 571576.4616022988 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7169241.947918201,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7168816.54166531 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 21314.780973451365,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21314.25221238896 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 266185.95133255783,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 266179.5581305583 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 22439.493116757843,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22439.1984560959 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 305952.1629445824,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 305950.21174525016 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1634200.9373493986,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1634070.6722891661 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 1841550.1440000148,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1841377.432000021 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "1fdd8cabc6acbcde78b548f8d52739275169f06a",
          "message": "Dependabot for GitHub Actions, each pinned to a full commit SHA (#17)\n\nCo-Authored-By: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-23T00:37:49+07:00",
          "tree_id": "3ce6b23eef78a36e63ecd3eeae71fca0f43278a9",
          "url": "https://github.com/caigenix/spanly/commit/1fdd8cabc6acbcde78b548f8d52739275169f06a"
        },
        "date": 1797963563184,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 58.3132663160243,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 58.30992420029018 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1846.565177577062,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1846.319461964352 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 65621.93738836561,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65608.42436777274 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 22.654203932360275,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22.653883738170826 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1829.5103613184706,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1828.616436313408 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 65001.73851029676,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 64997.98154190336 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 545.4364468037007,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 545.3847634393467 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 35715.40758511504,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35708.799652901995 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 1226278.7813620672,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1226166.9677419313 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5351.040609874449,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5350.7856110596995 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 220383.13777917888,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 220373.34476250358 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2805521.8755019973,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2805319.6746988045 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5133.614447319958,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5133.324657805437 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 219054.91460744658,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 219039.04691898596 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2766973.343873567,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2766809.6442687595 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5023.174263138417,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5023.134002196076 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 205974.70629783027,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205964.26456739294 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2622942.1872660103,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2622764.606741583 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 41985.97471085175,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 41982.73242643957 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1695890.7111649457,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1695721.4004854325 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23140538.766667377,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23138730.53333329 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5178.984334957871,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5178.656657828109 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 219361.98621554248,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 219353.3417919795 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2775040.9365078593,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2774941.3769841436 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 558.4898452702248,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 558.4645364205593 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 72.70739906721164,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 72.70267290646733 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 49.7120201750051,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 49.70852803505029 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 290664.59633789293,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 290632.85101955774 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3844076.7417581566,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3844028.175824153 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5917847.881355806,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5917480.0762711875 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 231788.4201986823,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 231778.62980132233 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2860937.7591836313,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2860912.9020408345 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 494735.1712671008,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 494770.513092704 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 6443197.614679851,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6443305.055045249 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 48328.756762352066,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48328.11585702491 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 609102.6354166671,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 609080.355902779 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 51737.68222780289,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51735.26340670761 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 714851.5367346971,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 714814.6142857077 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2720843.453124955,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2720627.980468793 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3138054.077625577,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3137828.8036529743 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "50d7456c5d8d8cd2886fb4f721ed742463f43cee",
          "message": "Screen readers read the address box's label on Linux and Mac; docs for the menu and the Windows log (#13)\n\nCo-Authored-By: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-23T00:38:03+07:00",
          "tree_id": "baad2beb2e81747e739345d7a48b97e2164cb824",
          "url": "https://github.com/caigenix/spanly/commit/50d7456c5d8d8cd2886fb4f721ed742463f43cee"
        },
        "date": 1797964353534,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 57.212968666295566,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57.19273288516697 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1489.6495213422163,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1489.5895493403782 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22274.309884720737,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22273.15021336221 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 23.871558258748387,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23.869891035798037 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1467.4680845721546,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1467.365664787052 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22219.22621887191,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22218.105174442655 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 615.6204727732826,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 615.5857867028082 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29239.608837129934,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29238.446994348335 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 427735.996361427,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 427707.6840509438 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5639.826145346572,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5638.763194505883 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234390.02252559765,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234379.40784982816 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2966267.8940677554,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2966087.233050852 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5470.808254742866,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5470.654170381129 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 233353.7300899707,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 233336.18227257478 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2948564.0630252133,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2948308.869747895 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5382.653017920724,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5382.3019304544405 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223313.69674744707,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223291.86894132668 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2825052.5967741674,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2824841.3024193663 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44671.11061323759,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44670.56855716255 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1841378.0052910205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1841259.8703703578 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23367709.366666622,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23367413.633333456 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5553.133481338472,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5552.917477799188 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 234652.39121690104,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234644.60643647533 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2972976.782978747,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2972781.238297847 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 334.976055284917,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334.9645973627702 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 46.95325122734449,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.951829845232666 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.458992301910335,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.45644221539293 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 300091.0454350557,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 300084.8126875269 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3930117.230337092,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3929912.0617977157 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5899317.093220386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5899124.067796553 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 247508.65606221402,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247498.90067161567 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3010092.1120690024,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3009822.7499999846 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 619818.524358422,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 619870.6439330827 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8018087.333332578,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8017978.034485495 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45588.46507376998,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45587.41095443347 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574690.2260442242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574665.9262899215 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48379.878376516586,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48378.30657387118 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 617672.513181018,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 617624.086116012 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2496179.484536075,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2495949.8900343566 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2772671.138461537,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2772427.3576923185 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "36c4d6368e92ade2533000b68d7f911efcf4e8bc",
          "message": "Report test coverage in CI (#11)\n\nCo-Authored-By: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-23T01:06:48+07:00",
          "tree_id": "6e56ee87e09d3302ca4aa73ea1d023695514bf18",
          "url": "https://github.com/caigenix/spanly/commit/36c4d6368e92ade2533000b68d7f911efcf4e8bc"
        },
        "date": 1797964373291,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 55.37610759272835,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55.37431487229137 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 2042.7637885526879,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2042.6196689755736 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 30327.1979071678,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30324.68012678561 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 21.667204279060222,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21.66561495003398 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 2050.994037753084,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2050.916346981693 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 30535.761923428625,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30534.709220784804 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 518.5536472430531,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 518.5366081348086 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 39943.19561253661,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39941.53225071226 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 983503.028943524,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 983471.7973950816 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5631.611442538174,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5631.537538793023 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 238425.61546535953,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238409.1091672494 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3022974.1125541804,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3022923.926406917 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5421.925588164376,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5421.745248620077 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 231264.37318361545,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 231257.12813738393 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2919730.736401594,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2919564.9456066918 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5343.354417632461,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5343.084705936219 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 219863.35388486338,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 219842.9512425269 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2783230.087649294,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2783159.1673306883 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44860.680626247755,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44860.1599768057 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1837663.8880209427,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1837564.0078125051 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 24275451.68965567,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24273131.41379273 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5677.46190620666,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5676.204388719829 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 239124.50562564298,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 239104.7753153747 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3034000.844155743,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3033799.307359341 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 514.8190198676932,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 514.7760114568927 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 64.13317261368903,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 64.13035685971832 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 48.6423880268895,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48.63952394469259 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 304117.9473455005,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 304111.89425587293 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4012197.0057472265,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4012129.126436758 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6225265.840707915,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6224918.991150556 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 252561.86594593633,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 252552.44036035953 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3117634.1422221614,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3117478.475555547 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 488334.0689413816,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 488370.33565466123 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 6390465.085709842,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6390412.647620348 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 53598.684453875525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 53596.673387401446 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 662069.6839080529,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 662027.3534482752 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 58269.01882914326,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 58267.49037987215 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 735747.5503212244,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 735639.5749464857 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2479644.71631206,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2479582.8333333693 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2955408.337552811,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2954853.1139240502 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "f0c08d2a4d347f8dbd12f6fed7f5cd35b10a3e0b",
          "message": "CI: a new push to a pull request cancels its older run (#18)\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-23T01:39:59+07:00",
          "tree_id": "7f409c4ee76f3b129aa6e52ea031d7c10315f9a5",
          "url": "https://github.com/caigenix/spanly/commit/f0c08d2a4d347f8dbd12f6fed7f5cd35b10a3e0b"
        },
        "date": 1797965112673,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 57.537647548888074,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57.532049597820375 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1488.4476235941274,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1488.1451683542966 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22453.86120449543,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22449.846092274205 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 27.819190833861427,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 27.820117333466374 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1474.7089096096277,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1474.5786419623037 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22422.103224145427,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22420.06744320743 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 607.3693264056699,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 607.3185748318886 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 28745.005086136087,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28741.740442986156 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 432426.206388211,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 432381.91769041744 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5641.165310344221,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5640.007228353219 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234439.3549144612,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234411.16739349283 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2971249.762711865,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2970839.5932203336 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5471.66090354855,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5471.183883070219 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 233399.85038320435,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 233380.03265578006 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2949920.0084388386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2949647.5316455453 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5388.367439783814,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5387.771875264641 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223633.38798338035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223623.1665068727 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2835783.926530599,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2835491.7387754796 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44754.050980641856,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44750.20315594446 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1850777.4854881377,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1850594.395778346 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23640048.033333488,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23637038.466666616 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5534.484144915603,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5534.0710200340745 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 234767.1062332482,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234740.44302949012 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2976728.5872340603,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2976413.621276601 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 334.10066822087623,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334.07842448482364 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 47.000566920421065,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.99530725575482 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.27677434180128,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.27267087401786 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 299982.86921098636,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 299967.25986278016 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3935681.6779660746,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3935497.3728813743 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6013141.0000000205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6012678.879310291 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 247477.29600847623,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247462.1670787701 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3017165.8750000587,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3017030.017241361 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 619414.5600702977,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 619418.4151944423 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8123955.720929305,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8123528.127905495 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45521.48961578402,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45518.28861630469 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574353.5592105094,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574319.7993420882 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48300.40565127398,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48296.23004824182 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 618517.5114436683,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 618472.5316901377 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2758404.157480336,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2758154.0629922114 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3051478.1238937546,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3051266.628318672 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "df27491d452208aa5c43581fbf714a70bb27bae9",
          "message": "Limits on what Spanly keeps for other devices, and a private settings file on Linux (#26)\n\n* The viewer remembers at most 64 computers nearby, and their names stay on one line\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* On Linux the settings file is at mode 0600, in a folder at 0700\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* A connection has 5 s for its first record, of at most 64 KiB, and at most 64 wait at once\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* A picture sent in parts is no larger than a record\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* The settings test in clang-format 23's layout, with the guide's name for its constant\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-23T15:52:25+07:00",
          "tree_id": "e2f783d7fd36a16fd292318c0d1a3eb977fe7ba8",
          "url": "https://github.com/caigenix/spanly/commit/df27491d452208aa5c43581fbf714a70bb27bae9"
        },
        "date": 1798017247708,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 65.53109772391213,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65.51414329559046 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1696.7253080577725,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1696.3108678032884 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 35312.98552843825,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35310.60392295279 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 26.930106018664173,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26.928984836843266 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1653.0693861431264,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1652.9873619785715 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 35197.81930680629,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35196.08858594503 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 658.6500860838911,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 658.6264484684764 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 34812.043698733076,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34810.99239373601 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 648790.7942539455,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 648773.7951807256 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6208.882156492701,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6208.665940276598 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 256567.6312316795,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256559.79398827 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3255241.5069767185,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3255044.823255824 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5980.830153324939,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5980.7176409186195 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 255340.64950712296,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 255324.88901058963 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3230178.400000103,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3230092.176744161 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5927.15394837087,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5926.807575116379 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 243083.33379598302,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 243069.9826509348 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3083596.6387666613,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3083505.819383274 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 49156.44018533915,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 49154.08719460807 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 2012745.3448275507,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2012606.6551724183 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 25721273.70370304,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25720735.92592603 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6146.389493706529,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6146.079266154768 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 262916.76934635814,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 262908.95980465855 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3314074.9431279656,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3313946.398104224 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 496.5473011808946,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 496.5292623992667 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 54.36895164363282,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.36698312744763 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 38.20848947271695,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38.20755248628195 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 334243.73842480907,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334237.76563245914 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4369574.34374996,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4369452.181250023 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6658361.745282818,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6658142.4716980355 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 277601.5903328095,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 277589.99247226684 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3353356.751196072,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3353295.2153109633 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 717113.4051010103,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 717178.9734695228 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9197703.723687386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9196902.223681932 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51951.14985953067,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51948.11074966703 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 655099.6832240068,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 655082.3139643983 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55182.63075470255,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55180.48973007056 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 714974.1484535809,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 714943.9298968994 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2593310.522222383,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2591946.8851851784 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3455875.014778178,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3455723.911330106 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "49699333+dependabot[bot]@users.noreply.github.com",
            "name": "dependabot[bot]",
            "username": "dependabot[bot]"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "90216f4543eb60a2c93b93dc3946ef2f5e4c1343",
          "message": "Bump actions/cache from 4.3.0 to 6.1.0 (#19)\n\nBumps [actions/cache](https://github.com/actions/cache) from 4.3.0 to 6.1.0.\n- [Release notes](https://github.com/actions/cache/releases)\n- [Changelog](https://github.com/actions/cache/blob/main/RELEASES.md)\n- [Commits](https://github.com/actions/cache/compare/0057852bfaa89a56745cba8c7296529d2fc39830...55cc8345863c7cc4c66a329aec7e433d2d1c52a9)\n\n---\nupdated-dependencies:\n- dependency-name: actions/cache\n  dependency-version: 6.1.0\n  dependency-type: direct:production\n  update-type: version-update:semver-major\n...\n\nSigned-off-by: dependabot[bot] <support@github.com>\nCo-authored-by: dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>",
          "timestamp": "2026-12-23T15:52:35+07:00",
          "tree_id": "1e54800919f5da14a3b3cecc8cd4d76018bc0546",
          "url": "https://github.com/caigenix/spanly/commit/90216f4543eb60a2c93b93dc3946ef2f5e4c1343"
        },
        "date": 1798017262565,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 56.94611912898862,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 56.937054993564075 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1487.2664706119933,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1487.1447785028815 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22238.124912726384,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22236.254427166 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 24.345501016153175,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24.341239716455007 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1466.483509350851,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1466.3257007897737 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22145.937910258588,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22144.118852069165 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 608.9093175784678,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 608.8591570801435 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29061.62894572672,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29058.560989810874 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 429621.3984136653,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 429566.14338010794 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5638.375066415594,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5637.5856236616455 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234442.66365158925,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234430.39028475838 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2964216.07627117,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2963976.677966088 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5468.615001719106,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5468.440940205656 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 233214.55514828558,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 233199.9103632133 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2950925.4957982944,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2950739.0336134275 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5386.058665190145,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5385.488725331883 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223384.03830194622,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223373.68624321846 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2825430.0809716894,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2825251.5708501907 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44693.4451040463,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44691.008042895635 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1838698.3578947168,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1838533.7447368423 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23402125.166666113,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23399432.50000023 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5533.570865332819,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5532.274959704192 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 234631.0680066989,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234604.44489112002 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2974240.8340424886,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2974029.748936162 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 334.5321822816642,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334.5121685739049 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 47.003497599502126,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.9997189830763 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.27685267467527,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.274019958186834 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 299960.37933989975,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 299929.6129447101 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3922508.3651685417,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3922174.488764086 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5991081.435897487,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5990654.837606816 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 247516.6067137788,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247499.29611307467 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3010228.2060085526,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3009839.2703862274 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 620501.9386121768,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 620507.790924975 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8089499.655172219,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8088683.36781594 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45556.936583149174,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45554.36187199819 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 577153.9664484381,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 577114.0114566269 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48347.90800634497,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48342.18743534841 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 618558.4823633042,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 618529.9902998168 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2632119.6344086626,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2631921.451612852 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2895982.3214285458,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2895421.841269838 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "49699333+dependabot[bot]@users.noreply.github.com",
            "name": "dependabot[bot]",
            "username": "dependabot[bot]"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "23ffb1bf9d4fa8fa4d3126c52f32a264dc13a3ef",
          "message": "Bump actions/cache from 4.3.0 to 6.1.0 in /.github/actions/vcpkg-cache (#24)\n\nBumps [actions/cache](https://github.com/actions/cache) from 4.3.0 to 6.1.0.\n- [Release notes](https://github.com/actions/cache/releases)\n- [Changelog](https://github.com/actions/cache/blob/main/RELEASES.md)\n- [Commits](https://github.com/actions/cache/compare/0057852bfaa89a56745cba8c7296529d2fc39830...55cc8345863c7cc4c66a329aec7e433d2d1c52a9)\n\n---\nupdated-dependencies:\n- dependency-name: actions/cache\n  dependency-version: 6.1.0\n  dependency-type: direct:production\n  update-type: version-update:semver-major\n...\n\nSigned-off-by: dependabot[bot] <support@github.com>\nCo-authored-by: dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>",
          "timestamp": "2026-12-23T15:52:43+07:00",
          "tree_id": "fd77faa0262510251a7bf876882bb582a90e2707",
          "url": "https://github.com/caigenix/spanly/commit/23ffb1bf9d4fa8fa4d3126c52f32a264dc13a3ef"
        },
        "date": 1798017275507,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 49.881485852394526,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 49.870364811984274 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 2119.5538817971833,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2119.3906652486594 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 42173.4608006672,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42171.212141070006 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 20.19085357302213,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20.190146014201538 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 2115.981064221075,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2115.9010310152908 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 41518.79865851514,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 41517.864308185366 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 477.83842577544084,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 477.8282783682116 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 40698.03587417888,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 40698.46148031867 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 1013222.6149425383,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1013174.8994252894 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5842.76563490204,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5842.467454387779 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 246168.20000000042,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 246159.9394366197 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3121892.0357143353,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3121845.513392848 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5611.296047233747,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5611.030212841255 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 238865.00988075027,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238862.1867120949 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3015974.1034482997,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3015825.689655167 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5530.761335968383,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5530.736909090914 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 227057.46069233568,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 227057.6101585241 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2875611.847736678,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2875467.193415608 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 46525.8173261748,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46523.99516139737 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1879372.1635388988,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1879250.3941018847 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 24814222.9642855,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24814461.92857157 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5846.643063571753,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5846.28305391074 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 246517.4532677391,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 246492.04919184832 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3113941.3866666625,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3113671.7466666317 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 530.1761851490529,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 530.1626716661766 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 66.20158521171648,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 66.19757396280322 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 52.87040356618519,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 52.865764665824294 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 317051.91885766294,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 317045.7488667227 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4179261.3772455244,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4179248.5988024175 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6681085.905660426,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6680699.990566097 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 260532.94421718456,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 260522.4570472319 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3209932.811926623,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3209797.981651368 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 502669.3256819543,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 502693.4002867476 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 6564014.226415901,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6563817.462263391 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 55525.25562956005,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55523.42824294306 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 693284.9560975528,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 693277.969756104 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 59285.069587628495,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 59283.89785223312 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 763412.1301518477,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 763388.0856832962 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2549068.543795643,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2548552.875912384 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2996162.137338989,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2996108.206008598 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "49699333+dependabot[bot]@users.noreply.github.com",
            "name": "dependabot[bot]",
            "username": "dependabot[bot]"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "5d5971e1e079e872e6409e086c33dc321cde0c89",
          "message": "Bump actions/upload-artifact from 5.0.0 to 7.0.2 (#20)\n\nBumps [actions/upload-artifact](https://github.com/actions/upload-artifact) from 5.0.0 to 7.0.2.\n- [Release notes](https://github.com/actions/upload-artifact/releases)\n- [Commits](https://github.com/actions/upload-artifact/compare/330a01c490aca151604b8cf639adc76d48f6c5d4...cf430e030ddbb5b0abf93d22962f4752f3646cd9)\n\n---\nupdated-dependencies:\n- dependency-name: actions/upload-artifact\n  dependency-version: 7.0.2\n  dependency-type: direct:production\n  update-type: version-update:semver-major\n...\n\nSigned-off-by: dependabot[bot] <support@github.com>\nCo-authored-by: dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>",
          "timestamp": "2026-12-23T15:52:52+07:00",
          "tree_id": "9b73c74f731e9079dc74d3ebd820ad06decb3e39",
          "url": "https://github.com/caigenix/spanly/commit/5d5971e1e079e872e6409e086c33dc321cde0c89"
        },
        "date": 1798017278507,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 56.97858631920055,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 56.97017703189637 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1486.156202228611,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1485.9651506679224 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22323.31141217745,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22319.47838699389 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 25.50454472381623,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25.501922006497697 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1463.0160192315018,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1462.9343001006232 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22176.021518344663,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22175.086390757882 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 606.8670786134605,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 606.8549943778116 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 29039.58561658026,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 29036.349098445633 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 421688.10576923226,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 421646.9927884603 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5635.246299904963,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5634.220097273426 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234394.59738955763,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234385.98393574427 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2967572.8093219954,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2967437.940677984 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5470.962303959539,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5470.565706292852 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 233348.97867377242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 233340.6011329544 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2947214.504201693,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2947177.983193283 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5383.625131743965,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5383.383138313836 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223433.60925039937,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223423.27177033472 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2826393.295546514,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2826143.8744939147 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44749.20768936089,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44746.60499425248 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1840585.3763157974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1840545.7763157743 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23330608.56666691,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23328768.366666943 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5532.721738031094,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5532.301674344372 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 234630.84628264868,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234613.33288680506 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2975362.659574475,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2975080.2297872296 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 335.3143374053847,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 335.2884958396211 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 46.99262512137438,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.99053302915195 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.27553549275527,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.27451398378175 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 300160.3843187687,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 300140.89631534065 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3921134.759776525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3920968.5530726174 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5895224.579831893,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5894957.361344511 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 247396.64202334188,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247376.41457375526 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3005352.175965598,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3005219.1330471896 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 619743.2701503386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 619778.4915856242 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7989007.94252868,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7988503.816091716 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45524.288659123544,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45521.8824944728 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574231.726004929,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574207.8958162452 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48272.08734648888,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48271.52214709632 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 616423.9964632973,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 616400.7046861073 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2542506.086642571,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2542245.649819452 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2837412.333333241,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2837383.465863541 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "49699333+dependabot[bot]@users.noreply.github.com",
            "name": "dependabot[bot]",
            "username": "dependabot[bot]"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "2243c327aca7181163e7ba7d4359e4a829a5aae8",
          "message": "Bump actions/checkout from 5.1.0 to 7.0.1 (#21)\n\nBumps [actions/checkout](https://github.com/actions/checkout) from 5.1.0 to 7.0.1.\n- [Release notes](https://github.com/actions/checkout/releases)\n- [Changelog](https://github.com/actions/checkout/blob/main/CHANGELOG.md)\n- [Commits](https://github.com/actions/checkout/compare/fbc6f3992d24b796d5a048ff273f7fcc4a7b6c09...3d3c42e5aac5ba805825da76410c181273ba90b1)\n\n---\nupdated-dependencies:\n- dependency-name: actions/checkout\n  dependency-version: 7.0.1\n  dependency-type: direct:production\n  update-type: version-update:semver-major\n...\n\nSigned-off-by: dependabot[bot] <support@github.com>\nCo-authored-by: dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>",
          "timestamp": "2026-12-23T15:53:00+07:00",
          "tree_id": "345435e04fc54323623633e5232cba0ccaf6c0ce",
          "url": "https://github.com/caigenix/spanly/commit/2243c327aca7181163e7ba7d4359e4a829a5aae8"
        },
        "date": 1798017354029,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 33.092235242038775,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33.08960243427644 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 943.4667203861238,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 943.3669514069472 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17676.323185366462,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17672.984740153122 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 14.547152177754636,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 14.545930583884438 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 904.236724453525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 904.153607645537 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 17675.512651922585,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17673.401374775807 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 351.36912692484196,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 351.3635932301375 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 18212.19598546721,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 18210.86508284163 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 343688.84204965393,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 343638.92921288975 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4889.450596540758,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4889.229219908206 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 203828.4057681361,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 203541.6136493422 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2596349.227611959,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2596264.555970135 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4766.392531483692,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4766.2340495392955 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 203880.59410029658,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 203867.4171091437 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2570206.3985239603,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2570195.2324723457 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4661.35495073172,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4661.174975432254 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 192845.3616308269,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 192832.66852834492 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2450315.228571398,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2450049.010714293 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 38460.55362053135,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38459.673316439184 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1578013.0875273333,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1577860.9956236389 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 20184960.38888884,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20182837.527777843 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4775.423898363714,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4775.106902659714 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 204641.0347284123,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204620.52122291736 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2583654.433333301,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2583516.514814766 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 285.0053515521437,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 285.00089468798967 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 34.79212861881819,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34.790371371270275 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 22.498729132318957,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22.4975807907117 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 260396.97357647872,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 260384.2448827702 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3363798.741626866,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3363539.0000000326 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4808281.324324379,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4807809.020270301 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 216018.8852009742,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 215999.72685748927 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2639308.8614232363,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2639094.5280899056 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 583270.4950500458,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 583219.8374586332 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7584651.195653282,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7584179.369564976 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 21414.026871162172,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21411.989401165098 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 268823.54144686775,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 268785.3394875647 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 22975.253845159645,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22974.44325966159 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 298539.0221370713,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 298501.1230310834 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1997592.8660714477,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1997196.3095238484 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2202482.924290246,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2202185.917981056 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "49699333+dependabot[bot]@users.noreply.github.com",
            "name": "dependabot[bot]",
            "username": "dependabot[bot]"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "8d378db7baecfaad64302409174b9fdcc3c7c98d",
          "message": "Bump azure/login from 2.3.2 to 3.1.0 (#23)\n\nBumps [azure/login](https://github.com/azure/login) from 2.3.2 to 3.1.0.\n- [Release notes](https://github.com/azure/login/releases)\n- [Commits](https://github.com/azure/login/compare/514eba5804f0f7e4d1ff10eb33856fe14bc5f3f2...a641126d1b8aa4d1fa005f4f92df94a3a4c4c906)\n\n---\nupdated-dependencies:\n- dependency-name: azure/login\n  dependency-version: 3.1.0\n  dependency-type: direct:production\n  update-type: version-update:semver-major\n...\n\nSigned-off-by: dependabot[bot] <support@github.com>\nCo-authored-by: dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>",
          "timestamp": "2026-12-23T15:53:14+07:00",
          "tree_id": "4ee7642c0ace84e1458150f1de5d4c80f0f72aed",
          "url": "https://github.com/caigenix/spanly/commit/8d378db7baecfaad64302409174b9fdcc3c7c98d"
        },
        "date": 1798017432804,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 65.38039078898662,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65.37894010426258 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1688.2618040636576,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1688.2386607770786 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 35820.22581634096,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35818.6295160713 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 27.500400482996326,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 27.500322126708767 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1655.6302227308618,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1655.4313752846476 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 35713.373682871475,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35711.16319674208 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 660.9760600216084,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 660.9331031563095 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 35221.139012095715,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35218.02711693552 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 696860.7808764804,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 696791.4262948189 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6213.477231232892,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6212.879553310337 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 256623.80498533853,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256604.01466275877 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3257843.2697674586,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3257724.562790674 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5984.75424839969,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5984.444987188383 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 255379.62194677265,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 255362.95442945618 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3226663.1290323446,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3226403.8110598875 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5933.258642754797,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5932.916975311286 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 243127.290524107,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 243120.14821242666 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3090999.804444437,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3090928.7244444136 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 49226.89478120534,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 49225.27604130059 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 2020453.9913545556,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2020243.507204587 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 26139519.962963797,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26136922.148148123 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6143.650535034405,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6143.485048051985 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 263620.5214770092,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 263595.67370007164 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3317195.0521326945,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3317063.459715622 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 498.2283393218792,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 498.20190492486137 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 54.49052560591137,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.48958943465724 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 38.178065444781936,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38.17584343008556 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 335277.39846744604,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 335261.7461685833 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4400789.487341774,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4400489.056962082 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6732546.826922951,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6731965.826923114 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 277389.5112960809,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 277359.9104240999 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3371222.6346152695,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3371058.7451923476 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 713721.8220855138,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 713740.7280167129 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9324254.770275287,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9324158.27026956 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 51989.57777613395,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51984.93649267985 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 658242.1559546536,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 658212.3119092771 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 55332.793768783136,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55328.392772419764 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 720288.351554139,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 720281.9581993546 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2741886.4302325165,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2741823.437984475 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3603637.77720197,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3603131.8601035974 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "blackb1rd",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "distinct": true,
          "id": "86a3a8ce91ad5569fb1eba1f5427941cac082796",
          "message": "A stream going away throws nothing; #26's tests and docs say device\n\nclang-tidy on the Mac found that ~Stream could let an exception out of\non_main; it now catches it as the other destructors do. The Wi-Fi link\ntests and PROTOCOL.md lines that came in with #26 say device, not tablet.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-23T16:38:23+07:00",
          "tree_id": "ce24f472336a8cbde7fa959be91ff1b6879e7435",
          "url": "https://github.com/caigenix/spanly/commit/86a3a8ce91ad5569fb1eba1f5427941cac082796"
        },
        "date": 1798018940396,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 57.65058927204285,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57.64560945797626 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1487.012437091942,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1486.5842351571011 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22274.61705183844,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22272.638789581215 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 23.89300801077346,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23.891089937774318 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1464.9864385877258,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1464.9349383591243 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22222.3161850996,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22219.353642678187 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 610.8555519189816,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 610.8171833722421 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 28936.542877216085,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28934.358184898978 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 422150.14987864054,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 422132.8058252453 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5637.730426036919,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5637.102795993077 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234450.33478406304,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234441.0003347836 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2968052.9618644146,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2967817.2499999846 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5472.252675219914,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5471.720928743541 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 233510.75225074598,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 233496.0913637884 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2949467.4050632934,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2949295.181434607 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5386.116794438911,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5385.844627794158 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223527.22378516843,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223504.36508951485 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2827762.3266129307,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2827498.060483865 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44730.180139306096,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44729.01821202583 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1841234.9580052006,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1841186.0498687555 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23407200.06666667,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23406045.933333054 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5535.803338945583,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5535.231797449969 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 234545.34907873272,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234529.1802345068 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2976107.723404258,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2975930.9957447103 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 335.29990081983027,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 335.2785726143244 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 46.95878435694249,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.95669109900316 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.28937932797546,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.28789784704224 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 300648.6102058419,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 300637.66466552176 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3923444.655367193,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3923097.7570621283 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5898461.848739303,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5897780.899159704 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 247488.8853908758,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247470.80120269215 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3006538.939655236,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3006416.590517212 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 615256.5871486841,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 615271.9075707605 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7946384.170455253,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7946184.954545061 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 45486.20608152118,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45481.79417892969 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 574382.5110565142,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 574347.0819000895 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 48312.776743223556,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48311.20415201037 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 616782.6558098701,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 616759.1522887376 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2367032.6565656858,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2366965.649831577 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2624900.518656711,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2624358.850746265 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "49699333+dependabot[bot]@users.noreply.github.com",
            "name": "dependabot[bot]",
            "username": "dependabot[bot]"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "50c2b7fb10499b5d7a265b28f9557df28ae4217b",
          "message": "Bump actions/download-artifact from 5.0.0 to 8.0.2 (#22)\n\nBumps [actions/download-artifact](https://github.com/actions/download-artifact) from 5.0.0 to 8.0.2.\n- [Release notes](https://github.com/actions/download-artifact/releases)\n- [Commits](https://github.com/actions/download-artifact/compare/634f93cb2916e3fdff6788551b99b062d0335ce0...9000827ccba6bdab643e8b6fd33ac0654aef8333)\n\n---\nupdated-dependencies:\n- dependency-name: actions/download-artifact\n  dependency-version: 8.0.2\n  dependency-type: direct:production\n  update-type: version-update:semver-major\n...\n\nSigned-off-by: dependabot[bot] <support@github.com>\nCo-authored-by: dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>",
          "timestamp": "2026-12-23T18:56:48+07:00",
          "tree_id": "b5e32da93a2f0d2f08211e7a33f70509df02da55",
          "url": "https://github.com/caigenix/spanly/commit/50c2b7fb10499b5d7a265b28f9557df28ae4217b"
        },
        "date": 1798027219812,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 55.975594805265544,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55.9752195861632 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 2041.0181638886868,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2040.9764438942668 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 37321.49014376062,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37320.89855151386 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 21.114516184364945,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21.114310255185373 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 2050.174096426214,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2050.158315575968 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 37298.89821390064,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37298.01587045402 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 501.2568959999727,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 501.2286679999996 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 40777.501273470065,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 40775.97512290481 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 982589.9572649503,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 982546.6381766401 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5640.304075235007,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5640.246512639948 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 238697.9492334025,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238686.01976149893 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3029639.4913045294,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3029450.691304355 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5421.9441487863905,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5421.826061752727 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 231293.50730411956,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 231287.35292164623 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2922500.383333215,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2922429.4583333274 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5349.209096748638,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5349.077638944124 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 220442.60251571462,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 220435.56729559886 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2786607.091633481,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2786515.115537868 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44933.34302960308,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44931.568869196235 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1824237.7656250142,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1824165.1093749977 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 24115865.137930386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24113775.517241426 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5641.422762390097,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5640.910648981526 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 238901.36313992707,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 238884.3979522166 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3026474.86206882,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3026401.008620712 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 513.3179126174348,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 513.3052586869542 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 64.11312279717595,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 64.11223420077047 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 48.608648683145695,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48.607599539569705 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 304566.95836983353,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 304563.327782645 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4016864.67241375,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4016792.609195379 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6234359.062499805,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6234187.107142805 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 252606.96210754337,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 252598.05232768055 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3117272.383928592,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3117114.276785721 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 488731.2849168234,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 488739.4958099135 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 6383097.137616693,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6382924.064219579 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 53898.678074291616,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 53895.5409520885 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 646794.540219343,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 646768.2312614284 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 57390.82073398704,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57389.18903084048 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 724996.916408701,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 724972.878224979 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2462703.5830389257,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2462615.9964663843 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2945100.6260506124,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2945016.3361344635 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "22a14f7a77288b28bf192e8652d3a29d4579ba4c",
          "message": "Pairing on the cable goes by ID and USB serial, and settings come back whole (#29)\n\n* On the cable, a device is known by its ID and its USB serial together\n\nA computer lets a device on the cable in without a question, and sends it the\nsecret it already has, only as the USB device it was paired as. One paired\nanother way is asked about as a new one is, and gets a new secret.\nPairedDevices::Pair keeps to that itself, for iPads and iPhones and for Android\ndevices alike.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* The settings file gives back every value as it was saved\n\nControl characters and backslashes are escaped, so a value stays on its line:\non Windows and Linux every paired device is there again after a restart, not\nonly the last one used. Data that isn't hex reads as unset.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* A standard algorithm in the settings file's test\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-25T12:35:29Z",
          "tree_id": "53f34d06490e85f087a2d9b121c9da81a4c0eae1",
          "url": "https://github.com/caigenix/spanly/commit/22a14f7a77288b28bf192e8652d3a29d4579ba4c"
        },
        "date": 1798202377532,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 31.532109622922952,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31.53059402788147 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 896.630969816864,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 894.2874873544813 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 16743.107240889618,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16741.607004259356 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 13.87097535297068,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 13.869780583631226 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 855.7623656581311,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 855.7029871677144 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 16725.388608882677,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16724.034807505734 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 316.36900169448444,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 316.35410515970716 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 16560.125812431586,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16558.996668152733 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 318174.206642074,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 318145.7047970488 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4687.852587757317,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4687.715939519059 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 194502.33814547904,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 194499.86285397073 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2454957.5979020693,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2454905.360139857 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4542.038136114381,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4541.973561722802 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 194437.49875518013,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 194429.57289073308 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2455116.6148409853,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2455044.3462897697 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4450.928197154395,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4450.812155918357 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 184947.8152715813,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 184936.84807137193 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2359112.0067568123,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2359016.9797297483 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 36461.892433233916,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 36460.97562526501 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1497641.613247844,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1497581.7777777647 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 19108796.945946213,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19108208.45945962 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4604.58640179921,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4604.517652335014 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 194450.21418636743,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 194440.61947148928 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2475560.08127205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2475461.925795057 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 272.93762305441686,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 272.92311696028344 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 33.22735152965976,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33.226454577985216 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 21.275208534598008,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21.27461552689706 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 247543.5531316035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247523.14567206203 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3190584.009091037,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3190382.4909091135 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4623572.879194629,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4623349.362416114 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 205617.2337131115,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205599.13087934704 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2515969.7841726807,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2515840.032374131 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 550569.2959603246,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 550504.1929097045 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7146460.090912299,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7146202.636363054 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 20212.95609101532,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20211.27724326904 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 249151.51319542006,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 249135.43616262768 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 22355.342498356535,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22353.645570413435 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 289488.4804979287,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 289470.52448132855 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1690236.082125644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1690153.7560386122 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 1997080.5391060864,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1996846.6871507715 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ad4754a8b1e38667a3255c1099f8ba6cca1a1f12",
          "message": "Unplugging an iPad or iPhone doesn't stop USB for the next one (#30)\n\nUnplugged while its app was still connected, a device could stop the thread\nthat follows iPads and iPhones on the cable: UsbMux closed the link while\nholding the lock that the link's on_closed takes. None was seen again until\nSpanly was restarted. The link is now closed after the lock is let go, and\non_closed is set before the watcher can find the link.\n\nUsbMux takes how it connects to usbmuxd, so a test plays usbmuxd and the app:\nit unplugs a connected device and plugs it in again.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-26T05:25:34Z",
          "tree_id": "90f29bd9d539b48bef0c335452ce49682a29f316",
          "url": "https://github.com/caigenix/spanly/commit/ad4754a8b1e38667a3255c1099f8ba6cca1a1f12"
        },
        "date": 1798262953917,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 31.774530094682035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31.77226531275246 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 932.5375749266416,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 932.5023373802 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17271.13016128624,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17270.019072541105 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 13.798875263137854,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 13.797587220401397 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 896.9874422057508,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 896.9081719080099 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 17252.920921681558,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17251.625174653815 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 317.1967361388419,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 317.1890135344322 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 16262.608995233426,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16262.244112511247 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 334663.9675881771,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 334617.75500476605 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4948.952645802396,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4948.81457545687 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 204554.42346335732,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204542.3126477529 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2589171.777777808,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2588691.144444431 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4833.375449776102,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4833.16709012 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 202890.9216255431,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 202882.84615384505 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2577456.098901118,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2577383.2161172302 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4648.978876809136,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4648.852351097142 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 193334.28905597315,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 193332.12252854425 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2441828.835087702,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2441689.5508771697 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 37982.979016786434,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37980.19784172698 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1547046.1236203036,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1546863.0397350895 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 20117136.68571409,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20116252.399999924 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4743.817470055294,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4743.677978050544 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 204875.3662790701,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204850.17674418836 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2604143.820895505,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2604025.8097014814 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 286.50920705478035,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 286.48896059845015 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 35.2337415386405,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35.233580642312816 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 21.951006470059706,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21.95042315217656 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 256563.701157747,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256556.49891461775 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3345314.225352196,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3345087.5352112586 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4873188.347222168,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4872926.548611132 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 214220.16054338557,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 214204.99691262344 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2571668.912878845,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2571226.0378788183 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 566668.7150754265,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 566668.9100239469 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7393979.326314149,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7392777.726315251 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 21502.020518325928,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21500.72959351028 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 263105.74660799385,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 263072.830949762 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 22211.284390413017,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22210.42053843468 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 290291.0707236823,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 290265.98766447365 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 1719574.8737373664,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1719339.5631313312 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 1982566.4388888874,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1982366.6611110803 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "379a631da7859c6a1d43c2cf5bb75b9f3ec490ef",
          "message": "One place makes the parts, numbers have names, and less heap memory (#31)\n\nApp (src/app/app.hpp) makes every long-lived part and hands each one what it\nworks with; the settings store, the UDP endpoint and the running viewer are no\nlonger globals. The host runs in a test with a fake screen and encoder.\n\nNumbers have names, typed constexpr, which clang-tidy now checks. What a frame,\na packet or an input event needs is on the stack or in memory used again: a\ntouch received takes 16 ns instead of 32, and no allocation.\n\nA device that leaves Wi-Fi always gives its display back: the main thread could\nmiss that it left.\n\nAGENTS.md asks for all of this in new code.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-26T06:02:53Z",
          "tree_id": "7789f57a3911908609c7c82a58104c0bf3e3c739",
          "url": "https://github.com/caigenix/spanly/commit/379a631da7859c6a1d43c2cf5bb75b9f3ec490ef"
        },
        "date": 1798265254816,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 39.82198793569342,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39.81127902281933 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1620.8405520099388,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1620.808076063366 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 30614.288711159705,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30612.019186224345 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 14.847311581529775,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 14.846072419589408 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1630.2963729121216,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1630.2105388217215 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 30615.42206662517,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30614.79794729058 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 114.32101316273604,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 114.31738022626828 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 18670.555436727776,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 18669.666443868104 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 516620.3904411425,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 516597.8919117657 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4572.369955025531,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4572.045993067732 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 188221.72234156926,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 188209.87406014893 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2384932.8231289275,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2384817.6598639293 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4399.303308188206,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4399.129802589001 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 186693.21259002137,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 186686.67618031433 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2352275.9798658364,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2352157.6845637397 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4336.289891607332,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4335.892877051725 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 177197.64133738677,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 177192.34194528835 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2253069.6591639863,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2252805.50160769 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 35858.2966244954,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35854.2281411668 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1451056.2136931082,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1450990.0248962655 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 19292599.749999482,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19291411.277777907 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4555.371332180515,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4555.050085154539 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 192447.61418400603,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 192440.32502738343 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2444376.1846688087,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2444100.470383282 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 415.4682461089307,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 415.4360749943691 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 59.34474206991551,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 59.33986871839569 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 37.520163949932105,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37.51805699529105 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 245883.16186799755,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 245857.94768258132 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3246923.7361114947,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3246655.0324074016 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5011718.900000719,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5011395.028571488 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 204349.51519577487,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204340.69988311242 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2526742.725631397,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2526553.270758146 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 360970.46645851445,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 360979.9958720429 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 4669885.166669398,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4669662.320000043 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 3104.9712270740993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3104.7452263200735 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 37560.88724115515,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37559.697961605416 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 3940.111758441993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3939.9308658390705 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 70891.56323589204,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 70888.38905806003 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2735323.949218937,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2735100.019531256 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3141694.7264574952,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3141579.1614349587 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "6623c84643f195cbcc18193739d0d66067cc8cde",
          "message": "Name the numbers in the iPad USB code too (#32)\n\nThe file was left out of #31 while #30 changed it. clang-tidy checks its\nnumbers now as everywhere else, and a message's header is read onto the stack.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-26T07:38:07Z",
          "tree_id": "fef43266a1ab7253a2507c37a589ec9f97ad61d3",
          "url": "https://github.com/caigenix/spanly/commit/6623c84643f195cbcc18193739d0d66067cc8cde"
        },
        "date": 1798270920962,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 33.395467742209846,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33.39379022903579 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 941.6796085560363,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 941.6332186965516 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17705.844766074108,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17703.973280028345 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 14.066559010960379,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 14.065390470907825 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 889.6855282253076,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 889.679578157669 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 17508.749055045097,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17507.682895692014 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 94.39302038831872,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 94.39199586382274 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 9467.496148850074,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9467.364698009442 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 191082.53333333437,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 191066.30039525728 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4874.646996104334,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4873.823494567862 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 204679.39074334173,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204644.05890602915 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2601739.929104421,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2601536.9365671473 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4633.110278416329,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4632.744889354346 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 197498.64855876146,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 197493.1025498903 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2489801.613970604,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2489578.334558808 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4550.148507728892,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4549.79098652883 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 193135.7194619812,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 193116.5506450737 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2372095.344947788,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2371818.912891993 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 37064.20458611061,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37064.234834932126 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1509279.1901708355,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1509078.3717948599 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 19341087.11111075,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19340400.000000022 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4745.069845625252,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4744.803265439173 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 198644.3531976905,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 198643.9421511634 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2471204.6360424026,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2471092.8303887183 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 268.69410570561354,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 268.6907741697994 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 33.26791165256592,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33.266994399452145 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 21.45343888659507,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21.45247965851471 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 255150.0993088272,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 255138.51145871426 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3246946.3457942195,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3246710.313084149 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4608427.9797296375,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4607913.351351383 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 205105.51502404507,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205105.27313702187 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2549919.0428569866,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2549849.3357142746 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 557266.3282005525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 557223.3703406143 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7261445.102039248,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7261249.714286104 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2046.1025356650475,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2046.064022041191 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 25913.992468929362,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25910.345353366716 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 2618.9384612034337,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2618.8454344875618 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 43700.83975386272,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 43696.65591949127 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2196651.2354738885,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2196448.7125381595 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2517139.9007092128,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2516761.8262411277 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "c6a5f0725c645b8aa472285576a5423cefecbb32",
          "message": "Fixed choices are enums (#33)\n\nBefore, a value with a few fixed choices (where a device's display goes, what a\nfinger, pen or mouse did, a scroll's phase, sharing's state, mode, resolution)\nwas a text to compare or a number with constants beside it, and nothing pointed\nat a place that forgot one.\n\nNow each is an enum class of one byte, handled by a switch over all of its\nchoices, so the compiler stops the build where one is missing (on Windows too:\nC4062). A number from the network or a word from the settings or the command\nline becomes an enum where it comes in; one that isn't on the list is ignored.\nThe bytes on the wire and the stored settings are the same.\n\n--codec and --position now say so when given a word they don't know, instead of\ntaking their usual choice.\n\nAGENTS.md has the rule.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-26T15:46:23Z",
          "tree_id": "95fa3eb25e79f480e9d42542ecce64248aefc69c",
          "url": "https://github.com/caigenix/spanly/commit/c6a5f0725c645b8aa472285576a5423cefecbb32"
        },
        "date": 1798300271590,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 56.06665352519849,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 56.06357808187323 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 2094.8418241997015,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2094.8173307383177 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 40852.30937444941,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 40850.049422524404 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 22.383482965288884,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22.38303015793313 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 2108.6093728877363,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2108.535071723614 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 42995.58697776015,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42994.76639273619 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 143.1491263688235,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 143.14623881513563 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 22914.27792540082,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22912.424662926926 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 585469.5721476364,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 585412.7097315452 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5775.680600143505,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5775.028827029555 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 244290.42371097603,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 244266.7193967017 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3101878.8008849598,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3101798.9690265497 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5557.050441271932,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5556.589926005753 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 237431.01623266767,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 237415.25532634315 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3000070.3776825154,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2999973.712446349 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5474.192423288652,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5474.101337529502 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 226055.74353169516,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 226040.5501293665 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2862016.2204081872,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2861853.7061224254 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 45633.05022147066,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 45631.89616987998 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1851755.1926121567,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1851712.0870712455 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 24390747.689655405,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24390423.241379037 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5775.83438172345,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5774.756507957355 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 244927.92296919468,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 244929.00350139994 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3098251.013333311,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3098168.5333333397 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 525.4548836696861,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 525.4495532315815 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 65.82581666213264,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65.82581214221398 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 51.74150149850546,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51.739866607611916 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 312089.55674708926,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 312080.0924932939 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4123927.4823530703,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4123759.447058884 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6462845.805555372,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6462624.77777776 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 258482.1176470599,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 258474.73362930206 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3186636.26267268,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3186634.9631336313 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 502999.30796812737,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 503013.10768137185 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 6582101.35513876,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6581876.093458232 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 4137.559353636081,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4137.269892568577 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 51878.75845808657,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51876.95666167709 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 5190.746793246283,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5190.362102138862 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 85958.54324025362,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 85954.89789641977 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 3215439.7201835196,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3215406.1834863164 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3760747.1290323734,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3760497.4193549594 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "0195cf5f5a9190ba18a65c336e33531d4c7f376c",
          "message": "UDP_READY is said once UDP is ready (#35)\n\nThe computer told the device UDP_READY before it had let go of the held\nvideo and asked for the keyframe. A device, or a test, quick to read it\ncould be ahead of both. It is now the last step. The tests' keyframe\nrequest is slow on purpose, so the wrong order fails every time.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-27T02:19:57Z",
          "tree_id": "770966a1e3699aaf8c9f3cd8e48ee54e2557bdfb",
          "url": "https://github.com/caigenix/spanly/commit/0195cf5f5a9190ba18a65c336e33531d4c7f376c"
        },
        "date": 1798338252205,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 65.27595789049971,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 65.25404656340245 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1687.321072852311,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1687.2952439450316 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 28744.267278639436,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28743.405343102942 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 27.64503502103915,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 27.635706313704095 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1653.0629498864898,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1653.0118191816255 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 28670.950909686828,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 28670.186239960614 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 223.38311655131702,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223.37734762025244 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 20205.615398040052,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20205.2693929787 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 294734.357921206,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 294722.57250628725 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 6216.554786139884,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6216.310442970646 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 256647.69842433283,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256636.81898131146 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3256172.195348781,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3256055.1162790754 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5979.432574008484,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5979.081848571546 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 255128.5389941758,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 255115.99198250775 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3224307.6497695553,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3224192.2672811234 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5924.383657387529,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5924.0017387580565 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 242265.72016603895,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242253.2556208937 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 3076350.425438578,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3076162.978070198 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 48860.96136949924,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 48857.301861794236 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1991965.0823863447,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1991879.7045454264 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 25471609.51851879,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 25470123.074074253 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 6097.320598660757,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6096.571160999473 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 260048.75965824616,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 260030.94242198922 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3280576.07981224,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3280359.802816937 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 495.41821522137644,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 495.40208048191533 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 54.075546203833696,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 54.072878645642994 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 38.03729458525796,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38.0355214130648 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 332273.3833412273,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 332244.973970659 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4328816.253086465,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4328533.685185185 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 6521499.364486058,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 6520991.504672888 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 272902.0183593667,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 272883.4992187512 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3353183.430621984,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3352981.6650717594 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 706882.7411521447,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 706928.6461072956 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9094141.27272538,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9093234.818182392 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 3073.70802787529,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3073.5914342241695 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 38907.93762866431,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38906.64836143177 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 4407.116618296337,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4406.938517907614 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 63410.28734895752,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 63407.45230684734 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 3357050.13526559,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3356906.7294685515 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 4232169.619632034,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4231870.926380306 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "6c0acffc2212d7b4fa837a1ca1995f621ee2d206",
          "message": "No mutable globals, and rules from safety-critical code (#34)\n\nState now belongs to an object that somebody made and handed over. App makes the\nmenu's language, the settings store and the system's desktop (displays, capture,\nencoder, pointer) and gives them to who needs them. The open screens and VA-API\ndevice on Linux, the CPU-encoding choice on Windows and all of the Mac audio\ndriver's state have an owner too. What there really is one of per process (the\nlog, the main loop or window, the driver's entry point) says why it stays.\n\nThe code also takes some rules of the kind safety-critical standards have, in our\nown words: one variable per declaration, conditions that are yes or no, no\nconversion that loses something by itself, std::array instead of C arrays, no\nname that hides another. clang-tidy and the compilers now check them, and\nscripts/check-globals.py finds globals and using-directives everywhere.\n\nAGENTS.md has the rules, and docs/checks.md what checks each and what is left out.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-27T02:35:43Z",
          "tree_id": "d3bd94b65ea8297160a31050f5f2d8b04c86b35f",
          "url": "https://github.com/caigenix/spanly/commit/6c0acffc2212d7b4fa837a1ca1995f621ee2d206"
        },
        "date": 1798339261330,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 57.3825081086292,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57.37316406052487 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1489.8727920513884,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1489.7197432496114 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22310.312573742172,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22308.509104244393 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 24.14206679262633,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24.139714449721712 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1465.033852147391,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1464.9281281938213 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22294.137711392108,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22288.49835982042 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 201.040657332919,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 201.02658305424137 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 16515.628361453942,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16514.558651165073 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 242347.25225537052,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242317.21443441883 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5652.767597351407,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5652.446785029564 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234943.27907776536,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234919.45285616038 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2976077.6144067235,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2975821.4279660746 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5472.182046059876,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5471.9601127996575 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 234694.9240802682,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234686.85785953043 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2957143.0762712415,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2956926.635593221 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5418.305118735128,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5417.709971893808 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223497.27339507965,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223484.83902906385 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2837952.8658535993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2837798.2439024537 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44406.66294628704,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44404.38563003378 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1829087.9498681203,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1828957.2796833734 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23348063.8333333,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23347055.366666798 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5587.24801764271,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5585.862224132032 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 236544.34487394695,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 236526.8860504204 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2996156.8454935914,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2995989.098712425 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 335.3068178143093,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 335.27815232837537 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 46.85160910342563,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.84665729210371 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.364729356091885,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.36189628686778 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 299614.3071643101,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 299601.48133847624 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3932634.463687277,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3932247.318435782 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5827492.933333171,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5827244.308333353 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 247461.09168141888,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 247450.2959292011 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3019519.193132906,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3019182.450643814 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 623052.7729300344,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 623057.5983970425 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8062162.616280481,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8061625.825578546 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2739.0490159207957,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2738.95425520242 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 33473.82471566517,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33470.13571633252 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 3859.3169768225657,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3858.9604641027777 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 55292.32188941784,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55290.3902400878 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 3291241.689497657,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3290802.4794521388 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3502602.9545452283,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3501799.2272727117 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "da04e6a4ab564f8c26668d329fa73df4fbfc2157",
          "message": "Allman braces (#36)\n\nAn opening brace goes on a line of its own, and every body has braces, also one\nof a single statement. A lambda's brace stays on its line. clang-format does it\n(.clang-format) and CI checks it; the rest of the layout is still the Google\nguide's.\n\nOnly the layout changes: the compiled code of the core and the app is the same,\nbyte for byte. The check on a file's length no longer counts lines that hold\nonly a brace.\n\nAGENTS.md has the rule.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-27T03:18:18Z",
          "tree_id": "4b156f37e2cf96b3ef3317423755b6bea0a63df1",
          "url": "https://github.com/caigenix/spanly/commit/da04e6a4ab564f8c26668d329fa73df4fbfc2157"
        },
        "date": 1798341768072,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 32.18524747210691,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.178761609760684 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 898.7439824626205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 898.5566209923587 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 17276.446845268365,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17274.70012409665 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 15.576942922831055,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 15.575989041922934 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 912.5562786440199,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 912.5054048576396 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 17748.755974683358,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17746.705569620222 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 95.806998617695,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 95.80241321384023 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 9612.900843910242,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9611.644948051407 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 196895.40678908906,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 196858.37840845832 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4816.313923342974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4816.122637224451 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 201052.6241688311,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 201040.21248915713 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2567256.0142348767,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2566979.3629893316 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4550.028310196596,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4549.937732589473 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 201254.8567056179,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 201244.80383973278 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2566785.161172132,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2566642.963369959 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4605.574783491743,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4605.390859759556 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 192911.95637769377,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 192906.0027609053 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2435723.510204111,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2435530.8435374056 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 38370.70550916481,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38368.14553736006 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1602495.5124153632,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1602422.239277666 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 20158474.48571435,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20156779.257142633 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4799.501959163966,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4799.288503253791 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 204567.98815371172,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 204556.29008957057 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2596381.0037036748,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2596252.3333333293 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 286.81215722847924,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 286.78827663756243 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 35.10649222076755,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 35.10574966321994 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 21.993317186400414,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21.991891739231043 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 258858.0384189113,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 258844.84226080537 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3336162.08095239,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3335880.252380921 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4828719.365517326,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4828245.910344867 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 216522.50061880943,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 216515.65099009924 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2646326.8120301194,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2646029.8909774823 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 575851.7008264936,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 575822.7314047319 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 7467300.499998974,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 7466655.71276744 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2143.8427646190444,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2143.7018094277305 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 27233.192648086067,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 27229.81154413498 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 2650.8372688447466,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2650.623131214369 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 44501.20061275471,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44498.32629092978 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2289078.825949306,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2288011.9177214713 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2484903.7153026112,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2484680.3024910577 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "19a1c9e42502e47dc54b723bb148baf1ef761b8c",
          "message": "The tray icon's tooltip says what the menu's first line says; Esc answers the Mac's questions (#37)\n\n* The tray icon's tooltip says what the menu's first line says, in your language\n\nLinux's tooltip was English only and said \"Connect an Android device\" to iPad\nusers; Windows' said only \"Spanly\" or \"Spanly: streaming\", and VoiceOver read\n\"Spanly\" whatever the state. Now the menu gives each system the line it already\nshows at its top (Streaming to \u2026, Waiting for \u2026, No device chosen, Spanly needs\nyour permission), already translated, as the tooltip on Linux and Windows and\nas the tooltip and VoiceOver label on the Mac.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01D3D4zg4VifUSKViu13LkwG\n\n* An '&' in a device's name shows in the Windows menu instead of underlining\n\nWindows reads '&' in a menu item as the mark of its access key, so \"Tom & Ann's\ntablet\" showed as \"Tom  Ann's tablet\" with the space underlined, and screen\nreaders read it that way. Each '&' is doubled, as Linux's tray already doubles\ndbusmenu's '_'.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01D3D4zg4VifUSKViu13LkwG\n\n* Esc answers a question's second button on the Mac, in every language\n\nAppKit gives Esc only to a button titled \"Cancel\" in its own language, so \"Not\nNow\", \"Later\" and every translated Cancel could only be clicked. The second\nbutton now always has Esc, as on Windows (TDF_ALLOW_DIALOG_CANCELLATION) and in\nGTK's dialogs.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01D3D4zg4VifUSKViu13LkwG\n\n* The command line names the option that lacks its value\n\n\"spanly --fps\" said \"unknown option --fps\"; it now says \"--fps needs a value\",\nand an unknown option points to spanly --help.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01D3D4zg4VifUSKViu13LkwG\n\n* The menu's table lists what the menu shows\n\nIts first lines (with Resume Sharing and the permission items), the Version\nline, and Show Another Computer's Screen's Forget and its choices while a\ncomputer is shown, as menu.cpp and viewer_menu.cpp build them.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_01D3D4zg4VifUSKViu13LkwG\n\n---------\n\nCo-authored-by: Claude <noreply@anthropic.com>",
          "timestamp": "2026-12-28T01:41:44+07:00",
          "tree_id": "00bb73ae39c08df0b0faa3bdedca481449bd8667",
          "url": "https://github.com/caigenix/spanly/commit/19a1c9e42502e47dc54b723bb148baf1ef761b8c"
        },
        "date": 1798397389279,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 37.12744933144036,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37.1211223719041 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1753.1575485648596,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1753.1342450171246 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 37828.10657487479,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37826.592325755206 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 16.98347487944147,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16.982827124624283 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1765.1598899693004,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1765.0714713408393 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 37319.99283728899,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37319.29142612788 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 101.32967298668572,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 101.3264803965504 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 19370.64570874835,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19369.351578073052 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 530733.7382198981,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 530714.8249812991 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4308.48109095084,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4308.365472166979 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 173969.57142857206,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 173959.87652173906 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2205308.037854892,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2205221.2933753924 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4081.3534470193836,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4081.300894913278 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 172463.15594974635,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 172453.22271495595 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2178879.4627330056,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2178674.496894407 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4041.186934038188,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4040.7802516662914 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 173908.70476973712,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 173887.58689692995 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2086853.440476216,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2086735.0208333202 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 36410.65976430153,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 36407.25029820117 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1346630.8826923415,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1346563.6038461619 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 18395914.07692299,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 18394399.69230756 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4249.657115632023,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4249.151374086613 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 177997.9281528615,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 177981.54573248432 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2252182.8456591386,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2252069.7266880856 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 382.23891298262583,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 382.1997177384653 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 62.24012842363334,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 62.23905401297172 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 36.819042632054575,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 36.81751553964872 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 229852.84241628292,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 229849.1089954021 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3025016.5108225443,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3024989.082251061 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 4791010.299319791,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4790893.959183632 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 188163.31587429525,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 188160.93875906547 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2337970.2809364838,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2337884.672240818 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 355519.16032461205,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 355520.6184680128 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 4667328.78000054,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4666213.460000582 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2975.4758400638157,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2975.330179420399 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 37806.42273644962,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37804.89035564544 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 3740.877299170181,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3740.6780573616647 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 67391.1745875883,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 67386.33208955197 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2459408.6654929216,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2459285.9718309934 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2812113.044176746,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2812050.2369478415 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "60f3276f50db2a27def8580235c8a0f82aa08d43",
          "message": "A device's name in its HELLO is one line, as a beacon's is (#28)\n\nControl characters in the name a device sends (line breaks, tabs, terminal\nescapes) become spaces, so a device that isn't trusted yet can't put lines of\nits own into the log or into the question asked before it is paired. OneLine()\ndoes it for a HELLO's name and a beacon's. The bytes on the wire are the same.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-27T19:24:04Z",
          "tree_id": "9afa2aeba15447741e5bbef813b7a6cf1adaf7b1",
          "url": "https://github.com/caigenix/spanly/commit/60f3276f50db2a27def8580235c8a0f82aa08d43"
        },
        "date": 1798399757145,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 41.831079976803004,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 41.82760145076876 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1778.2843022277652,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1778.2579761061 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 34547.70616842852,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 34546.78780209417 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 15.941689168736762,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 15.941957158586552 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1783.9492515304537,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1783.9040798435194 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 31903.272129020876,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 31901.725461117843 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 119.57504495979853,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 119.57420266833792 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 19353.973711070208,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 19353.41574025541 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 518132.5127245615,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 518112.06437125953 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 4990.670217500503,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4989.489972004866 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 208520.0492550892,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 208516.0036485242 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2635776.250000012,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2635853.33955224 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 4777.304997256431,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4777.399130205083 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 201583.2268810993,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 201589.5740953478 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2523398.357400696,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2523498.397111918 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 4708.642338893313,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4708.8106275602 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 190548.67631934935,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 190550.49878213962 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2417977.6379310563,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2418085.234482752 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 38729.991178917866,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 38731.359944521704 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1561850.0757237847,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1561863.4097995595 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 20545617.117647074,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20545757.147058822 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 4876.918124890591,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4876.138492216207 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 205626.48279952834,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 205619.08392645378 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2599886.609665465,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2599977.6914497935 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 442.42450850290106,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 442.44513105013885 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 55.53094033606537,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55.53211834996898 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 42.047963622907034,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42.04952012326179 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 262226.98462115903,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 262235.7861965522 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3445700.0646766154,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3445778.875621853 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5279741.350746228,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5279600.910447686 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 218146.61013215507,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 218154.31277533254 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2711143.058365773,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2711124.428015585 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 420329.4397846099,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 420352.33133620693 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 5467234.9763766695,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5467299.858267214 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 3480.7793327714085,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3480.8750380297342 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 43880.303263797694,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 43879.52584100682 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 4368.200426425823,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4368.2476823999405 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 74210.8704822476,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 74211.2242713307 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2567848.369003606,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2567866.800737967 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2981171.710638243,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2980902.8553192085 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "c3737eaa50256dfffabbcb3cda3b3b14a91cb8f7",
          "message": "Wi-Fi records open in place, with the key set up once (#27)\n\nRecordOpener (the host's reader thread: a device's input and shared screen)\nand the viewer's reader opened each record with crypto::Open, which sets the\nAES-GCM key up again and returns new memory for every record. They now keep\none crypto::Aead and decrypt each record where it lies in the receive buffer,\nso opening records allocates nothing once warm\n(NoAllocationTest.OpeningRecords). The bytes on the wire are the same, and a\nrecord that is too long, too short or fails authentication still ends the\nconnection.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-27T19:46:06Z",
          "tree_id": "623cd0c4ad4953577ce9e6c736b67f7ccc6a5c07",
          "url": "https://github.com/caigenix/spanly/commit/c3737eaa50256dfffabbcb3cda3b3b14a91cb8f7"
        },
        "date": 1798401019332,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 37.84201251689488,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 37.840062143474704 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1026.7008283656237,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1026.0509048213057 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 20007.77070265271,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20004.034125568272 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 15.686799723771085,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 15.685719369077152 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1021.4959569009328,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1021.4311135582169 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 20059.805710326527,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 20056.644187187823 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 111.81474186294545,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 111.80822377262177 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 10251.998063387839,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 10250.73581142598 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 222259.93676662553,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 222231.25912646664 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5590.59376694207,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5590.284968268613 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 231902.19626790826,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 231889.87870709767 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2958535.1916666743,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2958294.3500000047 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5476.6529085958555,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5476.216431454769 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 231039.68841059442,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 231030.78178807968 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2878282.0452675056,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2878053.744855968 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5220.698593496535,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5220.448736250544 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 218255.2577833059,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 218252.0532378594 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2827020.5120968227,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2826604.370967754 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/19",
            "value": 1541.3812751838984,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1541.219565068924 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 42565.420255968995,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42564.102018212994 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1788340.7654639077,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1788225.5670102811 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 22959404.161290128,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22955150.7096777 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5526.576533646262,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5525.345184386317 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 231876.71280509056,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 231860.11233701455 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2924643.2231405447,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2924415.6157024726 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 320.6571322964706,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 320.63766732254584 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 39.4377473509269,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 39.43454941871887 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 24.964516113958567,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 24.96378258641507 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 293285.41694773093,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 293257.52023608907 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3767497.7150537134,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3766863.0860214913 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5553079.604651025,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5552189.914728683 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 243764.85376192373,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 243741.4659131058 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 2948776.5593220475,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2948206.538135577 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 658024.5246376265,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 657492.1198066663 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8594440.48147904,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8594269.691356804 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2423.060025428893,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2422.7483215841016 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 30681.374924314376,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 30675.21075166505 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 3038.725288370864,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3038.3638102160794 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 51624.476159467435,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 51614.09651978817 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2653172.5285171014,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2652779.0342205344 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2831153.689795911,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2830697.036734721 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "1e189abb6b24346aa46852dc56b604787eda6bb1",
          "message": "The menu offers only settings that work on Linux and Windows (#38)\n\n* The menu offers only settings that work on Linux and Windows\n\nThree settings in the tray menu did nothing, or not what they said:\n\n- Position is left out on Linux: a portal's monitor goes where the\n  desktop's own settings put it.\n- Return Pointer After Touch is left out on Linux and Windows: only the\n  Mac does it.\n- Resolution on Linux is Automatic or Full (sharpest). A device that asks\n  for the lightest gets Automatic, and is told so.\n\nWith Full chosen, a device that turned or changed links got a new display\non Linux instead of the one it had, because Spanly asked for a HiDPI\ndisplay and a portal's never is one. It now keeps its display.\n\nplatform::Supports() has a feature for each: kHiDpi, kPlacement and\nkReturnPointer.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n* The host tests' device goes before what its thread fills\n\nThe fixture destroyed the list of messages the device got before the\ndevice itself, whose reader thread could still be adding to it: a race\nthat ThreadSanitizer found in CI once the device was sent one message\nmore. With a slow reader it shows every time in the old order, and never\nin this one.\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-28T10:48:57+07:00",
          "tree_id": "03c385ed313809640c5a5964852e5b54db4dc2e5",
          "url": "https://github.com/caigenix/spanly/commit/1e189abb6b24346aa46852dc56b604787eda6bb1"
        },
        "date": 1798429985717,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 41.59389118525503,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 41.59072768786977 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1121.9370581696903,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1121.7649071672636 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 21734.946742646192,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21732.487509625753 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 17.271308601408514,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 17.269963816651376 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1099.784753560032,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1099.718581157864 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 21453.53545946624,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 21452.419670316176 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 116.42047795043818,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 116.41252079386854 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 11253.865978074598,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 11252.931785057997 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 232564.13645417467,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 232553.93824701235 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5834.084783696065,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5833.910935155452 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 242906.24117647312,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 242894.14359861572 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 3069240.8938053595,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3068906.597345111 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5699.817618775264,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5699.580108405922 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 244672.56488282923,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 244647.57047918756 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 3118207.484581491,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3117674.3127753125 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5580.211826760564,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5579.68873912448 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 232816.5116514677,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 232799.08240459175 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2904482.744680836,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2903965.404255328 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/19",
            "value": 1561.5363900245752,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1561.3761814368484 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 44193.699274238694,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 44190.942993610755 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1872008.3835615877,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1871893.865753403 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23963744.13793061,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23961056.724138238 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5822.083616190509,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5822.004470926653 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 249795.19572193184,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 249781.32834224775 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 3138631.6457398282,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3138442.6278026616 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 352.8859659537272,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 352.86867073892415 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 42.09741550547419,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 42.096220574720874 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 26.372639565302443,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 26.370825248762674 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 313443.53483145725,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 313430.59505618026 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 4049262.3693182208,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 4049200.7329545706 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5775342.14634156,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5774653.42276427 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 256950.3962825286,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 256930.10260223475 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3162769.2522522565,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3162602.0000000247 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 695711.5143428507,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 695691.5736897311 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 9039320.16883248,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 9038767.675325397 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2599.610195670609,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2599.470554526682 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 32566.171728534224,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32565.04691601047 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 3161.463192066867,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3161.2104219807334 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 52805.533651659454,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 52801.74359557263 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2611744.06488558,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2611378.7480915496 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 2912811.853061194,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2912205.78367348 ns\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "blackb1rd.mov@gmail.com",
            "name": "Prachya Saechua",
            "username": "blackb1rd"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "b44f1511002c3f1b6b38f57df950d3cb8cd461aa",
          "message": "The listener's limit test waits for each answer (#39)\n\nTcpListenerTest.KeepsAtMost64ConnectionsBeforeTheirFirstRecord failed now\nand then under ThreadSanitizer: more connections were closed than the ten\nover the limit.\n\nIt opened 74 connections with a pause of 5 ms after every fourth. When the\nlistener is slower than that, the system's queue of 8 fills, and a\nconnection that doesn't fit is tried again only after a second. After three\nof those the first silent connections are past their 3 seconds, and counted\nas refused.\n\nNow 63 of the 64 places go to devices that stop after the handshake, whose\nanswer says that the listener has taken the connection. A silent connection\ntakes the last place, the ones after it must be closed at once, and when\nthe silent one times out a paired device gets in. Only the test changes.\n\nCo-authored-by: Claude Opus 5.6 <noreply@anthropic.com>",
          "timestamp": "2026-12-28T04:14:46Z",
          "tree_id": "2ee6da6edbe589cf7d9f59eb5aae3bc45c54e484",
          "url": "https://github.com/caigenix/spanly/commit/b44f1511002c3f1b6b38f57df950d3cb8cd461aa"
        },
        "date": 1798431522379,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "EncodeMessage/1920",
            "value": 57.0549369535439,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 57.05338632098416 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/83000",
            "value": 1489.4568642798617,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1489.440173648925 ns\nthreads: 1"
          },
          {
            "name": "EncodeMessage/1048576",
            "value": 22346.76810529302,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22346.60652333644 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1920",
            "value": 23.786679371274424,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23.78656995100017 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/83000",
            "value": 1467.6383333822478,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1467.6049959953245 ns\nthreads: 1"
          },
          {
            "name": "EncodeIntoBuffer/1048576",
            "value": 22273.542698670888,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 22272.92212552993 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1920",
            "value": 199.15044465869101,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 199.14133948521427 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/83000",
            "value": 16404.894073848627,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 16404.541150577184 ns\nthreads: 1"
          },
          {
            "name": "ReadMessages/1048576",
            "value": 239492.26789996625,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 239476.572798903 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1920",
            "value": 5647.760029639842,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5647.564406356429 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/83000",
            "value": 234350.39973172796,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 234338.799798794 ns\nthreads: 1"
          },
          {
            "name": "SealPayload/1048576",
            "value": 2964646.31779668,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2964450.6864406834 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1920",
            "value": 5470.372254904347,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5470.267997906305 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/83000",
            "value": 233394.6279999945,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 233380.75899999923 ns\nthreads: 1"
          },
          {
            "name": "SealInPlace/1048576",
            "value": 2947793.4767933055,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2947522.7848101216 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1920",
            "value": 5393.281195593571,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5393.072105384801 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/83000",
            "value": 223429.6311423074,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 223427.6253988504 ns\nthreads: 1"
          },
          {
            "name": "OpenPayload/1048576",
            "value": 2826690.23387095,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2826493.125000019 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/19",
            "value": 1566.495264433201,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1566.3890056092746 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1920",
            "value": 43145.27140569223,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 43144.32413453203 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/83000",
            "value": 1816816.5324674968,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 1816782.4181818203 ns\nthreads: 1"
          },
          {
            "name": "OpenRecords/1048576",
            "value": 23011247.26666709,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 23009624.8 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1920",
            "value": 5539.950628280441,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5539.6418641641185 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/83000",
            "value": 235107.7548690456,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 235093.2669576888 ns\nthreads: 1"
          },
          {
            "name": "SealRecord/1048576",
            "value": 2966606.22033895,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2966459.2076271004 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/0",
            "value": 332.8433377755222,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 332.8170869580921 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/1",
            "value": 46.96123312789351,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 46.95874482199722 ns\nthreads: 1"
          },
          {
            "name": "ParityMulAdd/1150/2",
            "value": 32.251459035042394,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 32.24986144065904 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/83000/15",
            "value": 299936.4226318037,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 299925.0972996113 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/15",
            "value": 3910069.290502849,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3910060.681564284 ns\nthreads: 1"
          },
          {
            "name": "PacketizeForUdp/1048576/50",
            "value": 5804565.413223199,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 5804626.545454524 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/83000",
            "value": 248045.02019129443,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 248030.53843429062 ns\nthreads: 1"
          },
          {
            "name": "QueueAndSealForTcp/1048576",
            "value": 3011093.853448321,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3010944.7241379186 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/83000",
            "value": 622482.1559138078,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 622530.6379928457 ns\nthreads: 1"
          },
          {
            "name": "SendOverLoopbackUdp/1048576",
            "value": 8016713.482759143,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 8016381.78160996 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/83000",
            "value": 2728.875349047538,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2728.7481514125566 ns\nthreads: 1"
          },
          {
            "name": "FindNalUnits/1048576",
            "value": 33652.27176108539,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 33650.954169471726 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/83000",
            "value": 3847.6302257342068,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3847.402480437854 ns\nthreads: 1"
          },
          {
            "name": "SplitKeyframe/1048576",
            "value": 55143.036155966925,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 55143.20606538098 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/simd",
            "value": 2871056.631147602,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 2870921.868852523 ns\nthreads: 1"
          },
          {
            "name": "BgraToNv12/plain",
            "value": 3123797.236607194,
            "unit": "ns/iter",
            "extra": "iterations: 5\ncpu: 3123692.4776785513 ns\nthreads: 1"
          }
        ]
      }
    ]
  }
}
