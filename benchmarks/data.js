window.BENCHMARK_DATA = {
  "lastUpdate": 1796576287115,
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
      }
    ]
  }
}