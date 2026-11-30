**CPU while idle and while playing** — % of one core, median. Playing = blocks paced like a 512-sample buffer at 48 kHz. Lower is better.

| | Develop | Tempo mapping port |
|---|---:|---:|
| Idle | 0 | 0 |
| 8 warped audio tracks | 9.8 | 10.9 |

**Offline render (bounce) time** — ms per second of audio, median. Lower is faster.

| | Develop | Tempo mapping port |
|---|---:|---:|
| 8 audio tracks | 16.7 | 16.5 |
| 32 audio tracks | 41.7 | 42.8 |
| 8 warped audio tracks | 14.8 | 17.0 |

**CPU work during an offline render** — CPU ms per second of audio, median. Lower uses less energy.

| | Develop | Tempo mapping port |
|---|---:|---:|
| 8 audio tracks | 122 | 106 |
| 32 audio tracks | 511 | 584 |
| 8 warped audio tracks | 108 | 108 |

<details><summary>Machine and builds</summary>

```
os: Microsoft Windows 11 Pro (10.0.26300)
cpu: AMD Ryzen 9 7900X 12-Core Processor            , 24 threads
runs: 3 interleaved per build and scenario
build: before=7dd50e9 (develop)
build: after=1045cbe (interactive tempo mapping)
mapped scenario: 8 RePitch warped audio tracks at the same tempo map. Baseline manually edits tempo points and stretches audio. Feature build commits a 250 ms beat-8 remap and preserves original playback.
```
</details>
