window.BENCHMARK_DATA = {
  "lastUpdate": 1796321572300,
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
      }
    ]
  }
}